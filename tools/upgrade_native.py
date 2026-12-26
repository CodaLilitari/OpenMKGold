#!/usr/bin/env python3
"""Compatibility entry point for updaters through OpenMKGold v1.1.8.

The release builder places this file at tools/build_gold.py in an unpacked
package. Older updaters invoke that name, then rename the installed player.
No compiler, SDK, or generated game code is used for this handoff.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
import argparse
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
EXT = ".exe" if os.name == "nt" else ""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--sdl", type=Path)
    parser.add_argument("--gui", action="store_true")
    parser.add_argument("--no-enhancements", action="store_true")
    args = parser.parse_args()
    game = ROOT / "game"
    if args.out.resolve() != game or game.exists():
        parser.error("Expected a newly unpacked OpenMKGold update folder")
    command = [ROOT / ("OpenMKGold" + EXT), "--configure", args.disc.resolve(strict=True)]
    if args.no_enhancements:
        command.append("--classic")
    subprocess.run(command, cwd=ROOT, check=True, timeout=160)
    (game / ("OpenMKGold-game" + EXT)).rename(game / ("OpenMKGold" + EXT))


if __name__ == "__main__":
    main()
