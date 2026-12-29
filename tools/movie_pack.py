#!/usr/bin/env python3
"""Build private HD cinematics, one original SFD at a time.

    python tools/movie_pack.py --game /path/to/game --get-ffmpeg
    python tools/movie_pack.py --game /path/to/game --disc GAME.chd --intro
    python tools/movie_pack.py --game /path/to/game --disc GAME.chd --all --profile hybrid

No network use outside the explicit --get-ffmpeg operation. No audio in packs.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from __future__ import annotations

import argparse
from contextlib import ExitStack
from hashlib import sha256
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(1, str(HERE.parent / "katana-recomp/tools"))
import movie_store as store
import movie_tools as tools

MIB = 1024**2
INTRO = "MVINTRO.SFD"
# Blend a little deblocking into the picture before 3x reconstruction.
# Avoid sharpening chroma or temporally smoothing lettering, sparks or rain.
PORTABLE = ("split[raw][pre];[pre]deblock=filter=weak:block=8:alpha=0.065:"
            "beta=0.04:gamma=0.04:delta=0.04[clean];"
            "[raw][clean]blend=all_mode=normal:all_opacity=0.68,"
            "scale=960:720:flags=spline+accurate_rnd,cas=strength=0.20:planes=1")
DECODE = ["-threads", "1", "-filter_threads", "1", "-f", "mpegvideo", "-i", "pipe:0", "-an"]
ENCODE = ["-fps_mode", "passthrough", "-threads", "1", "-pix_fmt", "yuv420p",
          "-c:v", "mpeg1video", "-q:v", "4", "-bf", "2", "-g", "30", "-f", "mpeg1video", "pipe:1"]


class Stopped(Exception):
    pass


class StartStudio(Exception):
    pass


class WrongDisc(Exception):
    pass


class NoSpace(Exception):
    pass


def status(percent, message):
    print(f"HD {min(100, int(percent))} {message}", flush=True)


def original(disc, name, size, expected):
    entry = disc.find(name)
    if entry and entry.size == size:
        data = disc.read_file(entry)
        if len(data) == size and sha256(data).hexdigest() == expected:
            return data
    raise WrongDisc(f"Expected the original US V1.006 {name}")


def video_packets(data):
    """Only the 0xe0 video PES payload from the verified, sector-aligned US SFD."""
    for offset in range(0, len(data), 2048):
        s = data[offset:offset+2048]
        if len(s) != 2048 or s[:4] != b"\0\0\1\xba" or s[12:16] != b"\0\0\1\xe0":
            continue
        end = 18 + int.from_bytes(s[16:18], "big")
        if not 19 < end <= 2048:
            raise WrongDisc("Invalid video packet size")
        pos = 18
        while pos < end and s[pos] == 255:
            pos += 1
        if pos < end and s[pos] & 0xc0 == 0x40:
            pos += 2
        if pos >= end:
            raise WrongDisc("Short video packet")
        length = 1 if s[pos] == 15 else {2: 5, 3: 10}.get(s[pos] >> 4, 0)
        if not length or pos + length >= end:
            raise WrongDisc("Invalid video timestamp")
        yield s[pos+length:end]


def run(command, input_file, output_file, work, check, timeout, progress=None):
    # A separate read handle keeps the child's diagnostic write offset intact.
    # Reporting to stderr also leaves stdout available for the video stream.
    with (work / "tool.log").open("w+b") as log, subprocess.Popen(
            command, stdin=input_file, stdout=output_file, stderr=log,
            creationflags=tools.HIDDEN) as proc:
        started = time.monotonic()
        try:
            offset = 0
            while proc.poll() is None:
                check()
                if progress:
                    with (work / "tool.log").open("rb") as report:
                        report.seek(offset)
                        for line in report:
                            if not line.endswith(b"\n"):
                                break
                            offset += len(line)
                            if line.startswith(b"frame=") and line[6:].strip().isdigit():
                                progress(int(line[6:]))
                if time.monotonic() - started > timeout:
                    raise TimeoutError("Cinema tool took too long")
                try:
                    proc.wait(timeout=0.25)
                except subprocess.TimeoutExpired:
                    pass
            if proc.returncode:
                log.seek(max(0, log.seek(0, 2) - 2048))
                raise RuntimeError(log.read().decode(errors="replace") or
                                   f"{command[0]} returned {proc.returncode}")
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait(timeout=10)


def verify(player, item, file, profile, work, check):
    run([player, "--check-movie", item["movie"], file, profile],
        subprocess.DEVNULL, subprocess.DEVNULL, work, check, 300)


def build_one(command, player, profile, item, data, dest, hybrid, progress, check):
    # A clip remains private to this job until the same decoder used during
    # play accepts every frame. Never keep a raw frame sequence on disk.
    with tempfile.TemporaryDirectory(prefix=".building-", dir=dest.parent) as folder:
        work = Path(folder)
        result = work / "verified.mkgv"
        with tempfile.TemporaryFile(dir=work) as source, tempfile.TemporaryFile(dir=work) as stream:
            source.writelines(video_packets(data))
            source.seek(0)
            if hybrid:
                hybrid.convert(command, DECODE, ENCODE, item, source, stream, work, progress, check)
            else:
                stats = ["-nostats", "-stats_period", "1", "-progress", "pipe:2"]
                args = command + stats + DECODE + ["-vf", PORTABLE] + ENCODE
                run(args, source, stream, work, check, 600, progress)
            check()
            store.write_pack(stream, result, profile, item)
        progress(item["frames"], "VERIFYING")
        verify(player, item, result, profile, work, check)
        check()
        if os.path.lexists(dest) and not (dest.is_file() and tools.plain(dest)):
            raise ValueError(f"Unexpected output path for {dest.name}")
        os.replace(result, dest)


def build(args, game, check, in_studio=False):
    import gdrom
    films = store.catalog()
    profile = args.profile
    names = list(films) if args.all else [args.movie or INTRO]
    if any(name not in films for name in names):
        raise ValueError("Choose a name from recipes/cinematics-v1.json")
    player = args.player or game / ("OpenMKGold-game.exe" if os.name == "nt" else "OpenMKGold-game")
    player = player.resolve(strict=True)
    total = sum(films[n]["frames"] for n in names)
    done = made = reused = size = 0
    start = time.monotonic()
    with gdrom.open_image(str(args.disc)) as disc, ExitStack() as stack:
        status(0, "CHECKING THE ORIGINAL DISC...")
        original(disc, "1ST_READ.BIN", 6326337, store.BOOT)
        command = hybrid = None
        for i, name in enumerate(names, start=1):
            item = films[name]
            label = f"{i} / {len(names)}   {name[:-4]}"
            dest = store.pack_path(game, profile, item)

            def progress(frames=0, action="BUILDING"):
                elapsed = int(time.monotonic() - start)
                status(100 * (done + frames) / total,
                       f"{action}   {label}   {elapsed // 60}M {elapsed % 60:02}S")

            check()
            progress(0, "CHECKING")
            data = original(disc, name, item["bytes"], item["sha256"])
            if store.valid(dest, profile, item):
                reused += 1
            else:
                if os.path.lexists(dest):
                    if not dest.is_file() or not tools.plain(dest):
                        raise ValueError(f"Move the unexpected {dest.name} aside")
                    with dest.open("rb") as old:
                        if old.read(8) != store.PROFILES[profile]:
                            raise ValueError(f"Move the unrecognized {dest.name} aside")
                # Allow temporary encoded video, indexed copy and compressed input.
                if shutil.disk_usage(game).free < 256 * MIB + item["bytes"]:
                    raise NoSpace("Less than 256 MiB plus source size available")
                if command is None:
                    if profile == "hybrid" and os.environ.get("MKG_MOVIE_PYTHON") and not in_studio:
                        # Leave the parent first, releasing its image and file handles.
                        # A fully cached preview has no dependency on the AI environment.
                        raise StartStudio()
                    try:
                        ff = stack.enter_context(tools.encoder(game))
                    except FileNotFoundError as ex:
                        print(ex, flush=True)
                        return 5
                    command = [ff, "-nostdin", "-hide_banner", "-loglevel", "error", "-xerror"]
                    if profile == "hybrid":
                        status(100 * done / total, "LOADING LOCAL RTX VIDEO TOOLS...")
                        try:
                            from movie_hybrid import Studio
                            hybrid = stack.enter_context(Studio())
                        except Exception as ex:
                            print(f"Hybrid tools unavailable: {ex}", flush=True)
                            return 6
                progress()
                build_one(command, player, profile, item, data, dest, hybrid, progress, check)
                made += 1
            del data
            done += item["frames"]
            size += dest.stat().st_size
            print(f"{name} OK {item['frames']} frames {dest.stat().st_size} bytes", flush=True)
    status(100, f"{made} BUILT   {reused} REUSED   {size // MIB} MB")
    return 0


def main(argv=None, *, in_studio=False):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--game", required=True, type=Path)
    ap.add_argument("--disc", type=Path)
    ap.add_argument("--player", type=Path)
    ap.add_argument("--profile", choices=store.PROFILES, default="portable")
    ap.add_argument("--cancel-id", type=int)
    job = ap.add_mutually_exclusive_group(required=True)
    job.add_argument("--get-ffmpeg", action="store_true")
    job.add_argument("--intro", action="store_true")
    job.add_argument("--all", action="store_true")
    job.add_argument("--movie", metavar="NAME.SFD")
    args = ap.parse_args(argv)
    if not args.get_ffmpeg and not args.disc:
        ap.error("--disc is required to build cinematics")
    game = args.game.resolve()
    if any((p / ".git").exists() for p in [game, *game.parents]):
        ap.error("Use the game folder of an unpacked release outside Git")

    def check():
        if args.cancel_id is not None and (game / f".movies-stop-{args.cancel_id}").exists():
            raise Stopped()

    def tick(n, size):
        check()
        status(100 * n / size, f"GETTING FFMPEG   {n // MIB} / {size // MIB} MB")

    try:
        game.mkdir(parents=True, exist_ok=True)
        check()
        if args.get_ffmpeg:
            tools.fetch(game, tick)
            status(100, "FFMPEG READY FOR OFFLINE BUILDS.")
            return 0
        try:
            return build(args, game, check, in_studio)
        except StartStudio:
            check()
            other = Path(os.environ["MKG_MOVIE_PYTHON"])
            if not (other.is_absolute() and other.is_file()):
                print("Set MKG_MOVIE_PYTHON to an available Python interpreter")
                return 6
            worker = [other, "-I", "-B", "-u", str(HERE / "movie_hybrid.py")]
            # CREATE_NO_WINDOW can detach stdout even when a parent logs to
            # a pipe. Pass all three handles explicitly to preserve progress.
            return subprocess.run(worker + list(sys.argv[1:] if argv is None else argv),
                                  stdin=subprocess.DEVNULL, stdout=sys.stdout, stderr=sys.stderr,
                                  creationflags=tools.HIDDEN, check=False).returncode
    except (Stopped, KeyboardInterrupt):
        status(0, "STOPPED. COMPLETE MOVIES ARE READY TO REUSE.")
        return 7
    except WrongDisc as ex:
        print(ex)
        return 3
    except NoSpace as ex:
        print(ex)
        return 8
    except Exception as ex:
        print(f"HD cinematics: {ex}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
