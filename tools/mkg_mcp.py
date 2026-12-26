#!/usr/bin/env python3
"""Offline OpenMKGold MCP server. Run with --game PLAYER --disc DISC.

Only the configured player runs. It receives controller inputs and runs
until the next requested frame in a fresh temporary working directory.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
import argparse
import asyncio
import base64
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import zlib

VERSIONS = ("2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05")
LIMIT = 7200
TIMEOUT = 120
BUTTONS = {
    "up": 16, "down": 32, "left": 64, "right": 128, "start": 8, "pause": 8,
    "a": 4, "lp": 4, "low_punch": 4, "select": 4,
    "b": 2, "lk": 2, "low_kick": 2, "cancel": 2,
    "x": 1024, "hp": 1024, "high_punch": 1024,
    "y": 512, "hk": 512, "high_kick": 512,
    "block": 0x10000, "left_trigger": 0x10000,
    "run": 0x20000, "right_trigger": 0x20000,
}


def params(**properties):
    return {"type": "object", "properties": properties, "additionalProperties": False}


PAD = {"type": "array", "items": {"type": "string", "enum": list(BUTTONS)},
       "description": "Buttons held together. Empty or omitted releases all buttons."}
HOLD = params(frames={"type": "integer", "minimum": 1, "maximum": LIMIT, "default": 1},
              p1=PAD, p2=PAD)
TOOLS = [
    {"name": "start", "description": "Start one local offline game paused at frame 1. "
     "Optional title or menu advances using fixed startup timings.",
     "inputSchema": params(preset={"type": "string", "enum": ["title", "menu"]})},
    {"name": "state", "description": "Read current frame and game state without advancing.",
     "inputSchema": params()},
    {"name": "step", "description": "Hold buttons for 1–7200 frames. Use frames, p1, p2 "
     "or a sequence of such holds with the same total limit. Follow a tap with a neutral "
     "hold to release. A/LP selects, B/LK cancels, X/HP and Y/HK attack. START joins or pauses.",
     "inputSchema": params(**HOLD["properties"], sequence={"type": "array", "items": HOLD,
                                                           "minItems": 1, "maxItems": 128})},
    {"name": "screenshot", "description": "Return a PNG of the current game frame and state.",
     "inputSchema": params()},
    {"name": "stop", "description": "Close the offline game and discard its temporary files.",
     "inputSchema": params()},
]


def mask(buttons):
    if not isinstance(buttons, list):
        raise ValueError("p1 and p2 must be arrays of button names")
    bits = 0
    for button in buttons:
        if not isinstance(button, str):
            raise ValueError("expected a button name")
        key = button.lower().replace("-", "_").replace(" ", "_")
        if key not in BUTTONS:
            raise ValueError(f"unknown button {button!r}")
        bits |= BUTTONS[key]
    return bits


def commands(args):
    """Validate the entire sequence before advancing the first frame."""
    holds = args.get("sequence", [args])
    if "sequence" in args and len(args) != 1:
        raise ValueError("use either a sequence or a single hold")
    if not isinstance(holds, list) or not 1 <= len(holds) <= 128:
        raise ValueError("expected 1–128 holds")
    total = 0
    result = []
    for hold in holds:
        if not isinstance(hold, dict) or hold.keys() - HOLD["properties"].keys():
            raise ValueError("a hold accepts only frames, p1 and p2")
        n = hold.get("frames", 1)
        if type(n) is not int or n < 1 or total + n > LIMIT:
            raise ValueError("expected 1–7200 total frames")
        total += n
        result.append(f"step {n} {mask(hold.get('p1', []))} {mask(hold.get('p2', []))}")
    return result


def ppm_png(ppm):
    """Convert the player's binary P6 output to an RGB PNG, preserving scanline order."""
    def chunk(kind, data):
        return (struct.pack(">I", len(data)) + kind + data +
                struct.pack(">I", zlib.crc32(kind + data)))

    header = re.match(rb"P6\s+(\d+)\s+(\d+)\s+255(?:\r\n|\s)", ppm)
    if not header:
        raise ValueError("expected a binary P6 screenshot")
    w, h = map(int, header.groups())
    rgb = ppm[header.end():]
    if not (0 < w <= 4096 and 0 < h <= 4096 and len(rgb) == 3*w*h):
        raise ValueError("bad screenshot dimensions or pixel count")
    rows = b"".join(b"\0" + rgb[i:i + 3*w] for i in range(0, len(rgb), 3*w))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows, 3)) + chunk(b"IEND", b""))


class Player:
    def __init__(self, game, disc):
        self.game, self.disc = str(game), str(disc)
        self.proc = self.temp = None

    async def stop(self):
        proc, self.proc = self.proc, None
        try:
            if proc and proc.returncode is None:
                try:
                    proc.stdin.write(b"quit\n")
                    await asyncio.wait_for(proc.wait(), 2)
                except (OSError, asyncio.TimeoutError):
                    if proc.returncode is None:
                        proc.kill()
                    await proc.wait()
        finally:
            if self.temp:
                self.temp.cleanup()
                self.temp = None

    async def request(self, command):
        self.proc.stdin.write((command + "\n").encode("ascii"))
        await self.proc.stdin.drain()
        try:
            line = await self.proc.stdout.readline()
            if not line.endswith(b"\n"):
                raise RuntimeError("player closed the agent pipe")
            reply = json.loads(line)
        except ValueError as exc:
            raise RuntimeError("invalid player reply") from exc
        if not isinstance(reply, dict):
            raise RuntimeError("invalid player reply")
        if "error" in reply:
            raise ValueError(str(reply["error"]))
        return reply

    async def call(self, name, args):
        spec = next(t["inputSchema"] for t in TOOLS if t["name"] == name)
        if not isinstance(args, dict) or args.keys() - spec["properties"].keys():
            raise ValueError("unexpected tool arguments")
        if name == "stop":
            await self.stop()
            return {"stopped": True}, None
        if name == "start":
            if self.proc:
                raise ValueError("game already running, call stop first")
            if "preset" in args and args["preset"] not in ("title", "menu"):
                raise ValueError("expected preset title or menu")
            self.temp = tempfile.TemporaryDirectory(prefix="mkg-offline-")
            env = {k: v for k, v in os.environ.items() if not k.upper().startswith(("KR_", "MKG_"))}
            self.proc = await asyncio.create_subprocess_exec(
                self.game, self.disc, "--agent-stdio", "--mute", "--unthrottled",
                "--no-vsync", "--scale", "1", cwd=self.temp.name, env=env,
                stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
            # The native agent is ready before its first tick. The recomp
            # reports frame 1 at its first input boundary. Match the documented
            # start, title and menu frames without moving a running session.
            result = await self.request("state")
            steps = ["step 1 0 0"] if result.get("frame") == 0 else []
            if "preset" in args:
                steps.append("step 2199 0 0")  # check_startup.py starts at frame 2200
                if args["preset"] == "menu":
                    steps += ["step 12 8 0", "step 338 0 0"]
        elif not self.proc:
            raise ValueError("call start first")
        elif name == "screenshot":
            path = Path(self.temp.name) / "frame.ppm"
            path.unlink(missing_ok=True)
            state = await self.request("shot")
            return state, ppm_png(path.read_bytes())
        else:
            steps = commands(args) if name == "step" else ["state"]
        for command in steps:
            result = await self.request(command)
        return result, None


async def dispatch(player, msg):
    if not isinstance(msg, dict) or msg.get("jsonrpc") != "2.0" or not isinstance(msg.get("method"), str):
        return {"id": None, "error": {"code": -32600, "message": "invalid request"}}
    if "id" not in msg:
        return None  # Notifications must never cause a game action.
    method, p = msg["method"], msg.get("params", {})
    out = {"id": msg["id"]}
    if not isinstance(p, dict):
        out["error"] = {"code": -32602, "message": "invalid params"}
    elif method == "initialize":
        v = p.get("protocolVersion")
        out["result"] = {"protocolVersion": v if v in VERSIONS else VERSIONS[0],
                         "capabilities": {"tools": {}},
                         "serverInfo": {"name": "openmkgold", "version": "1.0"}}
    elif method == "ping":
        out["result"] = {}
    elif method == "tools/list":
        out["result"] = {"tools": TOOLS}
    elif method == "tools/call":
        name = p.get("name")
        if name not in [t["name"] for t in TOOLS]:
            out["error"] = {"code": -32602, "message": "unknown tool"}
        else:
            starting = name == "start" and player.proc is None
            try:
                state, png = await asyncio.wait_for(player.call(name, p.get("arguments", {})), TIMEOUT)
                content = [{"type": "text", "text": json.dumps(state)}]
                if png:
                    content.append({"type": "image", "mimeType": "image/png",
                                    "data": base64.b64encode(png).decode("ascii")})
                out["result"] = {"content": content}
            except (ValueError, RuntimeError, OSError, asyncio.TimeoutError) as exc:
                if starting or not isinstance(exc, ValueError):
                    await player.stop()
                out["result"] = {"isError": True, "content": [
                    {"type": "text", "text": str(exc) or "player timed out"}]}
    else:
        out["error"] = {"code": -32601, "message": "method not found"}
    return out


async def serve(player):
    try:
        for line in sys.stdin.buffer:
            try:
                msg = json.loads(line)
            except ValueError:
                reply = {"id": None, "error": {"code": -32700, "message": "parse error"}}
            else:
                reply = await dispatch(player, msg)
            if reply:
                print(json.dumps({"jsonrpc": "2.0", **reply}), flush=True)
    finally:
        await player.stop()


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--game", type=Path, required=True)
    cli.add_argument("--disc", type=Path, required=True)
    cfg = cli.parse_args()
    if not cfg.game.is_file() or not cfg.disc.exists():
        cli.error("provide a local game executable and disc")
    asyncio.run(serve(Player(cfg.game.resolve(), cfg.disc.resolve())))
