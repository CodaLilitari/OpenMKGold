#!/usr/bin/env python3
"""Replay two real controllers with two Native headless builds, one player at a time.

Use a private work directory outside Git. See docs/native.md for an ARM64 example.
By default, only controller input is scripted. --finishers takes test drivers
instead. These shorten the fight and call a finisher after a real knockout.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""

import argparse
from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time

# Grid order and gameplay IDs on the US V1.006 disc. The two extra cyborgs
# retain Scorpion and Sub-Zero's IDs, so check the separate robot field too.
IDS = (20, 19, 16, 21, 18, 2, 13, 3, 14, 4, 7, 12, 1, 9, 0, 11, 10, 6, 5, 8, 0, 15, 17, 22, 4)
STAGES = ((4, "rain"), (4, "red"), (4, "dry"), *((i, "") for i in range(5, 13)),
          *((i, "") for i in range(4)), (13, ""))
MENU_START = 2200
MATCH_TICKS = 16800
START, UP, DOWN, LEFT, RIGHT = 8, 16, 32, 64, 128
LP, LK, HP, HK = 4, 2, 0x400, 0x200
# Right trigger runs, left blocks (port/controllers.c, cabinet). Keep the
# masks in the long fights unchanged so published traces stay replayable.
RUN, BLOCK = 0x10000, 0x20000


@dataclass(frozen=True)
class Match:
    name: str
    one: int
    two: int
    zone: int  # Signed number of Start+Right taps (negative for Left). Zero selects Classic.
    flips: tuple[int, int] = (0, 0)


MATCHES = (
    Match("wind", 1, 24, 1),
    Match("red-rain", 21, 25, 2, (1, 0)),
    Match("dry", 17, 10, 3),
    Match("reptile", 15, 8, 4),
    Match("temple", 13, 6, 5),
    Match("forest", 5, 4, 6),
    Match("prison", 2, 7, 7),
    Match("ice", 18, 23, 8),
    Match("church", 20, 19, 9),
    Match("netherrealm", 14, 9, 10),
    Match("soul", 11, 12, 11),
    Match("goro", 22, 16, 12),
    Match("well", 3, 1, 13),
    Match("gods", 10, 20, 14),
    Match("tomb", 8, 15, 15),
    Match("ladder", 25, 21, -1),
    Match("crossing", 1, 5, -2),
    Match("cinder-row", 1, 5, -3),
    Match("classic", 1, 5, 0),
)


def moves(cell, forward):
    back = LEFT if forward == RIGHT else RIGHT
    # Normal attacks punctuate the motion inputs. Spacing, hit stun, and
    # changes of side can interrupt a move just as they can in a real match.
    specials = {
        1: ((back, back, LK), (back, back, HK), (forward, forward, HK)),
        10: ((DOWN, forward, LP), (DOWN, back, LP)),
        15: ((back, back, LP), (DOWN, back, HP)),
        17: ((RUN | HK,), (DOWN, forward, LP)),
        21: ((back, back, LP), (RUN | HK,), (forward, forward, LK)),
        24: ((forward, forward, LP), (forward, DOWN, back, HP), (back, back, forward, LP)),
        25: ((DOWN, back, LP), (DOWN, forward, LP), (forward, forward, LK)),
    }
    return specials.get(cell, ((DOWN, forward, HP), (back, forward, LK), (DOWN, back, LP)))


def pad(match, side, ticks, *, skip=0):
    """Analog triggers occupy the two high bits of a headless input."""
    keys = []

    def tap(tick, buttons, length=12):
        if keys and tick < keys[-1][0]:
            raise ValueError(f"overlapping input at {tick}")
        keys.extend(((tick, buttons), (tick + length, 0)))

    if side == 0:
        tap(MENU_START, START)
        for tick in (2550, 3000, 3800, 4400, 5000):
            tap(tick, LP)
    else:
        tap(5300, START)
    cell = (match.one, match.two)[side]
    row, col = divmod(cell - 1, 5)
    forward, back = (RIGHT, LEFT) if not side else (LEFT, RIGHT)
    tick = 5730
    for button in [forward] * (4 - col if side else col) + [DOWN] * row:
        tap(tick, button)
        tick += 36
    if not side:
        for _ in range(abs(match.zone)):
            tap(tick, START | (RIGHT if match.zone > 0 else LEFT))
            tick += 36
    for _ in range(match.flips[side]):
        tap(tick, START | LP)
        tick += 110
    tap(6470 + side * 12, LP)

    if match.zone in (-2, -3):
        # P2 launches P1 with a standing opponent at close range. Keep both
        # pads released during the jump and resume the long fight afterward.
        tap(7200, forward, 32 if side else 28)
        if side:
            keys.extend(((7238, DOWN), (7251, DOWN | HP), (7261, DOWN), (7271, 0)))

    specials = moves(cell, forward)
    for n, tick in enumerate(range(7500 + side * 46, ticks, 240)):
        for j, button in enumerate(specials[n % len(specials)]):
            tap(tick + 10 * j, button, 5)
        tap(tick + 64, forward | (UP if n % 3 == side else BLOCK), 30)
        tap(tick + 96, (HK, LP, HP, LK)[(n + side) % 4], 8)
        tap(tick + 138, (DOWN | HP, forward | LK, RUN, back | HK)[(n + 2 * side) % 4])
        tap(tick + 184, (back, forward, DOWN | RUN)[(n + side) % 3], 22)
    return ",".join(f"{t - skip}:{b:x}" for t, b in keys if skip <= t < ticks)


@dataclass(frozen=True)
class Replay:
    trace: list[tuple[int, str]]
    state: dict | set[int]
    sha256: str


def parse_trace(data, ticks):
    """Offline movie playback advances the clock between game ticks."""
    trace = []
    previous = 0
    for line in data.splitlines():
        row = re.fullmatch(rb"([1-9][0-9]*) ([0-9a-f]{16})", line)
        if not row or int(row[1]) <= previous:
            raise ValueError(f"malformed or out-of-order fingerprint after {previous}")
        previous = int(row[1])
        trace.append((previous, row[2].decode("ascii")))
    if not trace or trace[0][0] != 1 or previous != ticks:
        raise ValueError(f"incomplete trace to tick {ticks}, last tick was {previous}")
    return trace


def compare(a, b):
    """Report the first difference even if it disappears before frame 30."""
    if not a or not b:
        raise ValueError("empty comparison")
    if len(a) != len(b):
        raise ValueError(f"different frame counts: {len(a)} vs {len(b)}")
    for (left, _), (right, _) in zip(a, b):
        if left != right:
            raise ValueError(f"different clock ticks: {left} vs {right}")
    different = [(t, x, y) for (t, x), (_, y) in zip(a, b) if x != y]
    checks = [t for t, _, _ in different if not t % 30]
    return {"frames": len(a), "different": len(different),
            "first": different[0] if different else None, "last": different[-1][0] if different else None,
            "multiples_of_30": len(checks), "first_multiple": checks[0] if checks else None}


def selection(match, state):
    if not isinstance(state, dict) or state.get("select_visible") is not False:
        raise ValueError(f"did not reach a match: {state}")
    for side, cell in enumerate((match.one, match.two)):
        player = f"p{side + 1}"
        info = state[player]
        robot = {21: "smoke_purple" if match.flips[side] else "smoke",
                 25: "cyber_sub_zero"}.get(cell)
        if info["fighter_id"] != IDS[cell - 1] or info["robot"] != robot:
            raise ValueError(f"missed {player} cell {cell}: {info}")
    arena = state["arena"]
    index = match.zone - 1 if match.zone > 0 else -1
    if match.zone and (arena["stage_id"], arena["weather"]) != STAGES[index]:
        raise ValueError(f"missed stage {match.zone}: {arena}")


def check_roof(log, *, from_station, name):
    """All three rooms report Gold's index 13. Check what actually happened."""
    station = log.find(" track 32 loop 1")
    roof = log.find(" track 31 loop 1")
    if roof < 0 or (from_station and not 0 <= station < roof):
        raise ValueError(f"{name} missed the expected route to Cinder Row")
    if not from_station and 0 <= station < roof:
        raise ValueError(f"{name} started in Drowned Line instead of Cinder Row")
    if from_station:
        # Rollback can log one tick more than once. Use game time, with the
        # roof music command at age 19 as the anchor for both debris bursts.
        breaks = re.findall(r"music (\d+) track 31 loop 1", log)
        effects = {(int(t), int(sample)) for t, sample in
                   re.findall(r"sfx (\d+) bank 0 sample (\d+) ", log)}
        # Contact and fracture, rolling stone, the first landed pieces,
        # then the second fighter's jump and the hatch settling.
        cues = ((0, 73), (1, 110), (5, 113), (30, 111), (71, 70), (79, 52))
        if not any(all((int(t) + dt, sample) in effects for dt, sample in cues)
                   for t in breaks):
            raise ValueError(f"{name} missed the ceiling break or hatch sounds")
    if not re.search(r"blood spawn pr=8c093ff2 list=31b538 victim=([0-9a-f]+) p1=\1 .* oil=1", log[roof:]):
        raise ValueError(f"{name} missed Cyrax's oil landing mark")


def run(command, match, disc, folder, ticks, timeout):
    folder.mkdir()
    env = {k: v for k, v in os.environ.items()
           if k == "KR_LIBFLAC" or not k.upper().startswith(("MKG_", "KR_"))}
    env.update(MKG_HASHES="trace.txt", MKG_OBSERVE="1", MKG_P1=pad(match, 0, ticks),
               MKG_P2=pad(match, 1, ticks), MKG_CYBER_TRACE="1")
    if match.zone in (-2, -3):
        env["MKG_NATIVE_SOUND"] = "1"
    if not match.zone:
        env["KR_CLASSIC_MODE"] = "1"
    with (folder / "player.log").open("wb") as log:
        player = subprocess.run([*command, disc, str(ticks)], cwd=folder, env=env,
                                stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                stderr=log, timeout=timeout, check=False)
    (folder / "state.json").write_bytes(player.stdout)
    log = (folder / "player.log").read_text(encoding="utf8", errors="replace")
    if player.returncode:
        raise ValueError(f"player exited with {player.returncode}: {log[-700:]}")
    if match.zone in (-2, -3):
        check_roof(log, from_station=match.zone == -2, name=folder.name)
    return checked_trace(folder, log, ticks, json.loads(player.stdout))


def checked_trace(folder, log, ticks, state):
    history = (folder / "trace.txt").read_bytes()
    trace = parse_trace(history, ticks)
    if f"Frames submitted: {len(trace)}" not in log.splitlines():
        raise ValueError("fingerprint count differs from the rendered frame count")
    return Replay(trace, state, hashlib.sha256(b"\n".join(history.splitlines())).hexdigest())


def finisher(driver, command, disc, folder, name, number, timeout):
    """Use the existing Classic finisher fixture, including its knockout and dispatch checks."""
    folder.mkdir()
    hits = driver.run(command[-1], disc, folder, name, number, runner=command[:-1],
                      hashes=folder / "trace.txt", timeout=timeout)
    log = (folder / f"{name}-{number}.log").read_text(encoding="utf8", errors="replace")
    end = re.search(r"^End at (\d+),", log, re.M)
    if not end:
        raise ValueError("missing finisher driver report")
    return checked_trace(folder, log, int(end[1]), hits)


def fight(players, match, disc, work, ticks, timeout):
    # A winner may have gone on to the next selection by the last tick.
    # Replaying this prefix on the first player needs no new game hooks.
    early = run(players[0], match, disc, work / f"{match.name}-check", 9000, timeout)
    selection(match, early.state)
    a = run(players[0], match, disc, work / f"{match.name}-1", ticks, timeout) if ticks > 9000 else early
    if a.trace[:len(early.trace)] != early.trace:
        raise ValueError("first player did not repeat the verified fight")
    b = run(players[1], match, disc, work / f"{match.name}-2", ticks, timeout)
    return a, b, early.state["arena"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("one", type=Path, help="first Native headless executable")
    parser.add_argument("other", type=Path, help="second Native headless executable")
    parser.add_argument("disc", type=Path, help="your US V1.006 image")
    parser.add_argument("--qemu", type=Path, help="run the second binary under this qemu-aarch64")
    parser.add_argument("--sysroot", type=Path, help="target library prefix for QEMU (-L)")
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--case", action="append", choices=[m.name for m in MATCHES], help="repeat to select fights")
    modes.add_argument("--finishers", metavar="FIGHTERS",
                       help="use two native_finisher test drivers with all or comma-separated fighter names")
    parser.add_argument("--work", type=Path, required=True, help="output parent outside Git")
    parser.add_argument("--ticks", type=int, help="clock ticks per run (default: 16800)")
    parser.add_argument("--timeout", type=int, default=900, help="seconds per player per case")
    args = parser.parse_args()
    if args.sysroot and not args.qemu:
        parser.error("--sysroot requires --qemu")
    if args.finishers is not None and args.ticks is not None:
        parser.error("the finisher driver supplies its own tick limit")
    if args.ticks is None:
        args.ticks = MATCH_TICKS
    if not 9000 <= args.ticks <= 36000 or args.timeout <= 0:
        parser.error("choose 9000 to 36000 ticks and a positive timeout")
    parent = args.work.resolve()
    if any((d / ".git").exists() for d in (parent, *parent.parents)):
        parser.error("keep the trace files outside any Git work tree")
    parent.mkdir(parents=True, exist_ok=True)
    try:
        disc = args.disc.resolve(strict=True)
        players = [[p.resolve(strict=True)] for p in (args.one, args.other)]
        if args.qemu:
            prefix = ["-L", args.sysroot.resolve(strict=True)] if args.sysroot else []
            players[1] = [args.qemu.resolve(strict=True), *prefix, *players[1]]
    except OSError as exc:
        parser.error(str(exc))
    if args.finishers is not None:
        if __package__:
            from . import check_native_fighters as driver
        else:
            import check_native_fighters as driver
        names = driver.finish.names_of(args.finishers)
        cases = {f"{name}-{n}": (name, n) for name in names for n in (1, 2)}
    else:
        cases = {m.name: m for m in MATCHES if not args.case or m.name in args.case}
    work = Path(tempfile.mkdtemp(prefix="gold-compare-", dir=parent))
    print(f"Private traces in {work}", flush=True)
    errors, frames = 0, 0
    for key, case in cases.items():
        start = time.monotonic()
        summary = {"name": key}
        print(f"{key}: starting", flush=True)
        try:
            if args.finishers is not None:
                a, b = [finisher(driver, command, disc, work / f"{key}-{i}", *case, args.timeout)
                        for i, command in enumerate(players, 1)]
                summary["entered"] = [len(a.state), len(b.state)]
            else:
                a, b, arena = fight(players, case, disc, work, args.ticks, args.timeout)
                summary["arena"] = arena
            result = compare(a.trace, b.trace)
            summary.update(result, ticks=a.trace[-1][0], sha256=[a.sha256, b.sha256])
            frames += result["frames"]
            if result["different"]:
                raise ValueError(f'{result["different"]} different, first {result["first"]}, '
                                 f'first at a multiple of 30: {result["first_multiple"]}')
            if a.state != b.state:
                raise ValueError("different final observations")
            print(f'{key}: {result["frames"]} identical, {a.sha256}, {time.monotonic() - start:.1f}s', flush=True)
        except (OSError, KeyError, RuntimeError, ValueError, subprocess.TimeoutExpired) as exc:
            print(f"{key}: {exc}", file=sys.stderr, flush=True)
            errors += 1
            summary["error"] = str(exc)
        with (work / "results.jsonl").open("a", encoding="utf8") as output:
            print(json.dumps(summary), file=output)
    print(f"{frames} frame pairs, {errors} failed cases", flush=True)
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())
