"""The MKGV1 video-only format shared by Setup and the update helper.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from __future__ import annotations

from hashlib import sha256
import json
from pathlib import Path
import re
import shutil
import struct

if __package__:
    from .movie_tools import plain, subdir
else:
    from movie_tools import plain, subdir

ROOT = Path(__file__).resolve().parents[1]
RECIPE = ROOT / "recipes/cinematics-v1.json"
MODE = "movie-mode.txt"
DIRECTORY = "movies-v1"
PROFILES = {"portable": b"MKGV1P\r\n", "hybrid": b"MKGV1H\r\n"}
HEADER = struct.Struct(">8s32sII32s")
BLOCK = 65536
LIMIT = 2048 * BLOCK
END = b"\0\0\1\xb7"
BOOT = "0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a"


def catalog(path=RECIPE):
    r = json.loads(path.read_text(encoding="ascii"))
    if (r["format"], r["boot_sha256"], r["source"], r["output"], r["fps"]) != (
            "MKGV1", BOOT, [320, 240], [960, 720], 30):
        raise ValueError("Unsupported cinematic recipe")
    films = {}
    for item in r["movies"]:
        name = item["movie"]
        if not (re.fullmatch(r"MV[A-Z0-9]{1,6}\.SFD", name) and name not in films and
                re.fullmatch(r"[a-f0-9]{64}", item["sha256"]) and
                0 < item["bytes"] <= 64 * 1024**2 and 0 < item["frames"] <= 3630):
            raise ValueError("Invalid cinematic recipe entry")
        films[name] = item
    if len(films) != 46 or sum(f["frames"] for f in films.values()) != 54702:
        raise ValueError("Incomplete cinematic catalog")
    return films


def pack_path(root, profile, item):
    return subdir(subdir(root, DIRECTORY), profile) / (item["movie"] + ".mkgv")


def sequence_header(header):
    return (header[:7] == b"\0\0\1\xb3\x3c\x02\xd0" and len(header) >= 8
            and header[7] & 15 == 5)


def write_pack(stream, destination, profile, item):
    """Read an encoder's seekable output. Index just its checksums in RAM."""
    size = stream.seek(0, 2)
    if not 12 <= size <= LIMIT:
        raise ValueError("Unexpected video size")
    stream.seek(0)
    header = stream.read(8)
    if not sequence_header(header):
        raise ValueError("Expected MPEG-1 at 960x720 and 30 Hz")
    stream.seek(-4, 2)
    if stream.read(4) != END:
        stream.seek(0, 2)
        stream.write(END)
        size += len(END)
        if size > LIMIT:
            raise ValueError("Encoded movie exceeds format limit")
    stream.seek(0)
    index = b"".join(sha256(block).digest() for block in iter(lambda: stream.read(BLOCK), b""))
    with destination.open("xb") as dst:
        dst.write(HEADER.pack(PROFILES[profile], bytes.fromhex(item["sha256"]), item["frames"],
                              size, sha256(index).digest()))
        dst.write(index)
        stream.seek(0)
        shutil.copyfileobj(stream, dst)


def valid(path, profile, item):
    """Check every block including the tail before resume or update."""
    if not path.is_file() or not plain(path):
        return False
    with path.open("rb") as src:
        raw = src.read(HEADER.size)
        if len(raw) != HEADER.size:
            return False
        magic, digest, frames, size, index_hash = HEADER.unpack(raw)
        if (magic != PROFILES[profile] or digest.hex() != item["sha256"] or
                frames != item["frames"] or not 12 <= size <= LIMIT):
            return False
        length = (size + BLOCK - 1) // BLOCK * 32
        if path.stat().st_size != HEADER.size + length + size:
            return False
        index = src.read(length)
        if sha256(index).digest() != index_hash:
            return False
        for offset in range(0, length, 32):
            data = src.read(BLOCK)
            if offset == 0 and not sequence_header(data):
                return False
            if sha256(data).digest() != index[offset:offset + 32]:
                return False
        src.seek(-4, 2)
        return src.read(4) == END


def migrate(old, new):
    """Copy complete films only, even if a build was interrupted or is disabled."""
    if not old.is_dir() or not plain(old):
        return
    root = old / DIRECTORY
    if root.is_dir() and plain(root):
        films = catalog()
        for profile in PROFILES:
            folder = root / profile
            if not folder.is_dir() or not plain(folder):
                continue
            for item in films.values():
                src = folder / (item["movie"] + ".mkgv")
                if not valid(src, profile, item):
                    continue
                dest = pack_path(new, profile, item)
                with src.open("rb") as inp, dest.open("xb") as out:
                    shutil.copyfileobj(inp, out)
                if not valid(dest, profile, item):
                    raise ValueError("Could not verify the updated cinematic pack")
    source = old / MODE
    if source.is_file() and plain(source) and source.stat().st_size <= 10:
        mode = source.read_bytes()
        if mode in (b"portable\n", b"hybrid\n", b"off\n"):
            (new / MODE).write_bytes(mode)
