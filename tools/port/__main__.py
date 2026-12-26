#!/usr/bin/env python3
"""Work on the port: the game's own code rewritten in C, in port/ (docs/port.md).

    python3 -B tools/port table                       after a change in port/: write the replacement table and revision
    python3 -B tools/port coverage                    how much of the game's code is C now
    python3 -B tools/port native [--boot BOOT]        account for the standalone C build against the map
    python3 -B tools/port assets BOOT                 check that the boot data already contains the finished scripts
    python3 -B tools/port read BOOT ADDRESS ...       show routines as short pseudo-code, to read, never to commit
    python3 -B tools/port list BOOT LOW HIGH          the routines of a stretch: size, callers, twins, whether they are C
    python3 -B tools/port check BOOT TRACKS --work D  run the game with every C routine checked against the original

BOOT is 1ST_READ.BIN of the US V1.006 disc and TRACKS its .gdi or .chd. The tools only read them. Nothing made from
the game is written inside the checkout.
"""

import importlib
import os
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
COMMANDS = {"native": "native_report", "assets": "assets", "table": "table", "coverage": "table", "read": "read", "list": "read", "check": "check"}


def main():
    if len(sys.argv) < 2 or sys.argv[1] not in COMMANDS:
        print(__doc__)
        return 0 if len(sys.argv) > 1 and sys.argv[1] in ("-h", "--help") else 2
    command = sys.argv[1]
    try:
        return importlib.import_module(COMMANDS[command]).main(command, sys.argv[2:])
    except BrokenPipeError:                         # "... | head" has seen enough
        os.dup2(os.open(os.devnull, os.O_WRONLY), sys.stdout.fileno())
        return 0


if __name__ == "__main__":
    sys.exit(main())
