#!/usr/bin/env python3
"""Optional US V1.006 recomp players and the developer reference build.

For the native port, use the packaged player or tools/native_game.py. Setup
calls this file as tools/recomp_gold.py only when the player chooses a
recomp. Nothing here is needed to install or start either native mode.

Given a user's own Mortal Kombat Gold (US V1.006, T-9701N) disc image
in CHD or GDI format, this tool:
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
import shlex
import shutil
import subprocess
import sys
import tempfile

if sys.version_info < (3, 10):
    print("OpenMKGold requires Python 3.10 or newer. Found " + sys.version.split()[0] + ".", file=sys.stderr)
    sys.exit(2)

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
PORT_CSV = ROOT / "native" / "port-us-v1.006.csv"
PORT_DIR = ROOT / "port"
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


def tool_python() -> str:
    # Older Smaller updaters start this script with the previous package's
    # embedded Python. Its ._pth points at the previous Katana tools, so
    # play.py would import that version of headless.py and its runtime.
    # Preserve a system interpreter explicitly selected during setup.
    bundled = ROOT / "python" / "python.exe"
    if sys.platform == "win32" and sys.flags.isolated and bundled.is_file():
        current = Path(sys.executable).parent
        if (current.parent / "katana-recomp" / "tools" / "headless.py").is_file():
            return str(bundled)
    return sys.executable


def extract_boot(disc: Path, boot_dir: Path) -> Path:
    boot_dir.mkdir(parents=True, exist_ok=True)
    boot = boot_dir / "1ST_READ.BIN"
    if boot.is_file():
        boot.unlink()
    cmd = [
        tool_python(),
        "-B",
        str(KATANA / "tools" / "dcdisc.py"),
        "extract",
        str(disc),
        str(boot_dir),
        "/1ST_READ.BIN",
    ]
    subprocess.run(cmd, check=True, stderr=subprocess.STDOUT)
    boot = boot_dir / "1ST_READ.BIN"
    if not boot.is_file():
        raise RuntimeError(f"dcdisc did not produce {boot}")
    return boot


def needs_mingw(args) -> bool:
    if getattr(args, "windows", False):
        return True
    if sys.platform != "win32" or args.headless:
        return False
    # The packaged GUI uses the MinGW SDL3 SDK. Keep Clang available for
    # developers using the separate Visual C++ SDK without --gui.
    return args.gui or args.sdl is None or (args.sdl / "x86_64-w64-mingw32").is_dir()


def compiler_name(args) -> str:
    if args.cc:
        return args.cc
    if getattr(args, "windows", False) and sys.platform != "win32":
        return "x86_64-w64-mingw32-gcc"
    # A full Windows package owns its compiler. Ignore unrelated CC settings
    # (including incompatible 32-bit toolchains) unless --cc is explicit.
    if sys.platform == "win32" and needs_mingw(args) and (ROOT / "WINDOWS_FULL.txt").is_file():
        return str(ROOT / "toolchain" / "bin" / "clang.exe")
    if os.environ.get("CC"):
        return os.environ["CC"]
    if needs_mingw(args):
        return "gcc"
    return "clang" if sys.platform == "win32" else "cc"


def check_compiler(args) -> str:
    """Check the exact compiler we will pass to Katana, without building a game."""
    name = compiler_name(args)
    mingw = needs_mingw(args)
    bundled = mingw and sys.platform == "win32" and Path(name) == ROOT / "toolchain" / "bin" / "clang.exe"
    need = "bundled LLVM-MinGW" if bundled else ("x64 MinGW-w64 GCC" if mingw else "GCC or Clang")
    path = shutil.which(name)
    if not path and bundled:
        raise ValueError("Missing toolchain/bin/clang.exe. Extract the complete Windows full ZIP again.")
    if not path:
        raise ValueError(f"Compiler {name!r} not found. Put {need} on PATH or use --cc.")
    path = os.path.abspath(path)
    print(f"Compiler {path}", flush=True)

    def probe(flags, source=""):
        try:
            result = subprocess.run([path, *flags], input=source, capture_output=True,
                                    text=True, errors="replace", timeout=15)
        except (OSError, subprocess.TimeoutExpired) as exc:
            raise ValueError(f"Cannot run {name!r} ({exc}). Check your {need} installation.") from exc
        if result.returncode:
            for output in (result.stdout, result.stderr):
                if output:
                    print(output.rstrip(), file=sys.stderr)
            raise ValueError(f"Compiler check failed. Install {need} with C11 support or use --cc.")
        return result.stdout

    target = probe(["-dumpmachine"]).strip()
    print(f"Target {target}", flush=True)
    if bundled:
        if target != "x86_64-w64-windows-gnu":
            raise ValueError("Unexpected bundled compiler target. Extract the complete Windows full ZIP again.")
    elif mingw and not target.startswith("x86_64-w64-mingw32"):
        raise ValueError("Windows setup needs x64 MinGW-w64 GCC. Check PATH and CC or use --cc.")
    if not mingw and sys.platform in ("linux", "darwin") and sys.platform not in target:
        raise ValueError(f"Choose a native {need} compiler or use --windows for a Windows build.")
    source = """#include <stdint.h>
#if !defined(__GNUC__) && !defined(__clang__)
#error Need GCC or Clang
#endif
_Static_assert(sizeof(uint32_t) == 4, "Expected 32-bit uint32_t");
"""
    if bundled:
        # Linking also checks the bundled driver configuration, linker, Windows
        # headers and runtime libraries before doing any work on the disc.
        source += "#include <windows.h>\nint main(void) { return 0; }\n"
        with tempfile.TemporaryDirectory(prefix="mkg-cc-") as tmp:
            probe(["-std=c11", "-x", "c", "-", "-o", str(Path(tmp) / "probe.exe")], source)
        return path
    if mingw:
        source += "#if defined(__clang__) || !defined(__MINGW64__)\n#error Need x64 MinGW-w64 GCC\n#endif\n"
    probe(["-std=c11", "-x", "c", "-fsyntax-only", "-"], source)
    return path


def build_command(args, boot: Path, scratch: Path) -> list[str]:
    tool = KATANA / "tools" / ("headless.py" if args.headless else "play.py")
    cmd = [tool_python(), "-B", str(tool), str(boot), "--scratch", str(scratch)]
    gui = args.gui or getattr(args, "windows", False)
    if args.headless:
        cmd.append("--build-only")
    else:
        cmd.extend(["--name", "OpenMKGold", "--disc-name", "Mortal Kombat Gold (US V1.006)"])
        if getattr(args, "setup_recomp", None):
            # Share the SDL headers and the exact runtime the launcher ships.
            # Keep paths relocatable for subsequent launches.
            sdl = ROOT / "sdl3"
            cmd.append("--sdl-cflags=" + shlex.join(["-I", str(sdl / "include")]))
            if sys.platform == "win32":
                libs = [str(sdl / "lib/libSDL3.dll.a")]
            elif sys.platform == "darwin":
                libs = [str(sdl / "libSDL3.0.dylib"), "-Wl,-rpath,@executable_path/../sdl3"]
            else:
                libs = [str(sdl / "libSDL3.so.0"), "-Wl,-rpath,$ORIGIN/../sdl3"]
            cmd.append("--sdl-libs=" + shlex.join(libs))
        elif args.sdl:
            cmd.extend(["--sdl", str(args.sdl)])
        if gui:
            cmd.append("--gui")
        if args.discard_intermediates:
            cmd.append("--discard-intermediates")
    compiler = compiler_name(args)
    if not args.headless and Path(compiler) == ROOT / "toolchain" / "bin" / "clang.exe":
        # MinGW's legacy io.h tell() declaration collides with kr_play.c.
        cmd.extend(["--define", "NO_OLDNAMES"])
    cmd.extend(["--cc", compiler])
    if args.jobs:
        cmd.extend(["-j", str(args.jobs)])
    if not args.no_native_files:
        cmd.extend(["--overrides", str(FILES_CSV), "--native", str(FILES_C)])
    if not args.no_native_saves:
        cmd.extend(["--overrides", str(BACKUP_CSV), "--native", str(BACKUP_C)])
    if not getattr(args, "no_native_pad", False):
        cmd.extend(["--overrides", str(PAD_CSV), "--native", str(PAD_C)])
    if not getattr(args, "no_port", False):
        cmd.extend(["--overrides", str(PORT_CSV)])
        for source in sorted(PORT_DIR.glob("*.c")):
            cmd.extend(["--native", str(source)])
    elif not args.headless:
        cmd.extend(["--define", "MKG_NO_PORT"])              # the online rules name the port
    if not args.headless:
        cmd.extend(["--define", "MKG_RECOMP_CINEMA",
                    "--overrides", str(ROOT / "native/movies-us-v1.006.csv"),
                    "--native", str(ROOT / "native/mkg_cinema.c"),
                    "--native", str(ROOT / "native/mkg_recomp_movie.c")])
        if getattr(args, "no_enhancements", False):
            cmd.extend(["--define", "MKG_FILM_ORIGINAL"])
    if not getattr(args, "no_enhancements", False):
        cmd.extend(["--overrides", str(ENH_CSV), "--native", str(MENU_C), "--native", str(ROSTER_C)])
        module = getattr(args, "fighter_module", None)
        if module:
            cmd.extend(["--define", "MKG_EXTRA_FIGHTER", "--native", str(module.resolve())])
    return cmd


def prepare_build(args, boot, scratch):
    cmd = build_command(args, boot, scratch)
    if not getattr(args, "no_enhancements", False):
        # Embedded Windows Python runs in isolated mode.
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        import zone_art
        cmd.extend(["--native", str(zone_art.write_source(scratch))])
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


def package_recomp(args):
    """Build exactly one local player. Never overwrite settings or a native player."""
    game = ROOT / "game"
    if (not output_allowed(game) or game.resolve() != game or not game.is_dir() or
            not (ROOT / "VERSION.txt").is_file() or not args.disc or not args.disc.is_file()):
        print("Use an unpacked release, a real disc and a writable game folder outside Git.", file=sys.stderr)
        return 1
    original = args.setup_recomp == "original"
    name = "OpenMKGold-Original-Recomp" if original else "OpenMKGold-Enhanced-Recomp"
    print(f"Checking the compiler for {name}.", flush=True)
    dest = game / (name + (".exe" if os.name == "nt" else ""))
    args.gui = sys.platform == "win32"
    args.no_port = True
    args.no_enhancements = original
    args.jobs = 1
    args.discard_intermediates = True
    try:
        args.cc = check_compiler(args)
    except ValueError as exc:
        print(exc, file=sys.stderr)
        return 2
    # Build in a private scratch folder on the same volume. Keep only the
    # finished executable. Inputs and partial builds go away even on failure.
    try:
        with tempfile.TemporaryDirectory(prefix=".recomp-", dir=game) as tmp:
            scratch = Path(tmp)
            boot = extract_boot(args.disc.resolve(), scratch / "boot")
            if sha256_file(boot) != expected_us_v1006_sha256():
                raise ValueError("Recomp requires the original US V1.006 program.")
            print(f"Building {name} from your verified disc. This can take several minutes.", flush=True)
            cmd = prepare_build(args, boot, scratch)
            run = subprocess.run(cmd, cwd=scratch, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                 text=True, errors="replace", timeout=1800)
            print(run.stdout, flush=True)
            run.check_returncode()
            built = find_built_binary(run.stdout, False).resolve(strict=True)
            if not built.is_relative_to(scratch.resolve()) or not built.stat().st_size:
                raise ValueError("Missing recomp build output")
            os.replace(built, dest)
    except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as exc:
        print(f"Cannot prepare {name}: {exc}", file=sys.stderr)
        return 1
    return 0


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "disc",
        nargs="?",
        type=Path,
        help="path to Mortal Kombat Gold (US V1.006) .chd or .gdi",
    )
    parser.add_argument(
        "--out",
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
    parser.add_argument("--check-tools", action="store_true",
                        help="check Python and the C compiler, then exit without a disc or --out")
    parser.add_argument("--cc", help="C compiler name or path (default: packaged compiler, CC, then gcc for Windows setup or cc on Unix)")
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
    parser.add_argument("--no-port", action="store_true",
                        help="run all of the game's own code recompiled, without the routines rewritten in port/")
    parser.add_argument(
        "--no-enhancements",
        action="store_true",
        help="disable enhanced Main Menu ONLINE entry and expanded Hidden Character Select roster",
    )
    parser.add_argument("--fighter-module", type=Path, metavar="FILE.c",
                        help="replace the two built-in offline robots with one trusted local C module")
    parser.add_argument("--keep-build", action="store_true", help="keep generated C and object files in out/build")
    parser.add_argument("--setup-recomp", choices=("enhanced", "original"),
                        help="build a local recomp player in an unpacked release")
    args = parser.parse_args(argv)
    if args.setup_recomp:
        if (args.headless or args.boot or args.out or args.windows or args.fighter_module or
                args.no_native_files or args.no_native_saves or args.no_native_pad or args.check_tools):
            parser.error("--setup-recomp takes a disc image and a mode")
        return package_recomp(args)
    if not args.check_tools and args.out is None:
        parser.error("--out is required for a build")
    args.discard_intermediates = not args.keep_build
    if args.fighter_module is not None:
        if args.headless or args.no_enhancements:
            parser.error("--fighter-module requires an enhanced player build")
        if args.fighter_module.suffix != ".c" or not args.fighter_module.is_file():
            parser.error("--fighter-module requires an existing C source file (.c)")

    if not args.check_tools and args.disc is None and args.boot is None:
        parser.error("provide a disc image path or --boot PATH/1ST_READ.BIN")

    if not args.check_tools and not output_allowed(args.out):
        print(
            f"refusing to build in a source tree or Git checkout ({args.out.resolve()}); "
            "choose an --out directory outside the repository",
            file=sys.stderr,
        )
        return 2

    print(f"Python {sys.version.split()[0]} at {sys.executable}", flush=True)
    try:
        args.cc = check_compiler(args)
    except ValueError as exc:
        print(exc, file=sys.stderr)
        return 2
    if args.check_tools:
        print("Python and C compiler checks passed.")
        return 0

    out_dir = args.out.resolve()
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
    cmd = prepare_build(args, boot, scratch)
    print("Running:", " ".join(cmd), flush=True)
    # Preserve the original order of Katana's status lines and compiler
    # diagnostics in setup.log, including the first error in a long build.
    res = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         text=True, errors="replace")
    if res.returncode != 0:
        sys.stderr.write(res.stdout)
        return res.returncode
    sys.stdout.write(res.stdout)

    built = find_built_binary(res.stdout, args.headless)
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
