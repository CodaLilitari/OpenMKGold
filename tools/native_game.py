#!/usr/bin/env python3
"""Build OpenMKGold from C sources only. No disc or recompiler is used to build the executable.

Run the resulting program with the US V1.006 disc. Build outputs, including the
registry of C functions used by the game's scripts, stay outside the source tree.
"""

from __future__ import annotations

import argparse
import csv
import hashlib
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
KIT = ROOT / "katana-recomp"
RUNTIME = KIT / "runtime"
CHD = KIT / "third_party/libchdr"
# All names come from project sources. In particular, do not scan the disc for
# possible function addresses: the executable has a closed set of valid targets.
ENTRY = re.compile(r"^PORT\(([0-9a-f]{8}), \d+\)", re.M)
SERVICE = re.compile(r"^GAME\(([0-9a-f]{8}), (\w+)\)", re.M)
LIBS = ("kr_disc", "kr_sha256", "kr_mixer", "kr_geometry", "kr_material",
        "kr_texture", "kr_sample", "kr_raster", "kr_state", "kr_maple")


def registry(files, extensions):
    functions = {}
    for source in files:
        text = source.read_text(encoding="utf-8")
        entries = [(a, "port_" + a) for a in ENTRY.findall(text)] + SERVICE.findall(text)
        for address, name in entries:
            if address in functions:
                raise ValueError(f"two C functions for {address} ({functions[address]}, {name})")
            functions[address] = name

    chosen = functions.copy()
    enhanced = {}
    if extensions:
        with (ROOT / "native/enhancements-us-v1.006.csv").open(encoding="utf-8") as f:
            enhanced = {row["address"]: row["function"] for row in csv.DictReader(f)}
        chosen.update(enhanced)
    lines = ["/* Names from OpenMKGold sources only. */"]
    for name in sorted(set(chosen.values()) | set(functions.values())):
        lines.append(f"extern void {name}(kr_ctx *);")
    lines.append("static const kr_fn_entry entries[] = {")
    lines += [f"    {{0x{address}u, {name}}}," for address, name in sorted(chosen.items())]
    lines.append("};")
    # References in the hooks mean 'do the normal thing', bypassing that hook.
    # Every such call must resolve at link time to the corresponding C function.
    aliases = ["/* Originals used by the enhancements are handwritten C too. */"]
    if extensions:
        aliases.extend(f"#define f_{address} {name}" for address, name in sorted(functions.items()))
        aliases.append("#define f_8c02aa40 mkg_material_header")
    return "\n".join(lines) + "\n", "\n".join(aliases) + "\n"


def update(path, content):
    if not path.exists() or path.read_text(encoding="utf-8") != content:
        path.write_text(content, encoding="utf-8", newline="\n")


def revision(files):
    """Version the native simulation separately from the hybrid reference."""
    digest = hashlib.sha256(b"OpenMKGold C host v1\0")
    for path in sorted(set(files), key=lambda p: p.relative_to(ROOT).as_posix()):
        digest.update(path.relative_to(ROOT).as_posix().encode() + b"\0")
        digest.update(path.read_bytes().replace(b"\r\n", b"\n") + b"\0")
    return digest.hexdigest()[:16]


def sdl_flags(sdl):
    if sdl:
        sdl = sdl.resolve()
        if not (sdl / "include/SDL3/SDL.h").is_file():
            raise ValueError(f"{sdl} must contain include/SDL3/SDL.h and lib/")
        return [f"-I{sdl / 'include'}"], [f"-L{sdl / 'lib'}", "-lSDL3"]
    try:
        def pkg(option):
            return shlex.split(subprocess.check_output(
                ["pkg-config", option, "sdl3"], text=True, stderr=subprocess.PIPE))
        return pkg("--cflags"), pkg("--libs")
    except (subprocess.CalledProcessError, FileNotFoundError) as exc:
        raise ValueError("SDL3 development files not found. Set --sdl3 PREFIX or use --headless.") from exc


def build(out, cc, headless=False, enhanced=True, flags=(), sdl=None, *, link_flags=(), headless_driver=None):
    out = Path(out).resolve()
    located = shutil.which(cc)
    if not located:
        raise ValueError(f"Compiler unavailable: {cc}")
    cc = str(Path(located).resolve())
    if sdl:
        sdl = sdl.resolve()
    if out == ROOT or ROOT in out.parents or any((d / ".git").exists() for d in (out, *out.parents)):
        raise ValueError("choose a build directory outside any Git checkout")
    out.mkdir(parents=True, exist_ok=True)
    objects = out / "obj"
    objects.mkdir(exist_ok=True)
    sources = sorted((ROOT / "port").glob("*.c")) + sorted((ROOT / "engine").glob("*.c"))
    dispatch, aliases = registry(sources, enhanced)
    update(out / "registry.inc", dispatch)
    update(out / "originals.h", aliases)

    includes = (ROOT / "port", ROOT / "engine", ROOT / "native", RUNTIME / "include",
                RUNTIME / "src", RUNTIME / "play", out)
    common = ["-std=c11", "-O2", "-ffunction-sections", "-fdata-sections",
              "-fno-strict-aliasing", "-ffp-contract=off", "-DMKG_STANDALONE",
              "-D_DEFAULT_SOURCE", "-DKR_WITH_CHD", *flags]
    common += [f"-I{p}" for p in includes]
    common += [f"-I{CHD/'include'}", f"-I{CHD/'deps/lzma-26.02/include'}",
               f"-I{CHD/'deps/miniz-3.1.2'}", f"-I{CHD/'deps/zstd-1.6.0'}"]
    sdl_link = []
    if headless:
        common += ["-DMKG_HEADLESS"]
    else:
        cflags, sdl_link = sdl_flags(sdl)
        sources.append(ROOT / "native/mkg_cinema.c")
        common += ["-DKR_GL_SCENE_ONLY", *cflags]
        sources += [RUNTIME / "play" / (f + ".c") for f in ("kr_gl", "kr_hifi", "kr_input", "kr_sprite", "kr_texpack")]
    if enhanced:
        common += ["-DMKG_ENHANCED"]
        sources += [ROOT / "native" / f for f in ("mkg_menu_online.c", "mkg_roster.c")]
    else:
        common += ["-DMKG_NO_ENHANCEMENTS"]
    sources += [RUNTIME / "src" / (f + ".c") for f in LIBS]
    sources.append(RUNTIME / "lib/kr_backup.c")
    sources += [RUNTIME / "play" / (f + ".c") for f in ("kr_net", "kr_overlay")]
    identity = [s for s in sources if s.parent != RUNTIME / "play"]
    # The display build links this file, the headless driver does not.
    # Fingerprint the same source set for both peers regardless of output.
    if headless:
        identity.append(ROOT / "native/mkg_cinema.c")
    identity.extend([RUNTIME / "play/kr_net.c", ROOT / "tools/native_game.py"])
    for folder in (ROOT / "engine", ROOT / "port", RUNTIME / "include/kr"):
        identity.extend(folder.glob("*.h"))
    if not enhanced:
        identity.extend(ROOT / "native" / name for name in ("mkg_mpeg.h", "mkg_cinema.h", "mkg_cinema_index.h"))
    else:
        identity.extend((ROOT / "native").glob("mkg_*.h"))
        identity.append(ROOT / "native/enhancements-us-v1.006.csv")
    # Both display builds offer the disc pack builder. Only Enhanced plays
    # the new rooms. Its headless build needs the same simulation page.
    if enhanced or not headless:
        if __package__:
            from . import zone_art
        else:
            sys.path.insert(0, str(ROOT / "tools"))
            import zone_art
        if enhanced:
            identity.extend([ROOT / "tools/zone_art.py", zone_art.MASTER])
        sources.append(zone_art.write_source(out, hd=not headless))
    update(out / "native_revision.h",
           f"#define MKG_NATIVE_REVISION UINT64_C(0x{revision(identity)})\n")
    if headless_driver is not None:
        if not headless:
            raise ValueError("A test driver requires a headless build")
        sources[sources.index(ROOT / "engine/headless.c")] = Path(headless_driver).resolve(strict=True)
    sources.append(CHD / "unity.c")
    win = os.name == "nt"
    binary = "OpenMKGold-native-test" if headless_driver is not None else "OpenMKGold-native"
    result = out / (binary + (".exe" if win else ""))
    link = ["-Wl,-dead_strip"] if sys.platform == "darwin" else ["-Wl,--gc-sections"]
    link += [*sdl_link, *link_flags]
    if win:
        link += ["-lws2_32"]
    elif sys.platform != "darwin":
        link += ["-lm", "-ldl", "-lpthread"]
    compiler = subprocess.check_output([cc, "--version"], cwd=out)
    dependencies = {}
    def compile_one(src):
        # Assertions in the disc codecs embed __FILE__. Keep the useful
        # relative source name without publishing the local checkout path.
        options = (["-w", f"-ffile-prefix-map={CHD}=libchdr"] if src.parent == CHD else
                   ["-Wall", "-Wextra", "-Werror"])
        if src.parent == ROOT / "native":
            options += ["-include", str(out / "originals.h")]
        command = [cc, *common, *options, "-c", str(src)]
        name = objects / (src.stem + ".o")
        stamp = name.with_suffix(".sha256")
        key = hashlib.sha256(compiler + repr(command).encode())
        # A small set of translation units, compiled independently. Hash the
        # included headers too, even on hosts with coarse timestamps.
        def add(path):
            if path in scanned:
                return
            scanned.add(path)
            if path not in dependencies:
                data = path.read_bytes()
                headers = []
                for header in re.findall(rb'^\s*#\s*include\s+"([^"]+)"', data, re.M):
                    for directory in (path.parent, *includes, CHD / "include"):
                        located = directory / header.decode("utf-8")
                        if located.is_file():
                            headers.append(located.resolve())
                            break
                dependencies[path] = (hashlib.sha256(data).digest(), headers)
            digest, headers = dependencies[path]
            key.update(digest)
            for header in headers:
                add(header)
        scanned = set()
        add(src)
        if src.parent == ROOT / "native":
            add(out / "originals.h")
        if src.parent == CHD:
            for p in sorted(CHD.rglob("*")):
                if p.suffix in (".c", ".h"):
                    add(p)
        fingerprint = key.hexdigest()
        if not name.is_file() or not stamp.is_file() or stamp.read_text() != fingerprint:
            temp = name.with_suffix(".part")
            subprocess.run([*command, "-o", str(temp)], cwd=out, check=True)
            temp.replace(name)
            update(stamp, fingerprint)
        return name

    if len(set(s.stem for s in sources)) != len(sources):
        raise ValueError("ambiguous object names")
    built = [compile_one(s) for s in sources]
    # Keep the Windows command below its character limit even in a deep path.
    subprocess.run([cc, *(str(p.relative_to(out)) for p in built), *link, "-o", str(result)],
                   cwd=out, check=True)
    if win and not headless and sdl:
        dll = sdl / "bin/SDL3.dll"
        if dll.is_file() and dll.resolve() != (out / "SDL3.dll").resolve():
            shutil.copyfile(dll, out / "SDL3.dll")
    print(f"Built: {result}")
    return result


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--out", required=True, type=Path)
    p.add_argument("--cc", default=os.environ.get("CC", "cc"))
    p.add_argument("--headless", action="store_true")
    p.add_argument("--sdl3", type=Path, help="SDL3 development prefix, default pkg-config")
    p.add_argument("--classic-only", action="store_true", help="omit enhanced menus and gameplay")
    args = p.parse_args(argv)
    try:
        build(args.out, args.cc, headless=args.headless, enhanced=not args.classic_only, sdl=args.sdl3)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        p.exit(1, f"{exc}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
