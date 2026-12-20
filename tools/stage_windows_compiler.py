"""Stage the C-only Windows x64 subset of a pinned LLVM-MinGW archive.

Run only in the release builder, never on a player's machine. The upstream
archive is verified before reading members. Neither its installer nor the
other development tools or architectures are part of an OpenMKGold ZIP.
"""
from pathlib import Path
import argparse
import hashlib
import shutil
import zipfile

VERSION = "20261215"
ARCHIVE = f"llvm-mingw-{VERSION}-ucrt-x86_64"
SHA256 = "3a8a99a53ba23f48e8f9c41214e3170a97aeb1b0b7d9dd2eb4e2c514669a2797"
BIN = {
    "x86_64-w64-windows-gnu.cfg", "mingw32-common.cfg",
    "clang.exe", "clang-23.exe", "ld.lld.exe", "libclang-cpp.dll", "libLLVM-23.dll",
    "libc++.dll", "libunwind.dll",
}
CRT = "x86_64-w64-mingw32"
LIBS = {
    "ws2_32", "mingw32", "unwind", "moldname", "mingwex", "msvcrt", "gdi32",
    "comdlg32", "advapi32", "shell32", "user32", "kernel32",
}
OBJECTS = {"crt2.o", "crtbegin.o", "crtend.o"}
BUILTINS = "lib/clang/23/lib/windows/libclang_rt.builtins-x86_64.a"
COPYING = {"COPYING", "COPYING.MinGW-w64.txt", "COPYING.MinGW-w64-runtime.txt",
           "COPYING.winpthreads.txt", "COPYING.winstorecompat.txt"}
TOOLS = Path(__file__).resolve().parent


def members():
    """Include only the headers used by the supported OpenMKGold player."""
    files = {"LICENSE.TXT", BUILTINS}
    files.update(f"bin/{item}" for item in BIN)
    files.update(f"{CRT}/lib/{item}" for item in OBJECTS)
    files.update(f"{CRT}/lib/lib{name}.a" for name in LIBS)
    files.update(f"{CRT}/share/mingw32/{item}" for item in COPYING)
    for name in (TOOLS / "windows_clang_headers.txt").read_text(encoding="ascii").splitlines():
        if not name or name.startswith("#"):
            continue
        if (not name.startswith(("include/", "lib/clang/23/include/"))
                or not name.endswith(".h") or ".." in name or "\\" in name or ":" in name):
            raise ValueError(f"Unexpected compiler header {name}")
        files.add(name)
    return files


def stage_compiler(archive, root):
    with archive.open("rb") as stream:
        digest = hashlib.sha256()
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    if digest.hexdigest() != SHA256:
        raise ValueError("LLVM-MinGW SHA-256 mismatch")
    destination = root / "toolchain"
    destination.mkdir()
    with zipfile.ZipFile(archive) as package:
        for name in sorted(members()):
            target = destination / name
            target.parent.mkdir(parents=True, exist_ok=True)
            with package.open(f"{ARCHIVE}/{name}") as src, target.open("xb") as out:
                shutil.copyfileobj(src, out)
    (root / "WINDOWS_FULL.txt").write_text(
        f"OpenMKGold Windows x64 full package with LLVM-MinGW {VERSION}.\n"
        "Keep the python and toolchain folders beside OpenMKGold.exe.\n"
        "See NOTICE, tools/llvm-notices and toolchain/LICENSE.TXT for compiler credits and licenses.\n",
        encoding="utf-8",
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    stage_compiler(args.archive, args.root)
