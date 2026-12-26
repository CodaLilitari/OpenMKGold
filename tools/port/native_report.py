"""Account for the US V1.006 routine map in the standalone C build.

The reference map splits the original binary more finely than a C program.
This is a source inventory, not a count of paths that have run. See docs/native.md
for how to exercise the game and compare the reference. All suffixes below
refer to 1ST_READ.BIN SHA-256 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
import argparse
from pathlib import Path
import re
import sys

import table

sys.path.insert(0, str(table.ROOT / "tools"))
import native_game  # noqa: E402


# A split inside a routine, literal, delay slot or alignment after it.
# --list prints the C definition associated with each part.
PARTS = {
    "alignment": """06adf0 083a5c 088d14 08d10c 0afe72 0b2912 0b3d3c 0b472c
        0b511e 0b58be 125114 125116 12511a 12511e 1271fe 12a028 12a02a 12a02e
        12a030 12a098 12a1d6 132eb2 138bfa""",
    "inside alignment": "0b8b3e 0bd52e 0bd538 0bf81e 0c0c0c 0c6cbe 0e8e36 13730c",
    "epilogue": """06b7b0 076f80 08edbe 09eed4 0ae662 0b2170 0b7f0c 121922
        12513c 12912a 12a008 12a00a 12a00c 154328""",
    "prologue": """07040e 085068 09f064 0af04c 0b4028 0b64e2 0bdc44 0bf8ca
        122822 1261a2 128d02 128d04 1291c4""",
    "continuation": "062456 062f54 08879e 0900a6 0b1820 0b2982 0c6442 119dd6",
    "literal": "090f18",
    "delay slot": "097a04 12313c",
}

# Unlike the three table writers that also have C entries, the following
# are only used by the original startup code. See assets.verify.
TABLES = """077a60 07f6a0 086aa0 08dce0 092700 095e20 09b5c0 09c7a0 09f640
    0a35a0 0a6ae0 0a7f80 0b59a0 0b6fe0 0c37e0 0ced20 0d31a0 0d93e0 0da260
    0dc6c0 0e0fe0 0f6620 1048c0 107d40 10dd80 1100e0 11d860 12b260 12fc80
    130420 132680 135660 13a700 141860 14fae0 157960 16bd40"""

# Closed list of old platform code without its own native dispatch slot.
# Include unused and unnamed internal helpers instead of counting these as
# separate ports. The host enters its own main loop and calls services directly.
HOST = """05df60 05dfe0 05e040 05e060 05e0e0 05e120 05e2c0 05e2e0 05e360
    05e440 05e620 05e6a0 05e720 05e7c0 05e7e0 05e8e0 05fce0 05ff60 05ffa0
    05ffe0 060100 060140 0601a0 0602a0 060380 0604c0 0604e0 060560 060600
    060660 0606c0 060840 060980 060c20 060c40 060c60 060cc0 060d00 060d20
    060d60 060e60 060fa0 061000 061180 061260 0612e0 0613e0 061420 0614c0
    061500 061520 061540 061560 0616a0 061a80"""


def addresses(items):
    return {0x8C000000 + int(s, 16) for s in items.split()}


def audit(boot=None, verbose=False):
    root = table.ROOT
    routines = table.routines()
    files = [f for d in ("engine", "port") for f in (root / d).glob("*.c")]
    plain, _ = native_game.registry(files, False)
    entries = {int(v, 16) for v in re.findall(r"\{0x([0-9a-f]{8})u,", plain)}
    ported = {address: path for address, _, path in table.ported()}
    if not ported.keys() <= entries:
        raise ValueError("The native registry omits a PORT definition")
    accounted = entries.intersection(routines)
    print(f"{len(accounted)} C entries in the map including {len(ported)} PORT definitions")
    print(f"{len(entries - accounted)} additional startup and library entries")
    reasons = {}
    for kind, suffixes in {**PARTS, "data": TABLES, "host": HOST}.items():
        for address in addresses(suffixes):
            if address in reasons or address in entries or address not in routines:
                raise ValueError(f"Conflicting or obsolete classification for {address:08x}")
            text = kind
            if kind in PARTS:
                # A routine can have several fragments before the next entry.
                owner = max(a for a in entries if a < address)
                if owner not in ported:
                    raise ValueError(f"No C owner for {address:08x}")
                text += f" in or after {owner:08x} ({ported[owner]})"
            elif routines[address]["name"]:
                text += " " + routines[address]["name"]
            reasons[address] = text
    if verbose:
        for address, why in sorted(reasons.items()):
            print(f"{address:08x} {why}")
    missing = set(routines) - accounted - reasons.keys()
    if missing:
        raise ValueError("Unaccounted entries: " + ", ".join(f"{a:08x}" for a in sorted(missing)))
    tables, host = addresses(TABLES), addresses(HOST)
    print(f"{len(reasons) - len(tables) - len(host)} fragments or alignment, "
          f"{len(tables)} preinitialized tables, {len(host)} internal platform entries")
    print(f"Accounted for all {len(routines)} map rows. This is not runtime coverage.")
    if boot:
        import assets
        image = assets.Resources(boot)
        if set(image.constructors()) - entries != tables:
            raise ValueError("The constructor list and table classifications disagree")
        count, words = assets.verify(image)
        print(f"Verified {words} already initialized words across {count} startup routines")


def main(command, argv):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--boot", type=Path, help="also verify initialized data against your 1ST_READ.BIN")
    parser.add_argument("--list", action="store_true", help="show all map rows without individual C entries")
    opts = parser.parse_args(argv)
    try:
        audit(opts.boot, opts.list)
    except (OSError, ValueError) as exc:
        parser.exit(1, f"{exc}\n")
    return 0
