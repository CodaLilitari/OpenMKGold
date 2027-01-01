#!/usr/bin/env python3
"""Stage a native, disc-free OpenMKGold package outside the checkout.

Run on the target platform. See docs/native.md for examples. The package can
be opened directly or archived with --archive. No player data are read.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import tarfile
from urllib.parse import quote, unquote
import zipfile

if __package__:
    from . import hd_recipes, native_game as native
else:
    import hd_recipes
    import native_game as native

ROOT = native.ROOT
KIT = native.KIT
PROFILES = ("controls.txt", "controls-2p.txt", "controls-2pads.txt")
HELPERS = ("update_gold.py", "mkg_mcp.py", "lobby_server.py", "import_skull.py", "skull_pc.py",
           "check_sound_pack.py", "hd_recipes.py",
           "movie_pack.py", "movie_tools.py", "movie_store.py", "movie_hybrid.py")
NOTICES = ("LICENSE", "LICENSE-ADDENDUM.md", "NOTICE")
TAG = re.compile(r"v[0-9]{1,6}\.[0-9]{1,6}\.[0-9]{1,6}(-preview)?")


def external(path):
    path = Path(path).resolve()
    if ROOT == path or ROOT in path.parents or any((d / ".git").exists() for d in (path, *path.parents)):
        raise ValueError("Package and object directories must be outside Git")
    return path


def copy(source, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    if not source.is_file():
        raise ValueError(f"Missing package source: {source}")
    shutil.copyfile(source, dest)
    if os.name != "nt":
        dest.chmod(0o755 if source.stat().st_mode & 0o111 else 0o644)


def copy_files(source, dest, names):
    for name in names:
        copy(source / name, dest / name)


def package_name(tag, full):
    if not TAG.fullmatch(tag):
        raise ValueError("Use a version like v1.2.0 or v1.2.0-preview")
    machine = platform.machine().lower()
    if full and sys.platform != "win32":
        raise ValueError("The optional developer package is Windows x64 only")
    if sys.platform == "darwin" and machine == "arm64":
        suffix = "macos-arm64"
    elif machine in ("x86_64", "amd64") and sys.platform == "win32":
        suffix = "windows-x64-full" if full else "windows-x64"
    elif machine in ("x86_64", "amd64") and sys.platform.startswith("linux"):
        suffix = "linux-x64"
    else:
        raise ValueError("Unsupported release platform")
    return f"openmkgold-{tag}-{suffix}"


def portable_guides(root, tag):
    """Keep offline guide links local. Leave source and gameplay images online.

    The launcher screenshots ship with each player. Other screenshots belong
    to the source documentation and must not become implicit remote embeds.
    A local preview need not have a corresponding public tag.
    """
    def reference(match):
        image, label, url = match.groups()
        name, mark, fragment = url.partition("#")
        if not name or ":" in name or name.startswith("/"):
            return match[0]
        path = (guide.parent / unquote(name)).resolve()
        if not path.is_relative_to(root) or path.exists():
            return match[0]
        relative = path.relative_to(root).as_posix()
        if tag.endswith("-preview") or relative.startswith("katana-recomp/"):
            return label if image or relative in label else f"{label} (`{relative}`)"
        kind = "tree" if (ROOT / relative).is_dir() else "blob"
        upstream = f"https://github.com/CodaLilitari/OpenMKGold/{kind}/{tag}/{quote(relative)}"
        return f"[{label}]({upstream}{mark}{fragment})"

    for guide in (root / "README.md", root / "CHANGELOG.md", *(root / "docs").glob("*.md")):
        text = guide.read_text(encoding="utf-8")
        linked = re.sub(r"(!?)\[([^\[\]\n]+)\]\(([^)\n]+)\)", reference, text)
        if linked != text:
            guide.write_text(linked, encoding="utf-8")


def archive(root):
    for entry in root.rglob("*"):
        if entry.is_symlink() or not (entry.is_dir() or entry.is_file()):
            raise ValueError(f"Expected a regular file or directory: {entry}")
    if os.name == "nt":
        dest = root.with_name(root.name + ".zip")
        with zipfile.ZipFile(dest, "x", zipfile.ZIP_DEFLATED, compresslevel=6) as out:
            for path in sorted(root.rglob("*")):
                if path.is_file():
                    out.write(path, path.relative_to(root.parent).as_posix())
    else:
        dest = root.with_name(root.name + ".tar.gz")
        with tarfile.open(dest, "x:gz", format=tarfile.PAX_FORMAT) as out:
            out.add(root, arcname=root.name)
    return dest


def launcher(work, cc, prefix, tag, link):
    cflags, libs = native.sdl_flags(prefix)
    exe = work / ("OpenMKGold.exe" if os.name == "nt" else "OpenMKGold")
    header = work / "release_version.h"
    header.write_text(f'#define MKG_VERSION "{tag}"\n', encoding="ascii")
    cmd = [cc, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-include", header,
           *cflags, ROOT / "launcher/mkg_setup.c", *libs, *link]
    cmd += ["-ladvapi32", "-luser32"] if os.name == "nt" else ["-lm"]
    subprocess.run([*cmd, "-o", exe], cwd=work, check=True)
    return exe


def relocate_macos(launcher, player, library):
    def deps(binary):
        return [s.split(" (compatibility")[0].strip() for s in
                subprocess.check_output(["otool", "-L", binary], text=True).splitlines()[1:]]

    library.chmod(0o755)
    subprocess.run(["install_name_tool", "-id", "@rpath/libSDL3.0.dylib", library], check=True)
    for binary, path in ((launcher, "@executable_path/sdl3/libSDL3.0.dylib"),
                         (player, "@executable_path/../sdl3/libSDL3.0.dylib")):
        linked, = [dep for dep in deps(binary) if re.search(r"/libSDL3(?:\.\d+)*\.dylib$", dep)]
        if linked != path:
            subprocess.run(["install_name_tool", "-change", linked, path, binary], check=True)
        if path not in deps(binary):
            raise ValueError("Incorrect SDL3 dependency")
    for binary in (library, launcher, player):
        if any(dep.startswith(("/usr/local/", "/opt/homebrew/")) for dep in deps(binary)):
            raise ValueError(f"Unbundled Homebrew dependency in {binary}")
        subprocess.run(["codesign", "--force", "--sign", "-", "--timestamp=none", binary], check=True)
        subprocess.run(["codesign", "--verify", "--strict", binary], check=True)


def quickstart(tag, full):
    name = "OpenMKGold.exe" if os.name == "nt" else "./OpenMKGold"
    setup = "OpenMKGold-Setup.exe" if os.name == "nt" else "./OpenMKGold-Setup"
    note = ("Updates use the included Python runtime." if os.name == "nt" else
            "Optional updates need Python 3.10 or later.")
    extra = "For Recomp, install Python 3.10 or later and a C compiler."
    if os.name == "nt":
        extra = ("Windows Full includes the Recomp compiler and the native C sources."
                 if full else "For Recomp, install x64 MinGW-w64 GCC or use Windows Full.")
    return f"""OpenMKGold {tag}

Two versions, four Play buttons
The true native C port runs directly and reads your disc for game data.
Recomp builds a separate player by statically recompiling the Dreamcast program
from your disc. Allow several minutes the first time you use each Recomp mode.
{extra}

                            Native (ready to play)      Recomp (build on first use)
Online and extra fighters   Play Native Enhanced Port   Play Enhanced Recomp
Original roster and menus   Play Native Classic Port    Play Original Recomp

First launch
1. Extract the entire archive to a new folder you can write to.
2. Open {name} and choose Browse Disc Image or drop your .chd or .gdi
   onto the window. Use your own US V1.006 (Rev 1) disc. Keep .gdi tracks together.
3. Set the display and choose Play Native Enhanced Port. For the original
   roster and rules, choose Play Native Classic Port. Both native modes come ready
   to run. Keep your disc image in place.
4. Open {name} again to start the last mode you chose. To switch modes or
   change your settings, open {setup}.
   If the disc moves, select it again. Save data lives in game/saves.

Optional HD packs
Allow 350 MB for textures and sound. Choose Build HD Packs > Build Art and Sound.
Setup builds 4x arenas and portraits, 2x fighters and 48 kHz sound from your disc.
Choose Play to save. In Setup, Picture and HD Sound can be changed separately.

HD Cinematics (optional)
1. In Build HD Packs > HD Cinematics, select Portable and choose Preview Intro.
   Get FFmpeg asks before downloading the encoder. Windows includes Python.
   On Linux and macOS, movie builds need Python 3.10 or later.
2. Hold Space or the bottom gamepad button for the original picture. Release for
   HD. Press Enter, Start or Esc to return. The game still uses the disc audio.
3. Keep just the intro or use Build All 46 (allow 2 GB per recipe). To continue
   a stopped build, choose Resume Build. See docs/cinematics.md for RTX Hybrid.
4. Recipe controls the build. Pick Portable or RTX Hybrid under Playback to use
   those movies, or Disc for the originals. Return to Setup and choose Play to
   save. Movies you have not built still play from the disc.

Upgrading from an earlier version
Back up game/saves first. Check for Updates installs a new copy beside the old
one after you approve it. Keep quick states with the mode and version that
created them. For manual VMU transfers, see docs/updates.md.

Automatic checks start off. Turn them on in Setup or use Check for Updates.
{note}

Try the ceiling break
In either Enhanced mode, choose Practice. From Church, tap Right four times on
Kombat Zone to select Drowned Line. Get close, hold Down and press High Punch.
If the hit lands without a knockout, the fight moves to the roof. Listen for the
ceiling cracking and rubble landing before the fighter. Original and HD sound
both work. See docs/arenas.md for details.

Playing online
To play together, use the same release and choose Play Native Enhanced Port
on both computers. In Online, Player 1 chooses Create Lobby and Player 2
chooses Direct Join. For relay rooms and connection help, see docs/online.md.
Two Enhanced Recomp players can also play together. Both players must choose
the same engine.

Read docs/play.md, docs/controls.md and docs/updates.md for details.
Never run commands or patches from unsolicited comments.
"""


def stage_recomp_sources(root, prefix):
    """Sources for the two optional local builds. No derived code or disc files."""
    copy(ROOT / "tools/build_gold.py", root / "tools/recomp_gold.py")
    copy(ROOT / "tools/zone_art.py", root / "tools/zone_art.py")
    copy(ROOT / "native/crossing.png", root / "native/crossing.png")
    copy(ROOT / "data/known-files.json", root / "data/known-files.json")
    copy_files(ROOT / "native", root / "native", (
        "mkg_files.c", "mkg_backup.c", "mkg_pad.c", "mkg_menu_online.c", "mkg_roster.c",
        "movies-us-v1.006.csv", "mkg_cinema.c", "mkg_recomp_movie.c",
        "files-us-v1.006.csv", "backup-us-v1.006.csv", "pad-us-v1.006.csv", "enhancements-us-v1.006.csv",
        *(p.name for p in (ROOT / "native").glob("mkg_*.h"))))
    kit = root / "katana-recomp"
    copy_files(KIT / "tools", kit / "tools",
               ("dcdisc.py", "chd.py", "gdrom.py", "headless.py", "play.py", "recompile.py"))
    for name, pattern in (("recomp", "*.py"), ("runtime", "*.[ch]"), ("third_party/libchdr", "*.[ch]")):
        source = KIT / name
        copy_files(source, kit / name, (p.relative_to(source) for p in source.rglob(pattern) if p.is_file()))
    copy_files(prefix / "include/SDL3", root / "sdl3/include/SDL3",
               [p.name for p in (prefix / "include/SDL3").glob("*.h")])
    if os.name == "nt":
        copy(prefix / "lib/libSDL3.dll.a", root / "sdl3/lib/libSDL3.dll.a")


def stage_developer_files(root, compiler):
    """Preserve the Full upgrade channel and make its optional tools usable."""
    if __package__:
        from . import stage_windows_compiler as stage
    else:
        import stage_windows_compiler as stage
    if compiler.is_file():
        stage.stage_compiler(compiler, root)
    else:
        # An existing, previously staged toolchain may be reused for local builds.
        copy_files(compiler, root / "toolchain", stage.members())
        copy(compiler.parent / "WINDOWS_FULL.txt", root / "WINDOWS_FULL.txt")
    copy_files(ROOT / "tools/llvm-notices", root / "tools/llvm-notices",
               ("clang.txt", "compiler-rt.txt", "libcxx.txt", "libcxxabi.txt",
                "libunwind.txt", "lld.txt", "wrapper.txt"))
    dev = root / "source"
    # Include only the native build inputs. In particular, do not copy a kit
    # checkout, a test build or a locally generated reference into a release.
    for name in ("engine", "port"):
        copy_files(ROOT / name, dev / name, [p.name for p in (ROOT / name).glob("*.[ch]")])
    copy_files(ROOT / "native", dev / "native",
               ["mkg_menu_online.c", "mkg_roster.c", "mkg_cinema.c", "enhancements-us-v1.006.csv",
                *(p.name for p in (ROOT / "native").glob("mkg_*.h"))])
    copy_files(ROOT / "tools", dev / "tools", ("native_game.py", "zone_art.py"))
    copy(ROOT / "native/crossing.png", dev / "native/crossing.png")
    runtime = dev / "katana-recomp/runtime"
    copy_files(native.RUNTIME, runtime, (
        *(p.relative_to(native.RUNTIME) for p in native.RUNTIME.rglob("*.h")),
        *(f"src/{unit}.c" for unit in native.LIBS),
        *(f"play/{unit}.c" for unit in ("kr_gl", "kr_hifi", "kr_input", "kr_net", "kr_sprite", "kr_texpack", "kr_overlay")),
        "lib/kr_backup.c"))
    copy_files(native.CHD, dev / "katana-recomp/third_party/libchdr",
               [p.relative_to(native.CHD) for p in native.CHD.rglob("*")
                if p.is_file() and (p.suffix in (".c", ".h") or p.name in ("README.md", "LICENSE", "LICENSE.txt"))])
    (root / "source/BUILD.txt").write_text(
        "From the top of this unpacked folder, use a terminal and run\n\n"
        "python\\python.exe -B source\\tools\\native_game.py --cc toolchain\\bin\\clang.exe "
        "--out ..\\my-native-player --sdl3 sdl3\n\n"
        "Copy SDL3.dll from this folder beside your player, then pass your own disc path.\n"
        "This is optional. To play, open OpenMKGold.exe at the top of the package.\n", encoding="utf-8")


def stage(args):
    hd_recipes.catalog(json.loads(hd_recipes.RECIPE.read_text(encoding="utf-8")))
    name = package_name(args.version, bool(args.compiler))
    root = external(args.dest) / name
    work = external(args.work)
    if root.exists() or root.is_symlink() or root == work or root in work.parents:
        raise ValueError(f"Select a new package location separate from the build directory: {root}")
    prefix = args.sdl3.resolve(strict=True)
    cc = shutil.which(args.cc)
    if not cc:
        raise ValueError(f"Compiler unavailable: {args.cc}")
    cc = str(Path(cc).resolve())
    win = os.name == "nt"
    mac = sys.platform == "darwin"
    if win and not args.python:
        raise ValueError("Supply the official embeddable Python directory for Windows updates")
    player_flags, setup_flags = [], []
    if win:
        player_flags = setup_flags = ["-mwindows", "-Wl,--no-insert-timestamp"]
        if "clang" not in Path(cc).name.lower():
            player_flags = setup_flags = [*player_flags, "-static-libgcc"]
    elif mac:
        player_flags = setup_flags = ["-Wl,-headerpad_max_install_names"]
    else:
        player_flags = ["-Wl,-rpath,$ORIGIN/../sdl3"]
        setup_flags = ["-Wl,-rpath,$ORIGIN/sdl3"]

    built = native.build(work, cc, sdl=prefix, link_flags=player_flags)
    launch = launcher(work, cc, prefix, args.version, setup_flags)
    for binary in (built, launch):
        data = binary.read_bytes()
        if any(os.fsencode(folder) in data for folder in (ROOT, work)):
            raise ValueError(f"Local build path in {binary.name}")
    root.mkdir(parents=True)
    player = root / "sdl3" / ("OpenMKGold-game.exe" if win else "OpenMKGold-game")
    copy(built, player)
    copy(launch, root / launch.name)
    copy(args.sdl_license, root / "sdl3/LICENSE.txt")
    if win:
        copy(prefix / "bin/SDL3.dll", root / "SDL3.dll")
        for item in ("python.exe", "python314.zip", "python314.dll", "LICENSE.txt"):
            if not (args.python / item).is_file():
                raise ValueError(f"Missing embeddable runtime file {item}")
        runtime = [p.name for p in args.python.iterdir() if p.is_file() and
                   (p.suffix in (".pyd", ".dll") or p.name in ("python.exe", "pythonw.exe",
                                                               "python.cat", "python314.zip", "LICENSE.txt"))]
        copy_files(args.python, root / "python", runtime)
        (root / "python/python314._pth").write_text("python314.zip\n.\n../katana-recomp/tools\n", encoding="ascii")
    elif mac:
        library = root / "sdl3/libSDL3.0.dylib"
        copy(prefix / "lib/libSDL3.0.dylib", library)
        relocate_macos(root / launch.name, player, library)
    else:
        libdir = args.sdl_lib or prefix / "lib"
        copy(libdir / "libSDL3.so.0", root / "sdl3/libSDL3.so.0")

    # A second entry point lets people change setup without using a shell.
    copy(root / launch.name, root / ("OpenMKGold-Setup.exe" if win else "OpenMKGold-Setup"))
    copy_files(ROOT, root, (*NOTICES, "README.md", "CHANGELOG.md"))
    copy_files(KIT, root / "katana-recomp", NOTICES)
    stage_recomp_sources(root, prefix)
    for f in native.CHD.rglob("LICENSE*"):
        if f.name in ("LICENSE", "LICENSE.txt") and f.is_file():
            copy(f, root / "katana-recomp/third_party/libchdr" / f.relative_to(native.CHD))
    copy_files(ROOT / "play", root / "play", PROFILES)
    copy_files(ROOT / "tools", root / "tools", HELPERS)
    for recipe in (hd_recipes.PREVIOUS, hd_recipes.RECIPE):
        copy(recipe, root / "recipes" / recipe.name)
    copy(ROOT / "recipes/cinematics-v1.json", root / "recipes/cinematics-v1.json")
    copy_files(ROOT / "tools/hd_sound", root / "tools/hd_sound",
               ("README.md", "cues.c", "inventory.py", "upscale.py"))
    copy(ROOT / "tools/upgrade_native.py", root / "tools/build_gold.py")
    copy_files(ROOT / "docs", root / "docs", [f.name for f in (ROOT / "docs").glob("*.md")])
    # Screenshots of the graphical launcher document the controls. No game art.
    copy_files(ROOT / "docs/screenshots", root / "docs/screenshots",
               ("setup-gui.png", "setup-updates.png", "setup-sound.png", "setup-hd.png",
                "setup-movies.png", "setup-ready.png", "setup-hd-v2.png", "setup-ready-v2.png"))
    if args.compiler:
        stage_developer_files(root, args.compiler)
    (root / "VERSION.txt").write_text(args.version + "\n", encoding="ascii")
    (root / "QUICKSTART.txt").write_text(quickstart(args.version, bool(args.compiler)), encoding="utf-8")
    portable_guides(root, args.version)
    return root


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--dest", type=Path, required=True, help="parent for a fresh package folder")
    p.add_argument("--work", type=Path, required=True, help="object cache, separate from the package")
    p.add_argument("--version", required=True, help="stable vX.Y.Z or vX.Y.Z-preview")
    p.add_argument("--cc", default=os.environ.get("CC", "cc"))
    p.add_argument("--sdl3", type=Path, required=True, help="SDL3 development prefix")
    p.add_argument("--sdl-lib", type=Path, help="optional Linux directory containing libSDL3.so.0")
    p.add_argument("--sdl-license", type=Path, required=True, help="SDL3 license file")
    p.add_argument("--python", type=Path, help="Windows embeddable Python 3.14 directory")
    p.add_argument("--compiler", type=Path, help="also stage Windows developer tools from official ZIP")
    p.add_argument("--archive", action="store_true")
    args = p.parse_args()
    try:
        root = stage(args)
        print(f"Staged {root}")
        if args.archive:
            print(f"Packaged {archive(root)}")
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        p.exit(1, f"{exc}\n")


if __name__ == "__main__":
    main()
