#!/usr/bin/env python3
"""Verify the inputs and optional output of OpenMKGold's offline HD recipes.

The native player does the actual work without Python. This independent
check never modifies the disc, pack, installation or source checkout.

    python tools/hd_recipes.py GAME.chd
    python tools/hd_recipes.py GAME.gdi --pack game/hd-v2

SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from __future__ import annotations

import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
import struct
import sys
import zlib

if __package__:
    from . import check_sound_pack as audio
else:
    # Windows also supports running with the isolated, bundled interpreter.
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import check_sound_pack as audio

ROOT = Path(__file__).resolve().parents[1]
RECIPE = ROOT / "recipes/hd-v2.json"
PREVIOUS = ROOT / "recipes/hd-v1.json"
STAMP = b"OpenMKGold US V1.006 HD 2\n165 textures\n812 sounds\n"
PREVIOUS_STAMP = b"OpenMKGold US V1.006 HD 1\n164 textures\n812 sounds\n"


def catalog(recipe, path=ROOT / "engine/hd_catalog.h"):
    """Cross-check the data-only manifest against the compiled constants."""
    text = path.read_text(encoding="ascii")
    disc = recipe["disc"]
    if recipe["id"] == "hd-v2":
        master = ROOT / "native/crossing.png"
        if sha256(master.read_bytes()).hexdigest() != recipe["textures"]["master"]["sha256"]:
            raise ValueError("The crossing painting differs from the recipe")
    if f'boot_sha[] = "{disc["boot_sha256"]}"' not in text:
        raise ValueError("The boot digest differs from the compiled recipe")
    for name in ("images", "banks"):
        entry = disc[name]
        if f'{name}_sha[] = "{entry["sha256"]}"' not in text:
            raise ValueError(f"Wrong {name} digest in {path.name}")
        names = re.findall(r'"([A-Z0-9_]+\.[A-Z]+)"', text)
        names = [n for n in names if n.endswith(entry["extension"])]
        if names != sorted(set(names)) or len(names) != entry["count"]:
            raise ValueError(f"Check the {name} list in {path.name}")


def check_disc(image, recipe):
    import gdrom

    with gdrom.open_image(str(image)) as disc:
        boot = disc.find("1ST_READ.BIN")
        if boot.size != 6326337 or sha256(disc.read_file(boot)).hexdigest() != recipe["disc"]["boot_sha256"]:
            raise ValueError("HD packs require the original US V1.006 disc")
        entries = list(disc.walk())
        for kind in ("images", "banks"):
            spec = recipe["disc"][kind]
            files = sorted((e for e in entries if e.path.upper().endswith(spec["extension"])),
                           key=lambda e: e.path.upper())
            if len(files) != spec["count"] or any(not 0 < e.size <= 6326337 for e in files):
                raise ValueError(f"Wrong {kind} inventory")
            combined = sha256()
            for entry in files:
                combined.update(sha256(disc.read_file(entry)).digest())
            if combined.hexdigest() != spec["sha256"]:
                raise ValueError(f"Original {kind} required. Check the disc and track files.")
            print(f"Verified {len(files)} {kind}")


def check_png(path, scale, master=None):
    match = re.fullmatch(r"(\d+)x(\d+)-[0-9a-f]{16}\.png", path.name)
    if not match or path.is_symlink() or not 57 <= path.stat().st_size <= 17 * 1024 * 1024:
        raise ValueError(f"Unexpected texture {path.name}")
    factors = (scale,) if isinstance(scale, int) else scale
    sizes = {tuple(int(d) * n for d in match.groups()): n for n in factors}
    data = path.read_bytes()
    size = struct.unpack_from(">II", data, 16)
    indexed = master and path.name == master["key"]
    if indexed and sha256(data).hexdigest() != master["sha256"]:
        raise ValueError("The installed crossing sheet differs from the original")
    pixel_format = 3 if indexed else 6  # painting is indexed, all generated pages are RGBA
    if (data[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR"
            or size not in sizes or data[24:29] != bytes((8, pixel_format, 0, 0, 0))):
        raise ValueError(f"Wrong PNG header or dimensions in {path.name}")
    pos, pixels = 8, False
    while pos + 12 <= len(data):
        length, kind = struct.unpack_from(">I4s", data, pos)
        end = pos + 8 + length
        if end + 4 > len(data) or zlib.crc32(data[pos+4:end]) != struct.unpack_from(">I", data, end)[0]:
            raise ValueError(f"Bad PNG chunk in {path.name}")
        pixels |= kind == b"IDAT" and length > 0
        pos = end + 4
        if kind == b"IEND":
            if pixels and length == 0 and pos == len(data):
                return sizes[size]
            break
    raise ValueError(f"Incomplete texture {path.name}")


def check_reference(root, files, expected):
    """Compare just the recipe outputs, including the marker, across builds."""
    aggregate = sha256()
    for name in sorted(path.relative_to(root).as_posix() for path in files):
        digest = sha256()
        with (root / name).open("rb") as stream:
            for block in iter(lambda: stream.read(256 * 1024), b""):
                digest.update(block)
        aggregate.update(f"{digest.hexdigest()}  {name}\n".encode("ascii"))
    actual = aggregate.hexdigest()
    if actual != expected:
        raise ValueError(f"Pack differs from the reference build. Got {actual}, expected {expected}")
    print(f"Matched the reference pack byte for byte. SHA-256 {actual}")


def check_pack(image, root, recipe, *, exact=False):
    """Check the exact keys, PNG dimensions and CRCs, WAV headers and durations."""
    stamp = PREVIOUS_STAMP if recipe["id"] == "hd-v1" else STAMP
    if (root / "complete.txt").read_bytes() != stamp:
        raise ValueError("Missing or outdated completion marker")
    outputs = [root / "complete.txt"]
    for kind, suffix in (("textures", ".png"), ("sounds", ".wav")):
        spec = recipe[kind]
        files = sorted((root / kind).glob("*" + suffix), key=lambda path: path.name)
        names = "".join(path.name + "\n" for path in files).encode("utf-8")
        if len(files) != spec["count"] or sha256(names).hexdigest() != spec["names_sha256"]:
            raise ValueError(f"Unexpected {kind} filenames or count in {root}")
        if kind == "textures":
            big = [p.name for p in files if check_png(p, spec["scale"], spec.get("master")) == 4]
            if "fourfold" in spec:
                expected = spec["fourfold"]
                digest = sha256("".join(name + "\n" for name in big).encode("ascii")).hexdigest()
                if (len(big) != expected["count"] or digest != expected["names_sha256"]
                        or spec["master"]["key"] not in big):
                    raise ValueError("Unexpected set of 4x textures")
                print(f"Matched {len(big)} 4x textures and {len(files) - len(big)} 2x textures")
        else:
            _, records = audio.inventory(image)
            records = audio.with_cues(records)
            count, extra, bad = audio.check(root / kind, records)
            if (bad or extra or count != len(records) or
                    sum(frames for frames, _ in records.values()) != spec["frames"]):
                raise ValueError(f"Wrong sound format or duration. {bad[:1]}")
        outputs.extend(files)
        print(f"Matched {len(files)} {kind}")
    if exact:
        check_reference(root, outputs, recipe["reference_pack_sha256"])


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--pack", type=Path, help="Check a built HD folder as well")
    parser.add_argument("--exact", action="store_true", help="Also compare the pack bytes with the reference build")
    args = parser.parse_args(argv)
    if args.exact and not args.pack:
        parser.error("--exact requires --pack")
    sys.path.insert(0, str(ROOT / "katana-recomp/tools"))
    try:
        import gdrom
    except ImportError as error:
        print(f"Cannot load the disc reader. {error}", file=sys.stderr)
        return 2
    try:
        manifest = RECIPE
        if args.pack and (args.pack / "complete.txt").read_bytes() == PREVIOUS_STAMP:
            manifest = PREVIOUS
        recipe = json.loads(manifest.read_text(encoding="utf-8"))
        check_disc(args.disc, recipe)
        if args.pack:
            check_pack(args.disc, args.pack, recipe, exact=args.exact)
        return 0
    except (OSError, ValueError, RuntimeError, KeyError, gdrom.GdRomError, gdrom.ChdError) as error:
        print(f"Cannot verify HD recipes. {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
