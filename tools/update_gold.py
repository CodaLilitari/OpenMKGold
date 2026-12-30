#!/usr/bin/env python3
"""Opt-in updates for unpacked OpenMKGold releases. Python 3.10+, standard library.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
import argparse
from functools import partial
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import stat
import struct
import subprocess
import sys
import tarfile
import tempfile
import time
import urllib.request
import zipfile

if sys.version_info < (3, 10):
    print("OpenMKGold requires Python 3.10 or newer. Found " + sys.version.split()[0] + ".", file=sys.stderr)
    sys.exit(2)

ROOT = Path(__file__).resolve().parents[1]
REPO = "CodaLilitari/OpenMKGold"
API = f"https://api.github.com/repos/{REPO}/releases/latest"
DOWNLOAD = f"https://github.com/{REPO}/releases/download"
EXE = "OpenMKGold" + (".exe" if os.name == "nt" else "")
PLAYER = "OpenMKGold-game" + (".exe" if os.name == "nt" else "")
LIMIT = 128 * 1024 * 1024
FULL_TARGET = "windows-x64-full.zip"
FULL_LIMIT = 300 * 1024 * 1024
FULL_UNPACKED = 14 * 1024 ** 3 // 10  # 1.4 GiB, including the compiler and headers
FULL_ENTRIES = 18_000


def version(tag: str) -> tuple[int, ...]:
    if not isinstance(tag, str) or not re.fullmatch(r"v[0-9]{1,6}\.[0-9]{1,6}\.[0-9]{1,6}", tag):
        raise ValueError("Expected a stable release tag")
    return tuple(map(int, tag[1:].split(".")))


def target(root=ROOT) -> str:
    machine = platform.machine().lower()
    if sys.platform == "darwin" and machine == "arm64":
        return "macos-arm64.tar.gz"
    if machine in ("x86_64", "amd64"):
        if sys.platform == "win32":
            return FULL_TARGET if (root / "WINDOWS_FULL.txt").is_file() else "windows-x64.zip"
        if sys.platform.startswith("linux"):
            return "linux-x64.tar.gz"
    raise ValueError("No package for this platform")


def fetch(url, timeout):
    request = urllib.request.Request(url, headers={"User-Agent": "OpenMKGold-updater"})
    return urllib.request.urlopen(request, timeout=timeout)


def latest(root):
    label = (root / "VERSION.txt").read_text(encoding="ascii").strip()
    current = version(label.removesuffix("-preview"))
    with fetch(API, 5) as response:
        release = json.loads(response.read(1024 * 1024))
    tag = release["tag_name"]
    if release["draft"] or release["prerelease"]:
        return None
    remote = version(tag)
    if remote < current or (remote == current and not label.endswith("-preview")):
        return None
    package = target(root)
    name = f"openmkgold-{tag}-{package}"
    assets = [item for item in release["assets"] if item["name"] == name]
    if len(assets) != 1:
        raise ValueError("Expected one matching release asset")
    asset = assets[0]
    limit = FULL_LIMIT if package == FULL_TARGET else LIMIT
    if (asset["state"] != "uploaded" or not 0 < asset["size"] <= limit or
            not re.fullmatch(r"sha256:[0-9a-f]{64}", asset.get("digest") or "")):
        raise ValueError("Missing release size or SHA-256 digest")
    return tag, asset


def destination(root, tag):
    return root.parent / f"openmkgold-{tag}-{target(root).split('.')[0]}"


def check(root, force=False):
    stamp = root / "game" / "last-update-check"
    if not force:
        if not (root / "auto-update.txt").is_file():
            return ""
        if stamp.is_file() and 0 <= time.time() - stamp.stat().st_mtime < 86400:
            return ""
    # A disconnected computer should not have to wait at every launch.
    if not force:
        stamp.touch()
    result = latest(root)
    if result and os.path.lexists(destination(root, result[0])):
        return "exists:" + result[0] if force else ""
    return result[0] if result else ""


def download(tag, asset, path):
    digest = hashlib.sha256()
    deadline = time.monotonic() + 300
    # Build the URL from the fixed project and validated tag and target.
    url = f"{DOWNLOAD}/{tag}/{asset['name']}"
    with fetch(url, 30) as response, path.open("xb") as out:
        for chunk in iter(lambda: response.read(256 * 1024), b""):
            if time.monotonic() > deadline:
                raise TimeoutError("Download took too long")
            if out.tell() + len(chunk) > asset["size"]:
                raise ValueError("Oversized download")
            out.write(chunk)
            digest.update(chunk)
    if path.stat().st_size != asset["size"] or "sha256:" + digest.hexdigest() != asset["digest"]:
        raise ValueError("Package size or SHA-256 mismatch")


def unpack(archive, dest, *, full=False):
    """Accept only a single regular file tree in a newly created directory."""
    remaining = FULL_UNPACKED if full else LIMIT * 4
    entries = FULL_ENTRIES if full else 8192

    def member(name, size, open_stream, mode=0):
        nonlocal remaining, entries
        parts = name.replace("\\", "/").rstrip("/").split("/")
        if (parts[0] != dest.name or len(parts) > 32 or
                any(p in ("", ".", "..") or ":" in p or p.endswith((" ", ".")) for p in parts)):
            raise ValueError("Unexpected archive path")
        if len(parts) > 1 and parts[1].casefold() in ("game", "auto-update.txt", ".git"):
            raise ValueError("Unexpected player data in release")
        path = dest.joinpath(*parts[1:])
        if not entries or not path.resolve().is_relative_to(dest.resolve()):
            raise ValueError("Invalid archive layout")
        entries -= 1
        if open_stream is None:
            path.mkdir(parents=True, exist_ok=True)
            return
        if not 0 <= size <= remaining:
            raise ValueError("Unpacked package exceeds limit")
        remaining -= size
        path.parent.mkdir(parents=True, exist_ok=True)
        # Opening before validation could leave a rejected ZIP locked on Windows.
        with open_stream() as stream, path.open("xb") as out:
            shutil.copyfileobj(stream, out)
        if mode & 0o111:
            path.chmod(0o755)

    if archive.suffix == ".zip":
        with zipfile.ZipFile(archive) as z:
            for m in z.infolist():
                mode = m.external_attr >> 16
                if stat.S_IFMT(mode) not in (0, stat.S_IFDIR, stat.S_IFREG):
                    raise ValueError("Unexpected ZIP member")
                directory = m.filename.endswith(("/", "\\"))
                member(m.filename, m.file_size, None if directory else partial(z.open, m), mode)
    else:
        with tarfile.open(archive, "r:gz") as tar:
            for m in tar:
                if not (m.isfile() or m.isdir()):
                    raise ValueError("Unexpected tar member")
                member(m.name, m.size, None if m.isdir() else partial(tar.extractfile, m), m.mode)


def carry_sound_pack(old, new):
    """Keep only canonical local 48 kHz recordings, without following links."""
    def regular(path, check):
        info = path.lstat()
        attrs = getattr(info, "st_file_attributes", 0)
        return check(info.st_mode) and not (attrs & stat.FILE_ATTRIBUTE_REPARSE_POINT)

    source = old / "sounds-hd"
    target = new / "sounds-hd"
    if not os.path.lexists(source) or not regular(source, stat.S_ISDIR):
        return
    if os.path.lexists(target):
        raise ValueError("Unexpected sound directory in the new package")
    remaining = 256 * 1024 * 1024
    for path in source.iterdir():
        if not re.fullmatch(r"[0-9a-f]{64}\.wav", path.name) or not regular(path, stat.S_ISREG):
            continue
        size = path.stat().st_size
        if not 46 <= size <= 2 * 1024 * 1024 or size % 2:
            continue
        with path.open("rb") as f:
            data = f.read(size + 1)
        header = struct.pack("<4sI8sIHHIIHH4sI", b"RIFF", size - 8, b"WAVEfmt ", 16,
                             1, 1, 48000, 96000, 2, 16, b"data", size - 44)
        if len(data) != size or data[:44] != header:
            continue
        remaining -= size
        if remaining < 0:
            raise ValueError("Local sound pack exceeds the 256 MiB update limit")
        target.mkdir(exist_ok=True)
        with (target / path.name).open("xb") as f:
            f.write(data)


DISC_PATHS = {b"--textures": b"textures", b"--sound-pack": b"sounds"}


def managed_line(raw):
    """Recognise complete path arguments only. Keep user paths and comments intact."""
    values = raw.split()
    if len(values) == 2 and values[0] in DISC_PATHS:
        folder = DISC_PATHS[values[0]]
        if values[1] in (b"hd-v1/" + folder, b"hd-v2/" + folder):
            return values[0]
    return None


def updated_options(data):
    lines = []
    for raw in data.splitlines(keepends=True):
        lines.append(raw.replace(b"hd-v1/", b"hd-v2/", 1) if managed_line(raw) else raw)
    return b"".join(lines)


def uses_disc_packs(game):
    """Rebuild managed packs from the disc only when an active option uses them."""
    options = game / "options.txt"
    if options.is_symlink() or not options.is_file():
        return False
    active = set()
    for raw in options.read_bytes().splitlines():
        fields = raw.split(maxsplit=1)
        if not fields:
            continue
        if fields[0] in (b"--original-sound", b"--filter-sound", b"--hd-sound"):
            active.discard(b"--sound-pack")
        if len(fields) == 2 and fields[0] in DISC_PATHS:
            active.discard(fields[0])
            if managed_line(raw):
                active.add(fields[0])
    return bool(active)


def configure(root, dest, tag):
    """Prepare only the new sibling directory. The old player stays usable."""
    old, new = root / "game", dest / "game"
    if ((dest / "VERSION.txt").read_text(encoding="ascii").strip() != tag or
            not (dest / EXE).is_file() or not (dest / "sdl3" / PLAYER).is_file() or
            not (dest / "tools/update_gold.py").is_file()):
        raise ValueError("Wrong package version or missing native player")
    package = target(root)
    if package != target(dest):
        raise ValueError("Wrong package variant")
    if os.name == "nt" and (not (dest / "SDL3.dll").is_file() or
                            not (dest / "python/python.exe").is_file()):
        raise ValueError("Missing Windows runtime")
    disc = Path((old / "disc.txt").read_text(encoding="utf-8").strip())
    if not disc.is_absolute() or not disc.is_file():
        raise ValueError("Original disc unavailable")
    marker = (old / "setup_complete.txt").read_bytes().splitlines()
    cmd = [str(dest / EXE), "--configure", str(disc)]
    # Only carry over a named mode. Never migrate a locally built program,
    # generated code or state snapshot. Rebuild that player's chosen mode
    # with the new release's sources, leaving the old installation intact.
    recomp = None
    for mode, label in (("recomp-original", "Original"), ("recomp-enhanced", "Enhanced")):
        if ("mode=" + mode).encode("ascii") in marker:
            cmd.append("--" + mode)
            recomp = new / ("OpenMKGold-" + label + "-Recomp" + Path(PLAYER).suffix)
            break
    if not recomp and b"enhanced=0" in marker:
        cmd.append("--classic")
    disc_packs = uses_disc_packs(old)
    if disc_packs:
        cmd.append("--hd-packs-v2")
    with (dest / "update-setup.log").open("xb") as log:
        subprocess.run(cmd, cwd=dest, stdout=log, stderr=subprocess.STDOUT, check=True,
                       timeout=(2200 if recomp else 165) + (630 if disc_packs else 0))
    if disc_packs:
        stamp = new / "hd-v2/complete.txt"
        if not stamp.is_file() or stamp.read_bytes() != b"OpenMKGold US V1.006 HD 2\n165 textures\n812 sounds\n":
            raise ValueError("The enabled disc packs were not rebuilt")
    status = new / "setup_complete.txt"
    completed = status.read_bytes().splitlines() if status.is_file() else []
    if (not (new / PLAYER).is_file() or not (new / "saves").is_dir() or
            (new / "disc.txt").read_text(encoding="utf-8").strip() != str(disc) or
            ("version=" + tag).encode() not in completed or b"native=1" not in completed):
        raise ValueError("The new player did not finish disc setup")
    if recomp and (not recomp.is_file() or ("mode=" + mode).encode("ascii") not in completed):
        raise ValueError("The selected recomp was not rebuilt")
    for name in ("options.txt", "controls.txt", "controls-2p.txt", "controls-2pads.txt", "skull.bin"):
        source = old / name
        if source.is_file() and not source.is_symlink():
            if name == "options.txt" and disc_packs:
                (new / name).write_bytes(updated_options(source.read_bytes()))
            else:
                shutil.copyfile(source, new / name)
    carry_sound_pack(old, new)
    if (old / "movies-v1").is_dir() or (old / "movie-mode.txt").is_file():
        # The embedded Windows interpreter does not add this directory.
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        from movie_store import migrate
        migrate(old, new)
    if not (old / "saves").is_symlink():
        for save in (old / "saves").glob("*.bin"):
            if save.is_file() and not save.is_symlink():
                shutil.copyfile(save, new / "saves" / save.name)
    if (root / "auto-update.txt").is_file():
        (dest / "auto-update.txt").touch()
    (new / "last-update-check").touch()


def install(root, approved):
    result = latest(root)
    if not result or result[0] != approved:
        raise ValueError("Release changed since confirmation")
    tag, asset = result
    dest = destination(root, tag)
    if any((parent / ".git").exists() for parent in (root, *root.parents)):
        raise ValueError("Use an unpacked release outside Git")
    if os.path.lexists(dest):
        raise FileExistsError("Update folder already exists")
    with tempfile.TemporaryDirectory(prefix="openmkgold-") as tmp:
        archive = Path(tmp) / asset["name"]
        download(tag, asset, archive)
        # Never merge with a prior installation or replace its player.
        dest.mkdir()
        try:
            unpack(archive, dest, full=target(root) == FULL_TARGET)
            configure(root, dest, tag)
        except Exception:
            # Retain the failed setup log for diagnosis, outside the new folder.
            # A GUI launcher can have no stdout on Windows. Its own log
            # contains the disc check and the reason setup stopped.
            log = dest / "game" / "setup.log"
            if not log.is_file() or not log.stat().st_size:
                log = dest / "update-setup.log"
            if log.is_file():
                try:
                    shutil.copyfile(log, root / "game" / "last-update-setup.log")
                except OSError:
                    pass
            shutil.rmtree(dest)
            raise
    return dest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--check", action="store_true")
    action.add_argument("--install", metavar="APPROVED_TAG")
    parser.add_argument("--force", action="store_true", help="perform a one-time manual check")
    args = parser.parse_args()
    try:
        result = check(ROOT, args.force) if args.check else install(ROOT, args.install)
    except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError,
            tarfile.TarError, zipfile.BadZipFile) as error:
        print(f"Update failed: {error}", file=sys.stderr)
        return 1
    if result:
        sys.stdout.buffer.write((str(result) + "\n").encode("utf-8"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
