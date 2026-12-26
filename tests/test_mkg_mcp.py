"""Exercise the offline MCP transport with a mock player, no SDL or disc.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
import asyncio
import base64
import importlib.util
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
import zlib

SERVER = Path(__file__).resolve().parents[1] / "tools" / "mkg_mcp.py"
spec = importlib.util.spec_from_file_location("mkg_mcp", SERVER)
mcp = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mcp)

# Python stands in for the executable and this script for the sole disc path.
# No greeting. The first input line must request state.
CHILD = r'''
import json, os, sys, time
from pathlib import Path
assert Path(sys.argv[0]).is_absolute()
assert sys.argv[1:] == ["--agent-stdio","--mute","--unthrottled","--no-vsync","--scale","1"]
assert not any(k.upper().startswith(("MKG_", "KR_")) for k in os.environ)
assert not list(Path.cwd().iterdir())
print("diagnostic", file=sys.stderr, flush=True)
frame, inputs = 1, []
for n, line in enumerate(sys.stdin):
    cmd = line.strip()
    if not n:
        assert cmd == "state"
    if cmd == "quit":
        break
    if cmd.startswith("step "):
        _, f, a, b = cmd.split()
        frame += int(f)
        inputs.append([int(f),int(a),int(b)])
    elif cmd == "shot":
        Path("frame.ppm").write_bytes(b"P6\n2 1\n255\n\n \x00\xff\x20\x90")
    else:
        assert cmd == "state"
    game = dict(inputs=inputs, cwd=os.getcwd())
    print(json.dumps(dict(frame=frame, renders=frame, game=game)), flush=True)
'''


def rpc(i, method, **params):
    return dict(jsonrpc="2.0", id=i, method=method, params=params)


def call(i, name, **args):
    return rpc(i, "tools/call", name=name, arguments=args)


class TestMCP(unittest.TestCase):
    def run_server(self, messages, child=CHILD):
        with tempfile.TemporaryDirectory() as d:
            fake = Path(d) / "mock disc.py"
            fake.write_text(child, encoding="utf8")
            lines = "".join(json.dumps(m) + "\n" for m in messages)
            run = subprocess.run(
                [sys.executable, "-B", str(SERVER), "--game", sys.executable, "--disc", str(fake)],
                cwd=d, input=lines, capture_output=True, text=True, timeout=12,
                env=dict(os.environ, MKG_TEST_LEAK="1", KR_TEST_LEAK="1"))
            self.assertEqual(run.returncode, 0, run.stderr)
            self.assertNotIn("diagnostic", run.stderr)
            result = [json.loads(line) for line in run.stdout.splitlines()]
            self.assertEqual([r["id"] for r in result], [m["id"] for m in messages if "id" in m])
            self.assertTrue(all(r["jsonrpc"] == "2.0" for r in result))
            return {r["id"]: r.get("result", r.get("error")) for r in result}

    def test_native_boot_starts_at_zero(self):
        replies = self.run_server([
            call(1, "start"), call(2, "stop"), call(3, "start", preset="title"),
            call(4, "stop"), call(5, "start", preset="menu"),
        ], child=CHILD.replace("frame, inputs = 1", "frame, inputs = 0"))
        for i, frame in ((1, 1), (3, 2200), (5, 2550)):
            state = json.loads(replies[i]["content"][0]["text"])
            self.assertEqual(state["frame"], frame)
            self.assertEqual(state["game"]["inputs"][0], [1, 0, 0])

    def test_session(self):
        replies = self.run_server([
            rpc(0, "initialize", protocolVersion="2025-06-18"),
            dict(jsonrpc="2.0", method="notifications/initialized"),
            rpc(1, "ping"), rpc(2, "tools/list"), call(3, "state"),
            call(4, "start"), call(5, "start"),
            call(6, "step", frames=7, p1=["right", "hp", "block"], p2=["run", "a"]),
            call(7, "step", sequence=[{"frames": 4, "p2": ["start"]}, {}]),
            call(8, "screenshot"), call(9, "state"), call(10, "stop"),
            call(11, "start", preset="menu"),
        ])
        self.assertEqual(replies[0]["protocolVersion"], "2025-06-18")
        self.assertEqual(replies[1], {})
        self.assertEqual([t["name"] for t in replies[2]["tools"]],
                         ["start", "state", "step", "screenshot", "stop"])
        self.assertTrue(replies[3]["isError"] and replies[5]["isError"])
        def state(i):
            return json.loads(replies[i]["content"][0]["text"])
        self.assertEqual(state(4)["frame"], 1)
        self.assertEqual(state(6)["frame"], 8)
        self.assertEqual(state(7)["game"]["inputs"], [[7, 0x10480, 0x20004], [4, 0, 8], [1, 0, 0]])
        self.assertEqual(state(7), state(8))
        self.assertEqual(state(8), state(9))
        pic = replies[8]["content"][1]
        self.assertEqual((pic["type"], pic["mimeType"]), ("image", "image/png"))
        png = base64.b64decode(pic["data"], validate=True)
        self.assertTrue(png.startswith(b"\x89PNG\r\n\x1a\n"))
        self.assertEqual(struct.unpack_from(">II", png, 16), (2, 1))
        self.assertEqual(zlib.decompress(png[41:]), b"\x00\n \x00\xff\x20\x90")
        self.assertTrue(state(10)["stopped"])
        self.assertEqual(state(11)["frame"], 2550)
        self.assertNotEqual(state(4)["game"]["cwd"], state(11)["game"]["cwd"])
        for i in (4, 11):
            self.assertFalse(Path(state(i)["game"]["cwd"]).exists())

    def test_bad_inputs_do_not_advance(self):
        invalid = [
            {"frames": n} for n in (True, 0, -1, 7201, 1.5, "2")
        ] + [{"p1": "a"}, {"p2": ["quit"]}, {"p1": [1]}, {"sequence": []},
             {"sequence": [{}, {"frames": 7200}]}, {"sequence": [{}, {"p1": ["bad"]}]},
             {"sequence": [{}], "frames": 2}, {"path": "unexpected"}]
        msgs = [call(0, "start", game="other"), call(1, "start", preset="title"),
                call(2, "screenshot", path="other"), call(3, "start", disc="other")]
        msgs.extend(call(i+4, "step", **args) for i, args in enumerate(invalid))
        replies = self.run_server(msgs + [call(99, "state"), call(100, "unknown")])
        for i in [0, *range(2, len(msgs))]:
            self.assertTrue(replies[i]["isError"], i)
        self.assertEqual(json.loads(replies[99]["content"][0]["text"])["frame"], 2200)
        self.assertEqual(replies[100]["code"], -32602)

    def test_invalid_ppm(self):
        for ppm in (b"", b"P3\n1 1\n255\n0 0 0", b"P6\n3 2\n255\nshort"):
            with self.assertRaises(ValueError):
                mcp.ppm_png(ppm)

    def test_startup_failure_cleanup(self):
        with tempfile.TemporaryDirectory() as d:
            fake = Path(d) / "broken.py"
            for text in ('{"error":"failed to open disc"}', "diagnostic", "[]"):
                with self.subTest(reply=text):
                    fake.write_text(f"input()\nprint({text!r}, flush=True)\n", encoding="utf8")
                    player = mcp.Player(sys.executable, fake)
                    reply = asyncio.run(mcp.dispatch(player, call(0, "start")))
                    self.assertTrue(reply["result"]["isError"])
                    self.assertIsNone(player.proc)
                    self.assertIsNone(player.temp)

    def test_timeout_cleanup(self):
        with tempfile.TemporaryDirectory() as d, patch.object(mcp, "TIMEOUT", 0.25):
            fake = Path(d) / "busy.py"
            fake.write_text("import time\ntime.sleep(8)\n", encoding="utf8")
            player = mcp.Player(sys.executable, fake)
            reply = asyncio.run(mcp.dispatch(player, call(0, "start")))
            self.assertTrue(reply["result"]["isError"])
            self.assertIsNone(player.proc)
            self.assertIsNone(player.temp)


if __name__ == "__main__":
    unittest.main()
