#!/usr/bin/env python3
"""Unpack native release archives the same way the updater will.

Use --run only on a trusted local build for this host. The tests never need a
retail disc, a graphics context, an update server or a second compiler.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""

import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

if __package__:
    from . import stage_windows_compiler, update_gold
else:
    import stage_windows_compiler
    import update_gold

TARGETS = ("windows-x64.zip", "windows-x64-full.zip", "linux-x64.tar.gz", "macos-arm64.tar.gz")
REQUIRED = ("LICENSE", "LICENSE-ADDENDUM.md", "NOTICE", "QUICKSTART.txt", "VERSION.txt", "CHANGELOG.md",
            "katana-recomp/LICENSE", "katana-recomp/NOTICE", "katana-recomp/third_party/libchdr/LICENSE.txt",
            "katana-recomp/tools/chd.py", "katana-recomp/tools/gdrom.py",
            "tools/update_gold.py", "tools/build_gold.py", "tools/mkg_mcp.py", "tools/import_skull.py",
            "tools/skull_pc.py", "tools/lobby_server.py", "docs/play.md", "docs/updates.md", "docs/native.md",
            "tools/check_sound_pack.py", "docs/sound.md", "docs/hd-packs.md", "recipes/hd-v1.json", "recipes/hd-v2.json",
            "tools/hd_recipes.py", "tools/hd_sound/README.md", "tools/hd_sound/cues.c",
            "tools/hd_sound/inventory.py", "tools/hd_sound/upscale.py",
            "katana-recomp/runtime/play/kr_hifi.c", "katana-recomp/runtime/play/kr_hifi.h",
            "docs/screenshots/setup-gui.png", "docs/screenshots/setup-updates.png",
            "docs/screenshots/setup-sound.png", "docs/screenshots/setup-hd.png",
            "docs/screenshots/setup-ready.png", "docs/screenshots/setup-movies.png",
            "docs/screenshots/setup-hd-v2.png", "docs/screenshots/setup-ready-v2.png",
            "tools/movie_pack.py", "tools/movie_tools.py", "tools/movie_store.py", "tools/movie_hybrid.py",
            "recipes/cinematics-v1.json", "docs/cinematics.md",
            "native/crossing.png", "tools/zone_art.py", "native/mkg_crossing.h",
            "native/movies-us-v1.006.csv", "native/mkg_cinema.c", "native/mkg_cinema.h",
            "native/mkg_recomp_movie.c", "native/mkg_mpeg.h", "native/mkg_cinema_index.h",
            "play/controls.txt", "play/controls-2p.txt", "play/controls-2pads.txt", "sdl3/LICENSE.txt")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def inspect(root, version, target):
    win = target.startswith("windows-")
    full = target == update_gold.FULL_TARGET
    ext = ".exe" if win else ""
    launcher, setup, player = ("OpenMKGold" + ext, "OpenMKGold-Setup" + ext, "sdl3/OpenMKGold-game" + ext)
    required = [*REQUIRED, launcher, setup, player, "tools/recomp_gold.py", "data/known-files.json",
                "native/mkg_files.c", "native/mkg_roster.c", "sdl3/include/SDL3/SDL.h",
                "katana-recomp/recomp/sh4/emit.py", "katana-recomp/tools/recompile.py",
                "katana-recomp/tools/play.py", "katana-recomp/runtime/play/kr_play.c"]
    if win:
        required += ["SDL3.dll", "sdl3/lib/libSDL3.dll.a", "python/python.exe", "python/python314.dll", "python/python314.zip",
                     "python/python314._pth", "python/LICENSE.txt", "python/_ssl.pyd"]
    else:
        required.append("sdl3/libSDL3.so.0" if target.startswith("linux-") else "sdl3/libSDL3.0.dylib")
    for name in ("WINDOWS_FULL.txt", "toolchain", "source"):
        require((root / name).exists() == full, f"Wrong variant for {name} in {root.name}")
    if full:
        required += ["source/native/crossing.png", "source/native/mkg_crossing.h", "source/tools/zone_art.py",
                     "source/native/mkg_cinema.c", "source/BUILD.txt", "source/tools/native_game.py", "source/engine/game.c",
                     "source/port/process.c", "source/native/enhancements-us-v1.006.csv",
                     "source/katana-recomp/runtime/play/kr_hifi.c", "source/katana-recomp/runtime/play/kr_hifi.h",
                     "source/katana-recomp/runtime/play/kr_gl.c", "sdl3/include/SDL3/SDL.h",
                     "sdl3/lib/libSDL3.dll.a", "tools/llvm-notices/clang.txt"]
        required.extend("toolchain/" + name for name in stage_windows_compiler.members())
    for name in required:
        path = root / name
        require(path.is_file() and path.stat().st_size, f"Missing or empty {name} in {root.name}")
    require((root / "VERSION.txt").read_text(encoding="ascii").strip() == version, "Wrong version")
    require((root / setup).read_bytes() == (root / launcher).read_bytes(), "Inconsistent setup entry points")
    if not win and os.name != "nt":
        for name in (launcher, setup, player):
            require(os.access(root / name, os.X_OK), f"Missing executable permission for {name}")
    for path in root.rglob("*"):
        parts = {s.lower() for s in path.relative_to(root).parts}
        if "recomp" in parts:
            require(path.is_relative_to(root / "katana-recomp/recomp") and
                    (path.is_dir() or path.suffix == ".py"), f"Unexpected recompiler output in {path}")
        if path.suffix.lower() == ".png":
            require(path.relative_to(root).as_posix() in required, f"Unexpected image in {path}")
        require(not parts.intersection(("game", "hd-v1", "hd-v2", "sounds-hd", "generated", "__pycache__",
                                        "movies-v1", "movie-tools-v1", "movie-mode.txt", "ffmpeg", "ffmpeg.exe",
                                        ".git", "disc.txt", "setup.log", "pack.jsonl")),
                f"Unexpected build or local data in {path}")
        require(path.suffix.lower() not in (".chd", ".gdi", ".cdi", ".bin", ".iso", ".state", ".ppm", ".pyc",
                                            ".img", ".kat", ".wav", ".pcm", ".flac", ".sfd", ".raw", ".adx",
                                            ".pvr", ".pth", ".safetensors", ".whl", ".mkgv", ".m1v", ".mp4"),
                f"Unexpected game or test data in {path}")
    return hashlib.sha256((root / player).read_bytes()).hexdigest()


def exercise(root, target):
    require(target == update_gold.target(root), "Can only execute packages for this platform")
    tmp = root.parent
    test = tmp / "Invalid Disc.chd"
    test.write_bytes(b"This is intentionally not a disc.\n")
    launcher = root / update_gold.EXE
    game = root / "game"
    settings = game / "setup_complete.txt"
    result = subprocess.run([launcher, "--configure", test], cwd=root, timeout=45, capture_output=True)
    log = game / "setup.log"
    require(result.returncode == 1 and log.is_file() and b"WRONG OR UNREADABLE DISC" in log.read_bytes(),
            "Failed the invalid-disc test")
    require(not settings.exists() and not (game / update_gold.PLAYER).exists(), "Invalid disc was installed")
    result = subprocess.run([launcher, "--configure", test, "--hd-packs-v2"], cwd=root,
                            timeout=45, capture_output=True)
    require(result.returncode == 1 and log.is_file() and b"UNMODIFIED US V1.006 DISC" in log.read_bytes()
            and not settings.exists() and not any(game.glob("hd-v*")), "HD pack accepted a bad disc")
    for mode in ("enhanced", "original"):
        result = subprocess.run([launcher, "--configure", test, "--recomp-" + mode], cwd=root,
                                timeout=45, capture_output=True)
        require(result.returncode == 1 and not settings.exists() and
                not list(game.glob("*Recomp*")), f"Invalid disc reached {mode} recomp")
    player = game / update_gold.PLAYER
    shutil.copy2(root / "sdl3" / update_gold.PLAYER, player)
    if os.name == "nt":
        shutil.copyfile(root / "SDL3.dll", game / "SDL3.dll")
        subprocess.run([root / "python/python.exe", "-I", "-B", root / "tools/update_gold.py", "--check"],
                       cwd=root, timeout=20, check=True)
    result = subprocess.run([player, "--no-config", "--print-bindings"], cwd=game, capture_output=True,
                            timeout=20, check=True)
    require(b"start =" in result.stdout, "Could not read player bindings")
    # Exercise the importer's lazy disc-reader imports without any retail data.
    # A missing configuration is the expected stopping point on this empty install.
    python = root / "python/python.exe" if os.name == "nt" else sys.executable
    movies = subprocess.run([python, "-I", "-B", root / "tools/movie_pack.py",
                             "--game", game, "--disc", test, "--intro"],
                            cwd=root, capture_output=True, timeout=20)
    require(movies.returncode != 0 and b"Traceback" not in movies.stderr and
            b"HD cinematics:" in movies.stdout and not (game / "movies-v1").exists() and
            not (game / "movie-tools-v1").exists(), "Cinema builder failed invalid-input check")
    probe = subprocess.run([python, "-I", "-B", root / "tools/import_skull.py", tmp / "missing.dat"],
                           cwd=root, capture_output=True, timeout=20)
    require(probe.returncode == 2 and b"disc.txt" in probe.stderr,
            "The optional stage importer could not load its bundled disc readers")


def verify(archive, run=False):
    match = re.fullmatch(r"openmkgold-(v[0-9]+\.[0-9]+\.[0-9]+(?:-preview)?)-(.+)", archive.name)
    require(match and match[2] in TARGETS, f"Unexpected package name {archive.name}")
    version, target = match.groups()
    full = target == update_gold.FULL_TARGET
    require(0 < archive.stat().st_size <= (update_gold.FULL_LIMIT if full else update_gold.LIMIT),
            "Exceeds updater download limit")
    with tempfile.TemporaryDirectory(prefix="MKG archive ") as tmp:
        root = Path(tmp).resolve() / f"openmkgold-{version}-{target.split('.')[0]}"
        require(not any((p / ".git").exists() for p in root.parents), "Choose temporary storage outside Git")
        root.mkdir()
        update_gold.unpack(archive, root, full=full)
        digest = inspect(root, version, target)
        if run:
            exercise(root, target)
        print(f"Verified {archive.name}, player SHA-256 {digest}")
        return digest


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("archives", nargs="+", type=Path)
    p.add_argument("--run", action="store_true", help="execute locally built native players")
    p.add_argument("--release", metavar="TAG", help="require the complete four-file release")
    args = p.parse_args()
    try:
        if args.release:
            update_gold.version(args.release)
            wanted = {f"openmkgold-{args.release}-{target}" for target in TARGETS}
            require(len(args.archives) == len(wanted) and {a.name for a in args.archives} == wanted,
                    "Expected exactly the four stable release packages")
        windows = {digest for name, digest in ((a.name, verify(a, args.run)) for a in args.archives)
                   if name.endswith(".zip")}
        require(len(windows) < 2, "Windows player builds differ between variants")
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        p.exit(1, f"{exc}\n")


if __name__ == "__main__":
    main()
