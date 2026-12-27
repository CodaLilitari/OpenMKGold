#!/usr/bin/env python3
"""Exercise the desktop C player with a user's own US V1.006 disc.

The presentation case uses a dummy sound device and the actual renderer.
No game files are supplied. Run with a display, or SDL_VIDEODRIVER=offscreen
on Linux with a software GL driver. All game output is temporary. Optional
two-player tests use only the IPv4 loopback interface.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""

import argparse
from contextlib import ExitStack
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
import time
import zlib

if __package__:
    from . import check_saves, lobby_server
    from .check_play import ppm_size_and_pixels
else:
    import check_saves
    import lobby_server
    from check_play import ppm_size_and_pixels


def require(ok, message):
    if not ok:
        raise ValueError(message)


def environment(**extra):
    env = {k: v for k, v in os.environ.items()
           if not k.upper().startswith(("KR_", "MKG_")) or k == "KR_LIBFLAC"}
    return dict(env, SDL_AUDIODRIVER="dummy", **extra)


def test_tile():
    """A solid cyan replacement, independent of the dumped image's contents."""
    def chunk(kind, data):
        return (struct.pack(">I", len(data)) + kind + data +
                struct.pack(">I", zlib.crc32(kind + data)))

    ihdr = struct.pack(">2I5B", 8, 8, 8, 6, 0, 0, 0)
    pixels = (b"\0" + b"\x00\xff\xff\xff" * 8) * 8
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) +
            chunk(b"IDAT", zlib.compress(pixels)) + chunk(b"IEND", b""))


def trace_digest(lines):
    """Compare Windows and Unix output independent of newline conventions."""
    return hashlib.sha256(b"\n".join(lines)).hexdigest()


def check_fog(command, work):
    """Check the first tick before the scratch area is reused.

    The bit pattern is calculable from the formula in port/draw_textures.c
    (8C05F5A0). Use exact 2**(i//16), truncate depth and products toward
    zero, and multiply by the nearest binary32 constant for 1/59.
    """
    path = work / "first.state"
    subprocess.run([*command, "--scale", "1", "--frames", "2", "--save-state", f"1:{path}"],
                   cwd=work, env=environment(), check=True, timeout=60,
                   stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    with path.open("rb") as stream:
        header = stream.read(32)
        require(header[:8] == b"MKGOLD01" and header[16:24] == b"KRSTATE1", "Unexpected save format")
        for _ in range(struct.unpack_from("<I", header, 28)[0]):
            name = stream.read(stream.read(1)[0])
            flags, size = struct.unpack("<BQ", stream.read(9))
            if name == b"game-data":
                require(flags & 1 and size == 16 << 20, "Unexpected rollback memory section")
                stream.seek(0xFFFFFC - 544, os.SEEK_CUR)
                table = stream.read(129 * 4)
                require(hashlib.sha256(table).hexdigest() ==
                        "cfffc548e489ea65ef460e43caa395f8e604932954cac72c8c4d327c8e3978e2",
                        "First tick fog table differs from the exact powers of two")
                return
            stream.seek(size, os.SEEK_CUR)
    raise ValueError("Missing game memory in first tick")


def offline(command, work):
    """Play through the intro to the title. Offline movies advance time too."""
    check_fog(command, work)

    def play(name, *options):
        hashes = work / (name + ".hashes")
        capture = work / (name + ".ppm")
        result = subprocess.run([*command, "--scale", "2", "--frames", "2430",
                                 "--shot", f"{70 if name == 'resume' else 930}={capture}", *options],
                                cwd=work, env=environment(KR_STATE_HASHES=str(hashes)), timeout=300,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                encoding="utf-8", errors="replace")
        require(result.returncode == 0, f"{name} failed\n{result.stdout[-1600:]}")
        w, h, rgb = ppm_size_and_pixels(capture)
        require((w, h) == (1280, 960) and min(rgb) < max(rgb), "Expected a 2x title image")
        return hashes.read_bytes().splitlines(), rgb

    dump, pack, save = work / "dump", work / "pack", work / "title.state"
    dump.mkdir()
    pack.mkdir()
    original, base = play("title", "--dump-textures", dump, "--save-state", f"2280:{save}")
    resumed, image = play("resume", "--load-state", save)
    require(len(resumed) == 150 and resumed == original[-150:], "Resuming changed game state")
    require(base == image, "Resumed picture differs from uninterrupted play")
    count = 0
    for path in dump.glob("*.png"):
        (pack / path.name).write_bytes(test_tile())
        count += 1
    require(count, "Player did not write texture keys")
    replaced, cyan = play("replace", "--textures", pack, "--wait-for-textures")
    require(replaced == original, "A purely visual change affected the game state")
    require(cyan != base, "Custom texture was never displayed")
    print(f"Offline trace SHA-256 {trace_digest(original)}", flush=True)
    print(f"Passed title, reload ({len(resumed)} states and image), {count} texture keys and replacement",
          flush=True)


def missing_pack(command, work):
    """A stale saved path must not strand a user at a renderer error."""
    source = command[0]
    temp = work / "missing-pack"
    temp.mkdir()
    player = temp / source.name
    shutil.copy2(source, player)
    for lib in ("SDL3.dll", "libSDL3.so.0", "libSDL3.0.dylib"):
        if (source.parent / lib).is_file():
            shutil.copy2(source.parent / lib, temp / lib)
    options = temp / "options.txt"
    saved = b"--refined\n--textures hd-v1/textures\n--sound-pack hd-v1/sounds\n"
    options.write_bytes(saved)
    args = [player, *(a for a in command[1:] if a != "--no-config"), "--scale", "1", "--frames", "120"]

    def start(*extra):
        return subprocess.run([*args, *extra], cwd=temp, env=environment(), timeout=90,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)

    result = start()
    require(result.returncode == 0 and b"Using disc textures" in result.stdout,
            f"Missing saved pack did not fall back to the disc: {result.stdout[-800:]!r}")
    result = start("--textures", "missing")
    require(result.returncode == 1 and b"Cannot open the texture folder" in result.stdout,
            f"Wrong error for missing explicit pack: {result.stdout[-800:]!r}")
    require(options.read_bytes() == saved, "Player overwrote saved options")
    print("Passed missing saved pack and explicit texture error", flush=True)


def presentation(command, work):
    """Compare the same menu visit with both presentation switches and their overrides."""
    def play(name, *options):
        hashes = work / (name + ".hashes")
        capture = work / (name + ".ppm")
        env = environment(MKG_P1="2200:8,2212:0,2550:4,2562:0", KR_STATE_HASHES=str(hashes))
        result = subprocess.run([*command, "--scale", "1", "--frames", "3400",
                                 "--shot", f"1129={capture}", *options],
                                cwd=work, env=env, timeout=300, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, encoding="utf-8", errors="replace")
        require(result.returncode == 0, f"{name} failed\n{result.stdout[-1600:]}")
        w, h, rgb = ppm_size_and_pixels(capture)
        require((w, h) == (640, 480) and min(rgb) < max(rgb), "Expected a 1x menu frame")
        trace = hashes.read_bytes().splitlines()
        require(trace and trace[-1].startswith(b"3400 "), "Incomplete presentation trace")
        counts = re.search(r"HD recordings loaded (\d+), built-in reconstructions (\d+)", result.stdout)
        if name == "original":
            require(not counts and "HD output at " not in result.stdout, "Sound override did not reset")
        else:
            require(counts and "HD output at 48000 Hz" in result.stdout, "No HD playback")
            loaded, built = map(int, counts.groups())
            require(loaded + built > 0, "No reconstructed effects")
            if name == "filter":
                require(not loaded, "Filter-only mode used a local pack")
        return trace, rgb

    original, base = play("original", "--hd-sound", "--original-sound")
    filtered, plain = play("filter", "--refined", "--original-picture", "--hd-sound", "--filter-sound")
    packed, refined = play("auto", "--filter-sound", "--hd-sound", "--refined")
    require(original == filtered == packed, "Picture or sound settings changed the game state")
    require(plain == base and refined != base, "Picture toggle did not change only the refined image")
    print(f"Passed original, filter-only and automatic sound with {len(original)} matching states "
          f"and original/refined pictures. Trace SHA-256 {trace_digest(original)}", flush=True)


# Each peer feeds the local controller. Online matches omit the opening movies.
P1 = ("677:0008,689:0000,1027:0004,1039:0000,1477:0004,1489:0000,2277:0004,2289:0000,"
      "2877:0004,2889:0000,3477:0004,3489:0000,4377:0004,4389:0000,"
      "4877:0080,5027:0480,5047:0080,5097:0280,5117:0000")
P2 = "3777:0008,3789:0000,4477:0004,4489:0000,4927:0040,5057:0042,5077:0040,5127:0440,5147:0000"


def cards(command, work):
    """Save with each native mode and read that card with the other mode."""
    reference = json.loads(check_saves.REFERENCE.read_text(encoding="utf-8"))
    filename = reference["file"]

    def use(directory, classic, action, script):
        options = ["--classic"] if classic else ["--enhanced"]
        result = subprocess.run([*command, *options, "--memory", directory, "--frames", "4260",
                                 "--scale", "1", "--mute"], cwd=work, timeout=300,
                                env=environment(MKG_P1=script, KR_LOG_BACKUP="1"),
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                encoding="utf-8", errors="replace")
        require(result.returncode == 0, f"Card {action} failed\n{result.stdout[-1600:]}")
        ops = check_saves.backup_ops(result.stdout)
        # engine/card.c sets a five-block read limit as well as a five-block save size.
        blocks = 0 if action == "delete" else len(reference["blocks"])
        expected = [(0, "mount", None, None, 0), (0, action, filename, blocks, 0)]
        require(ops == expected, f"Unexpected card {action} operations {ops}")
        return (directory / "A1.bin").read_bytes()

    for classic in (True, False):
        mode, other = ("Classic", "Enhanced") if classic else ("Enhanced", "Classic")
        directory = work / mode
        directory.mkdir()
        saved = use(directory, classic, "save", check_saves.SAVE_SCRIPT)
        info = check_saves.read_unit(saved, filename)
        require(info["blocks"] == reference["blocks"], f"{mode} wrote the wrong block chain")
        if classic:
            require(info["data_sha256"] == reference["file_sha256"] and
                    hashlib.sha256(saved).hexdigest() == reference["unit_sha256"],
                    "Classic card differs from the reference")
        # Enhanced stamps the hidden-character unlocks, so a fresh Enhanced
        # card can legitimately differ from the unmodified Classic fixture.
        loaded = use(directory, not classic, "load", check_saves.LOAD_SCRIPT)
        require(saved == loaded, f"{other} changed the card while loading a {mode} save")
        erased = use(directory, not classic, "delete", check_saves.ERASE_SCRIPT)
        check_saves.check_empty_unit(erased)
        print(f"{mode} card read unchanged by {other}. Erase freed all 200 user blocks.", flush=True)


def stop(process):
    if process.poll() is None:
        process.kill()
        process.wait(timeout=10)


def online(command, work, relay=False):
    name = "relay" if relay else "direct"
    frames = 6000
    with ExitStack() as cleanup:
        server = None
        if relay:
            server = lobby_server.LobbyRelayServer("127.0.0.1", 0)
            cleanup.callback(server.close)
        logs, hashes, processes = [], [], []
        deadline = time.monotonic() + 420

        def start(role, buttons, *options):
            folder = work / (name + "-" + role)
            folder.mkdir()
            log = folder / "player.log"
            trace = folder / "confirmed.txt"
            logs.append(log)
            hashes.append(trace)
            env = environment(MKG_P1=buttons, KR_STATE_HASHES=str(trace), MKG_VERIFY_PAGES="1")
            with log.open("wb") as output:
                p = subprocess.Popen([*command, "--scale", "1", "--input-delay", "1", "--rollback", "8",
                                      "--frames", str(frames), *options], cwd=folder, env=env,
                                     stdin=subprocess.DEVNULL, stdout=output, stderr=subprocess.STDOUT)
            processes.append(p)
            cleanup.callback(stop, p)

        if relay:
            args = ["--relay", f"127.0.0.1:{server.port}", "--room", "29843"]
            start("host", P1, *args, "--relay-host")
            start("guest", P2, *args)
        else:
            start("host", P1, "--host", "127.0.0.1:0")
            until = time.monotonic() + 45
            while time.monotonic() < until and processes[0].poll() is None:
                port = re.search(rb"UDP port (\d+)", logs[0].read_bytes())
                if port:
                    start("guest", P2, "--join", "127.0.0.1:" + port[1].decode("ascii"))
                    break
                time.sleep(0.05)
        while len(processes) == 2 and time.monotonic() < deadline:
            statuses = [p.poll() for p in processes]
            if all(code is not None for code in statuses) or any(code not in (None, 0) for code in statuses):
                break
            if server:
                server.poll_once(0.01)
            else:
                time.sleep(0.05)
        output = [p.read_text(encoding="utf-8", errors="replace") for p in logs]
        for data in output:
            print(data[-600:], flush=True)
        require([p.poll() for p in processes] == [0, 0], f"{name} player failed or timed out")
        require(all(f"{frames} confirmed" in data and "0 unmarked" in data for data in output),
                f"{name} rollback accounting failed")
        a, b = (trace.read_bytes().splitlines() for trace in hashes)
        require(len(a) == frames and a == b, f"{name} simulation histories differ")
        require(not server or server.relayed_packets, "No packets passed through the test relay")
        print(f"Passed {name} two-player session, {frames} identical states", flush=True)
        print(f"{name.title()} trace SHA-256 {trace_digest(a)}", flush=True)
        return a


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("player", type=Path, help="desktop OpenMKGold-native or game/OpenMKGold-game")
    parser.add_argument("disc", type=Path)
    parser.add_argument("--case", choices=("offline", "presentation", "cards", "direct", "relay", "all"), default="offline")
    opts = parser.parse_args()
    try:
        command = [opts.player.resolve(strict=True), "--disc", opts.disc.resolve(strict=True),
                   "--no-config", "--hidden", "--unthrottled", "--no-vsync", "--msaa", "0"]
        with tempfile.TemporaryDirectory(prefix="mkg-play-") as folder:
            tmp = Path(folder).resolve()
            require(not any((p / ".git").exists() for p in (tmp, *tmp.parents)),
                    "Select a temporary folder outside Git")
            if opts.case in ("offline", "all"):
                offline(command, tmp)
            if opts.case in ("presentation", "all"):
                missing_pack(command, tmp)
                presentation(command, tmp)
            if opts.case in ("cards", "all"):
                cards(command, tmp)
            direct = online(command, tmp) if opts.case in ("direct", "all") else None
            if opts.case in ("relay", "all"):
                relayed = online(command, tmp, True)
                require(direct is None or direct == relayed, "Changing transport changed confirmed game states")
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
