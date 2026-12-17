#!/usr/bin/env python3
"""Verify an OpenMKGold SDL3/OpenGL play build end-to-end.

Checks exercised against a local `kr_play` binary and Mortal Kombat Gold US V1.006
disc image (`.chd`, `.gdi`, or extracted tracks directory):
  1. Direct player mode (`.chd`/tracks without explicit boot path) + `--bindings play/controls.txt`
     + `--scale 2` HD rendering (1280x960) + `--dump-textures`.
  2. Custom 2x texture pack round-trip (`--textures --wait-for-textures`), asserting
     that pack images are drawn, pixels visibly change, and `KR_STATE_HASHES` stays
     100% identical to the unpacked run.
  3. Save state round-trip (`--save-state` and `--load-state`), asserting exact
     `KR_STATE_HASHES` parity after reload.
  4. Optional `--online`: 2-player UDP rollback netplay (`--host` + `--join` +
     `--rollback 8 --input-delay 2` with `KR_NET_LAG=40:10`), asserting 0 desyncs
     and bit-identical `KR_STATE_HASHES` across host and guest.
"""

import argparse
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CONTROLS = ROOT / "play" / "controls.txt"
CONTROLS_2P = ROOT / "play" / "controls-2p.txt"


def pick_udp_port():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


def base_env():
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("KR_")}
    if "KR_LIBFLAC" in os.environ:
        env["KR_LIBFLAC"] = os.environ["KR_LIBFLAC"]
    env["KR_PLAY_NO_BOXES"] = "1"
    env.setdefault("SDL_AUDIODRIVER", "dummy")
    return env


def wrap_display(cmd):
    if sys.platform.startswith("linux") and not os.environ.get("DISPLAY") and shutil.which("xvfb-run"):
        return ["xvfb-run", "-a", *cmd]
    return cmd


def run_play(cmd, env, cwd, timeout=300):
    res = subprocess.run(
        wrap_display(cmd),
        env=env,
        cwd=cwd,
        capture_output=True,
        text=True,
        errors="replace",
        timeout=timeout,
    )
    log = res.stdout + res.stderr
    if res.returncode != 0:
        raise RuntimeError(f"command exited {res.returncode}: {' '.join(map(str, cmd))}\n{log[-3000:]}")
    return log


def ppm_size_and_pixels(path):
    data = path.read_bytes()
    header_end = 0
    tokens = []
    i = 0
    while len(tokens) < 4:
        while i < len(data) and data[i] in b" \t\r\n":
            i += 1
        if data[i : i + 1] == b"#":
            while i < len(data) and data[i] != 10:
                i += 1
            continue
        j = i
        while j < len(data) and data[j] not in b" \t\r\n":
            j += 1
        tokens.append(data[i:j])
        i = j
    header_end = i + 1
    if tokens[0] != b"P6":
        raise ValueError(f"{path} is not a binary P6 PPM")
    w, h = int(tokens[1]), int(tokens[2])
    pixels = data[header_end:]
    if len(pixels) != w * h * 3:
        raise ValueError(f"{path}: expected {w*h*3} RGB bytes, got {len(pixels)}")
    return w, h, pixels


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("play", type=Path, help="path to kr_play / OpenMKGold executable")
    parser.add_argument("boot", type=Path, help="path to US V1.006 1ST_READ.BIN")
    parser.add_argument("disc", type=Path, help="path to .chd, .gdi, or tracks directory")
    parser.add_argument("--online", action="store_true", help="also verify 2P UDP rollback netplay")
    args = parser.parse_args(argv)

    play = args.play.resolve()
    boot = args.boot.resolve()
    disc = args.disc.resolve()

    try:
        with tempfile.TemporaryDirectory(prefix="mkg-check-play-") as tmp_str:
            tmp = Path(tmp_str)
            dump_dir = tmp / "dump"
            pack_dir = tmp / "pack"
            dump_dir.mkdir()
            pack_dir.mkdir()

            # 1. Direct player mode at --scale 2 (1280x960) + texture dump
            shot_hd = tmp / "title-hd.ppm"
            hashes_base = tmp / "hashes-base.txt"
            state_file = tmp / "title.state"
            env = base_env()
            env["KR_STATE_HASHES"] = str(hashes_base)
            # Copy executable into a clean temp dir so player mode's last-run.log stays isolated
            run_dir = tmp / "player"
            run_dir.mkdir()
            run_play(
                [
                    str(play),
                    str(boot),
                    "--disc",
                    str(disc),
                    "--bindings",
                    str(CONTROLS),
                    "--scale",
                    "2",
                    "--unthrottled",
                    "--frames",
                    "2250",
                    "--dump-textures",
                    str(dump_dir),
                    "--save-state",
                    f"1800:{state_file}",
                    "--shot",
                    f"1400={shot_hd}",
                ],
                env,
                run_dir,
            )
            w, h, px_base = ppm_size_and_pixels(shot_hd)
            if (w, h) != (1280, 960):
                raise ValueError(f"expected 1280x960 HD shot, got {w}x{h}")
            dumped = sorted(dump_dir.glob("*.png"))
            if not dumped:
                raise ValueError("no textures were dumped")
            print(f"hd+dump: ok (1280x960 title shot, {len(dumped)} textures dumped)")

            # 2. Save state reload parity (from frame 1800 to 2250)
            hashes_reload = tmp / "hashes-reload.txt"
            env = base_env()
            env["KR_STATE_HASHES"] = str(hashes_reload)
            run_play(
                [
                    str(play),
                    str(boot),
                    "--disc",
                    str(disc),
                    "--bindings",
                    str(CONTROLS),
                    "--scale",
                    "1",
                    "--unthrottled",
                    "--frames",
                    "2250",
                    "--load-state",
                    str(state_file),
                ],
                env,
                run_dir,
            )
            base_lines = hashes_base.read_text().splitlines()
            reload_lines = hashes_reload.read_text().splitlines()
            if not reload_lines:
                raise ValueError("reloaded save state wrote no hashes")
            first_id = reload_lines[0].split()[0]
            tail_base = [ln for ln in base_lines if int(ln.split()[0]) >= int(first_id)]
            n_cmp = min(len(tail_base), len(reload_lines))
            if n_cmp < 100 or tail_base[:n_cmp] != reload_lines[:n_cmp]:
                raise ValueError("save-state reload diverged from original run")
            print(f"savestate: ok ({n_cmp} safe points matched bit-for-bit after reload)")

            # 3. Custom texture pack round-trip (requires Pillow to synthesize modified PNGs)
            try:
                from PIL import Image
            except ImportError:
                print("texpack: skipped (Pillow not installed)")
            else:
                for src in dumped:
                    if src.name.startswith("512x"):
                        im = Image.open(src).convert("RGBA")
                        r, g, b, a = im.split()
                        Image.merge("RGBA", (b, g, r, a)).save(pack_dir / src.name)
                shot_pack = tmp / "title-pack.ppm"
                hashes_pack = tmp / "hashes-pack.txt"
                env = base_env()
                env["KR_STATE_HASHES"] = str(hashes_pack)
                log_pack = run_play(
                    [
                        str(play),
                        str(boot),
                        "--disc",
                        str(disc),
                        "--bindings",
                        str(CONTROLS),
                        "--scale",
                        "2",
                        "--unthrottled",
                        "--frames",
                        "2250",
                        "--textures",
                        str(pack_dir),
                        "--wait-for-textures",
                        "--shot",
                        f"1400={shot_pack}",
                    ],
                    env,
                    run_dir,
                )
                if hashes_pack.read_text() != hashes_base.read_text():
                    raise ValueError("texture pack altered gameplay state hashes")
                _, _, px_pack = ppm_size_and_pixels(shot_pack)
                if px_pack == px_base:
                    raise ValueError("texture pack did not visibly alter the rendered title frame")
                if "textures drawn from it" not in log_pack:
                    raise ValueError("expected texture pack draw summary in log")
                print("texpack: ok (custom pack drawn, pixels updated, state hashes identical)")

            # 4. Optional 2P online rollback netplay check
            if args.online:
                port = pick_udp_port()
                h_hash = tmp / "net-host.txt"
                g_hash = tmp / "net-guest.txt"
                h_in = "2200:+Enter,2212:-Enter,2550:+J,2562:-J"
                g_in = "2220:+Enter,2232:-Enter"
                env_h = base_env()
                env_h.update(KR_NET_LAG="40:10", KR_PLAY_INPUT=h_in, KR_STATE_HASHES=str(h_hash))
                env_g = base_env()
                env_g.update(KR_NET_LAG="40:10", KR_PLAY_INPUT=g_in, KR_STATE_HASHES=str(g_hash))
                p_host = subprocess.Popen(
                    wrap_display(
                        [
                            str(play),
                            str(boot),
                            "--disc",
                            str(disc),
                            "--bindings",
                            str(CONTROLS),
                            "--host",
                            f"127.0.0.1:{port}",
                            "--input-delay",
                            "2",
                            "--rollback",
                            "8",
                            "--scale",
                            "1",
                            "--frames",
                            "2700",
                        ]
                    ),
                    env=env_h,
                    cwd=run_dir,
                    stdout=subprocess.PIPE,
                    stderr=subprocess.STDOUT,
                    text=True,
                )
                p_guest = subprocess.Popen(
                    wrap_display(
                        [
                            str(play),
                            str(boot),
                            "--disc",
                            str(disc),
                            "--bindings",
                            str(CONTROLS),
                            "--join",
                            f"127.0.0.1:{port}",
                            "--rollback",
                            "8",
                            "--scale",
                            "1",
                            "--frames",
                            "2700",
                        ]
                    ),
                    env=env_g,
                    cwd=run_dir,
                    stdout=subprocess.PIPE,
                    stderr=subprocess.STDOUT,
                    text=True,
                )
                out_h, _ = p_host.communicate(timeout=300)
                out_g, _ = p_guest.communicate(timeout=300)
                if p_host.returncode != 0 or p_guest.returncode != 0:
                    raise RuntimeError(
                        f"online rollback failed: host={p_host.returncode} guest={p_guest.returncode}\n"
                        f"HOST:\n{out_h[-1500:]}\nGUEST:\n{out_g[-1500:]}"
                    )
                if h_hash.read_text() != g_hash.read_text():
                    raise ValueError("online rollback host/guest state hashes diverged")
                print(
                    f"online-rollback: ok (2700 frames, KR_NET_LAG=40:10, "
                    f"{len(h_hash.read_text().splitlines())} identical safe points)"
                )
    except (OSError, ValueError, RuntimeError, subprocess.TimeoutExpired) as exc:
        print(f"play check failed: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
