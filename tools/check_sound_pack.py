#!/usr/bin/env python3
"""Read-only check of US V1.006 sound data and optional private HD recordings.

Uses Python 3.10+ and the katana-recomp disc reader. Prints counts, or
--list for SHA-256 names, expected frame lengths and zero-based bank
indexes. With --pack, flags malformed files and wrong durations. By default
a partial pack is OK. --complete requires the disc samples and assembled cues.

    python tools/check_sound_pack.py GAME.chd
    python tools/check_sound_pack.py GAME.gdi --pack /path/to/game/sounds-hd

SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from __future__ import annotations

import argparse
from collections import Counter
from hashlib import sha256
from pathlib import Path
import re
import stat
import struct
import sys

BANK_ID = "ded85f7a56d881e00f59e7bc280715f90f1315c408227f2138e89b2959764163"


# US V1.006 metadata only. In mkg_robot_pcm() order, the SHA-256 of the
# assembled mono PCM16LE bytes and its rounded frame count at 48 kHz.
# The first four are name and victory lines. The others are combat cues.
ASSEMBLED_CUES = (
    ("3e951da8a79db9d648f9ae90b9e3f4b4b0c283690f8ce59727dba1000c317bc3", 91812),  # ROBOT/0
    ("c69ba3fa8abf8bd63a21b805a7ba762a2d15eba83a2a14ac6ecdc1da86949a09", 37921),  # ROBOT/1
    ("f11e12aed63b520a7656a9c7e0d67e972f7e291aefaac00771bcc5bf7e3568db", 145258),  # ROBOT/2
    ("12f42d0079cf18d27493453b2f7556bb6ddc91af15eead516be5687a41b3b374", 93431),  # ROBOT/3
    ("20420c7576c4d21daea445d0b94290de76de83f6c8f1caeb550b97d50dac7823", 55293),  # ROBOT/4
    ("9258f19aa5cc4383eaed004b3905a25c1edaea10c24cb46857ed30c676f250ee", 31704),  # ROBOT/5
    ("f81a17012ac9a12f5add637d69e711c70dfd99d2c5c775cb8be78859c1949e82", 37973),  # ROBOT/6
    ("0bc08b9c4f09a516a4ea5d74475dea4207cba4f5e3f6a24c8d3e0992e2a4f7f9", 47552),  # ROBOT/7
    ("88fe62d262c8364ac68b8d6416f8683d8be8114fd72a58fad969ae36e8d93ef4", 53821),  # ROBOT/8
    ("f22c872ab2886eb8397bc93a896907476c36c582d0dceb0846b8aa03fca9a49f", 40916),  # ROBOT/9
    ("f54fcc03716d3a2257a82e3e01a8f59965e9fe97da9d4ef59f3537943e4dc0cc", 37233),  # ROBOT/10
    ("f15c4ce9e64dc4f629e00c8b9b83669a2eded348c9fc5a6dcf3999c397c2c66f", 21751),  # ROBOT/11
    ("1ba729e11ee3eda2ec8e3a63f7ce7a464b45f1ecfef99a9462a6bfaef74a8d35", 41657),  # ROBOT/12
    ("85001a437a98b1aa2efeba774b27e1db43c5ebe83733c418e1e8498b2c25e3a8", 19905),  # ROBOT/13
)


def raw_samples(name, data):
    if len(data) < 4:
        raise ValueError(f"Truncated bank {name}")
    count, = struct.unpack_from("<I", data)
    if not 1 <= count <= 256 or len(data) < 4 + count * 44:
        raise ValueError(f"Invalid bank header in {name}")
    for i in range(count):
        entry, start, size, rate, _, fmt = struct.unpack_from("<6I", data, 4 + i * 44)
        if (entry != 1 or fmt != 4 or rate not in (11025, 22050, 31250) or not 0 < size <= 65536
                or start < 4 + count * 44 or start + size > len(data)):
            raise ValueError(f"Invalid entry {i} in {name}")
        yield f"{name[:-4]}/{i}", data[start:start + size], rate


def samples(name, data):
    for label, encoded, rate in raw_samples(name, data):
        yield label, sha256(encoded).hexdigest(), rate, len(encoded) * 2


def banks_from_image(image):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "katana-recomp/tools"))
    import gdrom
    fingerprint = sha256()
    banks = {}
    with gdrom.open_image(str(image)) as disc:
        entries = [(e.path.upper().lstrip("/"), e) for e in disc.walk() if e.path.upper().endswith(".KAT")]
        if len(entries) != 25 or sum(e.size for _, e in entries) != 8601992:
            raise ValueError("Expected the 25 US V1.006 sound banks")
        for name, e in sorted(entries, key=lambda item: item[0]):
            raw = disc.read_file(e)
            fingerprint.update(name.encode("ascii") + b"\0" + sha256(raw).digest())
            banks[name] = raw
    if fingerprint.hexdigest() != BANK_ID:
        raise ValueError("Unexpected US V1.006 sound bank contents")
    return banks


def inventory(image):
    records = {}
    rates = Counter()
    for name, raw in banks_from_image(image).items():
        for label, key, rate, total in samples(name, raw):
            rates[rate] += 1
            frames = (total * 48000 + rate // 2) // rate
            size, names = records.setdefault(key, (frames, []))
            if frames != size:
                raise ValueError(f"Conflicting durations for {label}")
            names.append(label)
    return rates, records


def with_cues(records):
    result = records.copy()
    for index, (key, frames) in enumerate(ASSEMBLED_CUES):
        if key in result:
            raise ValueError(f"Conflicting sound key for ROBOT/{index}")
        result[key] = (frames, [f"ROBOT/{index}"])
    return result


def wave_frames(path):
    info = path.lstat()
    if (not stat.S_ISREG(info.st_mode)
            or getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT):
        return None
    size = info.st_size
    if not 46 <= size <= 2 * 1024 * 1024 or size % 2:
        return None
    expected = struct.pack("<4sI8sIHHIIHH4sI", b"RIFF", size - 8, b"WAVEfmt ", 16,
                           1, 1, 48000, 96000, 2, 16, b"data", size - 44)
    with path.open("rb") as f:
        return (size - 44) // 2 if f.read(44) == expected else None


def check(folder, records):
    matched = set()
    extra = 0
    bad = []
    for path in folder.iterdir():
        if not re.fullmatch(r"[a-f0-9]{64}\.wav", path.name):
            continue
        frames = wave_frames(path)
        if frames is None:
            bad.append((path.name, "expected a regular 48 kHz mono PCM16 WAV"))
        elif path.stem not in records:
            extra += 1
        elif frames != records[path.stem][0]:
            bad.append((path.name, f"expected {records[path.stem][0]} frames, found {frames}"))
        else:
            matched.add(path.stem)
    return len(matched), extra, bad


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--pack", type=Path)
    parser.add_argument("--complete", action="store_true")
    parser.add_argument("--list", action="store_true")
    args = parser.parse_args(argv)
    if args.complete and not args.pack:
        parser.error("--complete requires --pack")
    try:
        rates, records = inventory(args.disc)
        print(f"25 banks, {sum(rates.values())} entries, {len(records)} distinct recordings")
        for rate, total in sorted(rates.items()):
            print(f"{rate} Hz  {total} entries")
        records = with_cues(records)
        print(f"{len(ASSEMBLED_CUES)} assembled cues, {len(records)} distinct WAVs in a full pack")
        if args.list:
            for key, (frames, names) in sorted(records.items()):
                print(f"{key}.wav  {frames} frames  {', '.join(names)}")
        if args.pack:
            count, extra, bad = check(args.pack, records)
            print(f"Matched {count}/{len(records)} recordings. {extra} additional WAVs. {len(bad)} invalid.")
            for name, reason in bad:
                print(f"{name}  {reason}", file=sys.stderr)
            if bad or (args.complete and count != len(records)):
                return 1
        return 0
    except (ImportError, OSError, ValueError, RuntimeError) as error:
        print(f"Cannot inspect sound data. {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
