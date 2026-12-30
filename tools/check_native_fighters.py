#!/usr/bin/env python3
"""Exercise complete rounds and finishers using the standalone C player.

Uses only the player's own US V1.006 disc, no recompiler or imported states.
One process at a time. All builds, private VMUs and logs stay outside Git.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""

import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

if __package__:
    from . import check_startup, native_game
else:
    import check_startup
    import native_game

sys.path.insert(0, str(Path(__file__).resolve().parent / "port"))
import finish  # noqa: E402

NAMES = list(finish.CHARACTERS)
IDS = dict(zip(NAMES, [20, 19, 16, 21, 18, 2, 13, 3, 14, 4, 7, 12, 1, 9, 0, 11, 10, 6, 5, 8], strict=True))


def selection(name):
    other = NAMES[(NAMES.index(name) + 7) % len(NAMES)]
    pads = [[], []]
    for item in finish.TO_SELECTION.split(","):
        pads[item.startswith("B")].append(item.lstrip("B"))
    presses = []
    ready = 10 + max(finish.walk(presses, 0, finish.CHARACTERS["cyrax"], name, 5730),
                     finish.walk(presses, 1, finish.CHARACTERS["baraka"], other, 5730))
    presses.extend(((ready, 0, finish.LOW_PUNCH), (ready + 8, 1, finish.LOW_PUNCH)))
    for frame, side, button in presses:
        pads[side].extend((f"{frame}:{button:04x}", f"{frame + 6}:0000"))
    at = ready + 1100
    for n, blow in enumerate((finish.HIGH_KICK, finish.HIGH_PUNCH, finish.LOW_PUNCH, finish.LOW_KICK)):
        first = at + 15 + n * 95
        pads[0].extend((f"{first}:{finish.RIGHT:04x}", f"{first + (40 if n else 75)}:0000",
                        f"{first + 90}:{blow:04x}", f"{first + 94}:0000"))
    return other, at, [",".join(pad) for pad in pads]


def environment():
    return {k: v for k, v in os.environ.items()
            if k == "KR_LIBFLAC" or not k.upper().startswith(("MKG_", "KR_"))}


def arcade(player, disc, folder):
    """Play the first tower through the ending and high scores with a fresh VMU."""
    log = folder / "arcade.log"
    with tempfile.TemporaryDirectory(dir=folder) as scratch, log.open("wb") as out:
        env = environment()
        env.update(MKG_P1=check_startup.CASES["arcade"][1], MKG_TEST_ARCADE="1",
                   MKG_DECODE_MOVIES="1", KR_MAPLE_MEMORY=scratch)
        result = subprocess.run([player, disc, "27000"], env=env, cwd=scratch, timeout=360,
                                stdout=out, stderr=subprocess.STDOUT)
    text = log.read_text(encoding="utf-8", errors="replace")
    if result.returncode:
        raise RuntimeError(f"Arcade progression failed, see {log}\n{text[-450:]}")
    print(text.strip().splitlines()[-1], flush=True)


def run(player, disc, folder, name, which, *, runner=(), hashes=None, timeout=120):
    other, at, pads = selection(name)
    env = environment()
    card = folder / "cards"
    card.mkdir(exist_ok=True)
    env.update(MKG_P1=pads[0], MKG_P2=pads[1], MKG_NATIVE_TRACE="2", KR_CLASSIC_MODE="1",
               KR_MAPLE_MEMORY=str(card), MKG_TEST_FINISH=f"{at} {IDS[name]} {IDS[other]} {which}")
    if hashes is not None:
        env["MKG_HASHES"] = str(hashes)
    log = folder / f"{name}-{which}.log"
    with log.open("wb") as out:
        result = subprocess.run([*runner, player, disc, str(at + 2240)], env=env, cwd=folder, timeout=timeout,
                                stdout=out, stderr=subprocess.STDOUT)
    text = log.read_text(encoding="utf-8", errors="replace")
    hits = {int(entry, 16) for entry in re.findall(r"^used ([0-9a-f]{8}) ", text, re.M)}
    expected = list(finish.FATALITIES.values())[which - 1]
    if result.returncode or expected not in hits:
        raise RuntimeError(f"{name} finisher {which} failed, see {log}\n{text[-400:]}")
    print(f"{name} vs {other}, {which}: {len(hits)} entries, {text.strip().splitlines()[-1]}", flush=True)
    return hits


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("disc", type=Path, nargs="?")
    p.add_argument("--work", type=Path, required=True)
    p.add_argument("--cc", default=os.environ.get("CC", "cc"))
    p.add_argument("--fighters", default="all", help="all or a comma-separated list")
    mode = p.add_mutually_exclusive_group()
    mode.add_argument("--arcade", action="store_true", help="also run the first Arcade tower, shortening the round clocks")
    mode.add_argument("--build-only", action="store_true", help="build the driver for tools/compare_players.py")
    args = p.parse_args()
    if not args.build_only and not args.disc:
        p.error("pass the US disc path to play the test fights")
    names = finish.names_of(args.fighters)
    try:
        disc = args.disc.resolve(strict=True) if not args.build_only else None
        work = args.work.resolve()
        player = native_game.build(work, args.cc, headless=True,
                                   headless_driver=native_game.ROOT / "tests/native_finisher.c")
        if args.build_only:
            return
        if args.arcade:
            arcade(player, disc, work)
        hits = set()
        for name in names:
            for move in (1, 2):
                hits.update(run(player, disc, work, name, move))
        print(f"{len(names) * 2} standalone finishers, {len(hits)} distinct C dispatch targets")
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as exc:
        p.exit(1, f"{exc}\n")


if __name__ == "__main__":
    main()
