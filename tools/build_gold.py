#!/usr/bin/env python3
"""One-command local builder for OpenMKGold (Mortal Kombat Gold, Dreamcast US V1.006).

Given a user's own Mortal Kombat Gold (US V1.006, T-9701N) `.chd`, `.gdi`, or
extracted tracks directory, this tool:
  1. Verifies the output directory is outside the OpenMKGold Git checkout.
  2. Extracts `1ST_READ.BIN` (via `katana-recomp/tools/dcdisc.py`) and checks its
     SHA-256 against `data/known-files.json`.
  3. Compiles a standalone SDL3/OpenGL `OpenMKGold` executable (or headless runner
     with `--headless`) using Katana's native `gdFs` file library, native VMU `bu*`
     save library, and native Shinobi `pd*` controller library.
  4. Stages `controls.txt`, `controls-2p.txt`, `options.txt`, and `disc.txt` next
     to the binary so launching `OpenMKGold` starts the game immediately.

Nothing derived from the disc is ever written inside the Git repository.
"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
KATANA = ROOT / "katana-recomp"
KNOWN_BUILDS = ROOT / "data" / "known-files.json"
FILES_CSV = ROOT / "native" / "files-us-v1.006.csv"
FILES_C = ROOT / "native" / "mkg_files.c"
BACKUP_CSV = ROOT / "native" / "backup-us-v1.006.csv"
BACKUP_C = ROOT / "native" / "mkg_backup.c"
PAD_CSV = ROOT / "native" / "pad-us-v1.006.csv"
PAD_C = ROOT / "native" / "mkg_pad.c"
ENH_CSV = ROOT / "native" / "enhancements-us-v1.006.csv"
MENU_C = ROOT / "native" / "mkg_menu_online.c"
ROSTER_C = ROOT / "native" / "mkg_roster.c"
CONTROLS_TXT = ROOT / "play" / "controls.txt"
CONTROLS_2P_TXT = ROOT / "play" / "controls-2p.txt"
CONTROLS_2PADS_TXT = ROOT / "play" / "controls-2pads.txt"


def is_inside(path: Path, parent: Path) -> bool:
    try:
        path.resolve().relative_to(parent.resolve())
        return True
    except ValueError:
        return False


def output_allowed(path: Path) -> bool:
    """Only an unpacked release can stage its game next to the launcher."""
    dest = path.resolve()
    for base in (Path(os.path.abspath(path)), dest):
        for parent in (base, *base.parents):
            if parent.name.casefold() == ".git" or os.path.lexists(parent / ".git"):
                return False
    if not is_inside(dest, ROOT):
        return True
    launcher = ROOT / ("OpenMKGold.exe" if os.name == "nt" else "OpenMKGold")
    return dest == ROOT / "game" and launcher.is_file() and (ROOT / "sdl3").is_dir()


def expected_us_v1006_sha256() -> str:
    data = json.loads(KNOWN_BUILDS.read_text(encoding="utf-8"))
    for build in data.get("builds", []):
        if build.get("boot_file", {}).get("sha256"):
            return build["boot_file"]["sha256"].lower()
    raise ValueError(f"no known build SHA-256 found in {KNOWN_BUILDS}")


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest().lower()


def extract_boot(disc: Path, boot_dir: Path) -> Path:
    boot_dir.mkdir(parents=True, exist_ok=True)
    boot = boot_dir / "1ST_READ.BIN"
    if boot.is_file():
        boot.unlink()
    cmd = [
        sys.executable,
        "-B",
        str(KATANA / "tools" / "dcdisc.py"),
        "extract",
        str(disc),
        str(boot_dir),
        "/1ST_READ.BIN",
    ]
    subprocess.run(cmd, check=True)
    boot = boot_dir / "1ST_READ.BIN"
    if not boot.is_file():
        raise RuntimeError(f"dcdisc did not produce {boot}")
    return boot


def build_command(args, boot: Path, scratch: Path) -> list[str]:
    tool = KATANA / "tools" / ("headless.py" if args.headless else "play.py")
    cmd = [sys.executable, "-B", str(tool), str(boot), "--scratch", str(scratch)]
    cc = args.cc
    gui = args.gui
    # The bundled Windows SDK and --gui linker flags target MinGW, not MSVC.
    if (sys.platform == "win32" and gui and not args.headless and args.sdl
            and (args.sdl / "x86_64-w64-mingw32").is_dir()):
        cc = cc or os.environ.get("CC") or "gcc"
    if getattr(args, "windows", False):
        if not cc and os.name != "nt":
            cc = "x86_64-w64-mingw32-gcc"
        gui = True
    if args.headless:
        cmd.append("--build-only")
    else:
        cmd.extend(["--name", "OpenMKGold", "--disc-name", "Mortal Kombat Gold (US V1.006)"])
        if args.sdl:
            cmd.extend(["--sdl", str(args.sdl)])
        if gui:
            cmd.append("--gui")
        if args.discard_intermediates:
            cmd.append("--discard-intermediates")
    if cc:
        cmd.extend(["--cc", cc])
    if args.jobs:
        cmd.extend(["-j", str(args.jobs)])
    if not args.no_native_files:
        cmd.extend(["--overrides", str(FILES_CSV), "--native", str(FILES_C)])
    if not args.no_native_saves:
        cmd.extend(["--overrides", str(BACKUP_CSV), "--native", str(BACKUP_C)])
    if not getattr(args, "no_native_pad", False):
        cmd.extend(["--overrides", str(PAD_CSV), "--native", str(PAD_C)])
    if not getattr(args, "no_enhancements", False):
        cmd.extend(["--overrides", str(ENH_CSV), "--native", str(MENU_C), "--native", str(ROSTER_C)])
        if module := getattr(args, "fighter_module", None):
            cmd.extend(["--define", "MKG_EXTRA_FIGHTER", "--native", str(module.resolve())])
    return cmd


def write_player_files(out_dir: Path, disc: Path | None, scale: int, msaa: int = 0, wide: bool = False) -> None:
    shutil.copy2(CONTROLS_TXT, out_dir / "controls.txt")
    shutil.copy2(CONTROLS_2P_TXT, out_dir / "controls-2p.txt")
    shutil.copy2(CONTROLS_2PADS_TXT, out_dir / "controls-2pads.txt")
    (out_dir / "saves").mkdir(exist_ok=True)
    (out_dir / "states").mkdir(exist_ok=True)
    lines = [
        "# OpenMKGold default player options (overridden by command-line arguments)",
        "--bindings controls.txt",
        "--memory saves",
        "--states states",
        f"--scale {scale}",
    ]
    if msaa in (2, 4, 8):
        lines.append(f"--msaa {msaa}")
    if wide:
        lines.append("--wide")
    (out_dir / "options.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    if disc is not None:
        (out_dir / "disc.txt").write_text(str(disc.resolve()) + "\n", encoding="utf-8")


def find_built_binary(output_text: str, headless: bool) -> Path:
    for line in reversed(output_text.splitlines()):
        if line.startswith("Built:"):
            return Path(line.split("Built:", 1)[1].strip())
    raise RuntimeError(f"could not locate built binary in tool output:\n{output_text[-1500:]}")


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "disc",
        nargs="?",
        type=Path,
        help="path to Mortal Kombat Gold (US V1.006) .chd, .gdi, or tracks folder",
    )
    parser.add_argument(
        "--out",
        required=True,
        type=Path,
        help="output folder outside the Git checkout where OpenMKGold will be built and staged",
    )
    parser.add_argument(
        "--boot",
        type=Path,
        help="existing extracted 1ST_READ.BIN (skips extraction from disc)",
    )
    parser.add_argument("--scale", type=int, default=2, help="default internal HD scale in options.txt (default: 2)")
    parser.add_argument(
        "--msaa",
        type=int,
        choices=(0, 2, 4, 8),
        default=0,
        help="default MSAA sample count in options.txt (0, 2, 4, or 8; default: 0)",
    )
    parser.add_argument(
        "--wide",
        action="store_true",
        help="enable true 16:9 widescreen (unstretched 2D HUD) in options.txt",
    )
    parser.add_argument("--cc", help="C compiler (e.g. gcc, clang, x86_64-w64-mingw32-gcc)")
    parser.add_argument("--sdl", type=Path, help="SDL3 prefix or unpacked MinGW/VC archive")
    parser.add_argument("--gui", action="store_true", help="build Windows GUI binary without console window")
    parser.add_argument(
        "--windows",
        action="store_true",
        help="build Windows OpenMKGold.exe (sets --gui, and --cc x86_64-w64-mingw32-gcc on non-Windows hosts)",
    )
    parser.add_argument("-j", "--jobs", type=int, help="parallel compiler jobs (1..8)")
    parser.add_argument("--headless", action="store_true", help="build headless runner instead of SDL3/OpenGL play app")
    parser.add_argument("--no-native-files", action="store_true", help="disable native gdFs files library")
    parser.add_argument("--no-native-saves", action="store_true", help="disable native VMU bu* saves library")
    parser.add_argument("--no-native-pad", action="store_true", help="disable native Shinobi pd* controller library")
    parser.add_argument(
        "--no-enhancements",
        action="store_true",
        help="disable enhanced Main Menu ONLINE entry and expanded Hidden Character Select roster",
    )
    parser.add_argument("--fighter-module", type=Path, metavar="FILE.c",
                        help="replace the two built-in offline robots with one trusted local C module")
    parser.add_argument("--keep-build", action="store_true", help="keep generated C and object files in out/build")
    args = parser.parse_args(argv)
    args.discard_intermediates = not args.keep_build
    if args.fighter_module is not None:
        if args.headless or args.no_enhancements:
            parser.error("--fighter-module requires an enhanced player build")
        if args.fighter_module.suffix != ".c" or not args.fighter_module.is_file():
            parser.error("--fighter-module requires an existing C source file (.c)")

    if args.disc is None and args.boot is None:
        parser.error("provide a disc image/tracks path or --boot PATH/1ST_READ.BIN")

    out_dir = args.out.resolve()
    if not output_allowed(args.out):
        print(
            f"refusing to build in a source tree or Git checkout ({out_dir}); "
            "choose an --out directory outside the repository",
            file=sys.stderr,
        )
        return 2

    out_dir.mkdir(parents=True, exist_ok=True)
    if args.boot is not None:
        boot = args.boot.resolve()
        if not boot.is_file():
            print(f"boot file not found: {boot}", file=sys.stderr)
            return 2
    else:
        disc = args.disc.resolve()
        if not disc.exists():
            print(f"disc path not found: {disc}", file=sys.stderr)
            return 2
        boot = extract_boot(disc, out_dir / "boot")

    expected = expected_us_v1006_sha256()
    actual = sha256_file(boot)
    if actual != expected:
        print(
            f"boot executable SHA-256 mismatch:\n"
            f"  got:      {actual}\n"
            f"  expected: {expected} (Mortal Kombat Gold US V1.006, T-9701N)",
            file=sys.stderr,
        )
        return 1
    print(f"Verified 1ST_READ.BIN: Mortal Kombat Gold US V1.006 ({actual[:16]}...)")

    # Keep builds under the documented path only when requested. Never
    # recursively remove a pre-existing folder in the user's output tree.
    scratch = out_dir / "build" if args.keep_build else Path(tempfile.mkdtemp(prefix="mkg-", dir=out_dir))
    scratch.mkdir(parents=True, exist_ok=True)
    cmd = build_command(args, boot, scratch)
    print("Running:", " ".join(cmd))
    res = subprocess.run(cmd, capture_output=True, text=True)
    sys.stdout.write(res.stdout)
    sys.stderr.write(res.stderr)
    if res.returncode != 0:
        return res.returncode

    built = find_built_binary(res.stdout + "\n" + res.stderr, args.headless)
    suffix = ".exe" if built.suffix.lower() == ".exe" else ""
    target_name = ("kr_headless" if args.headless else "OpenMKGold") + suffix
    dest = out_dir / target_name
    shutil.copy2(built, dest)
    # Copy SDL3.dll beside Windows builds when present
    sdl_dll = built.parent / "SDL3.dll"
    if sdl_dll.is_file():
        shutil.copy2(sdl_dll, out_dir / "SDL3.dll")

    if not args.headless:
        write_player_files(out_dir, args.disc, args.scale, msaa=args.msaa, wide=args.wide)
        print(f"\nOpenMKGold ready at: {dest}")
        print(f"  Launch 1P:          {dest}")
        print(f"  Launch 2P local:    {dest} --bindings {out_dir / 'controls-2p.txt'}")
        print(f"  Launch two pads:    {dest} --bindings {out_dir / 'controls-2pads.txt'}")
        print(f"  Host 2P rollback:   {dest} --host 7845 --input-delay 2 --rollback 8")
        print(f"  Join 2P rollback:   {dest} --join HOST_IP:7845 --rollback 8")
    else:
        print(f"\nHeadless runner ready at: {dest}")

    if not args.keep_build:
        shutil.rmtree(scratch, ignore_errors=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
