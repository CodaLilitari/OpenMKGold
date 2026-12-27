#!/usr/bin/env python3
"""Read-only US V1.006 sound inventory and optional private pack input.

Python 3.10+ and katana-recomp's gdrom.py. No additional dependencies for
an inventory. The optional --cues program uses the game's own speech cuts.
No files are extracted or written by this module.

SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from __future__ import annotations

from dataclasses import dataclass, field
from hashlib import sha256
from pathlib import Path
import argparse
import struct
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check_sound_pack import ASSEMBLED_CUES, banks_from_image, raw_samples

CUE_BANKS = ("MENU.KAT", "FX.KAT", "CH_SUBZ.KAT", "CH_SEKT.KAT")


@dataclass
class Recording:
    key: str
    data: bytes
    rate: int
    pcm: bool = False
    names: list[str] = field(default_factory=list)

    @property
    def samples(self):
        return len(self.data) // 2 if self.pcm else len(self.data) * 2

    @property
    def frames(self):
        return (self.samples * 48000 + self.rate // 2) // self.rate


def assembled(banks, cues):
    data = b"".join(banks[name] for name in CUE_BANKS)
    p = subprocess.run([str(Path(cues).resolve())], input=data, stdout=subprocess.PIPE,
                       timeout=30, check=True)
    cursor = 0
    for i in range(len(ASSEMBLED_CUES)):
        count, = struct.unpack_from("<I", p.stdout, cursor)
        cursor += 4
        end = cursor + count * 2
        if not 0 < count <= 34000 or end > len(p.stdout):
            raise ValueError(f"Invalid speech cue {i}")
        clip = p.stdout[cursor:end]
        if (sha256(clip).hexdigest(), (count * 48000 + 5512) // 11025) != ASSEMBLED_CUES[i]:
            raise ValueError(f"Unexpected assembled cue {i}")
        yield f"ROBOT/{i}", clip, 11025
        cursor = end
    if cursor != len(p.stdout):
        raise ValueError("Unexpected trailing cue data")


def inventory(image, cues=None):
    banks = banks_from_image(image)
    result = {}

    def add(entries, pcm):
        for name, data, rate in entries:
            key = sha256(data).hexdigest()
            rec = result.setdefault(key, Recording(key, data, rate, pcm))
            if (rec.pcm, rec.rate, rec.data) != (pcm, rate, data):
                raise ValueError(f"Ambiguous sound key at {name}")
            rec.names.append(name)

    for name, data in banks.items():
        add(raw_samples(name, data), False)
    if cues is not None:
        add(assembled(banks, cues), True)
    return list(result.values())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--cues", type=Path, help="Optional compiled cues.c helper")
    parser.add_argument("--list", action="store_true", help="Print keys and bank indexes")
    args = parser.parse_args()
    records = inventory(args.disc, args.cues)
    print(f"{sum(len(r.names) for r in records)} entries, {len(records)} distinct files, "
          f"{sum(r.frames for r in records)} frames at 48 kHz")
    if args.list:
        for r in records:
            print(r.key, r.rate, r.samples, r.frames, *r.names)


if __name__ == "__main__":
    main()
