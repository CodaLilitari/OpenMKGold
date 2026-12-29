#!/usr/bin/env python3
"""Run deterministic headless checks against a local US V1.006 build and tracks.

Each case runs the headless runner to a virtual-cycle target with an
optional Maple controller script, reduces the runner's log to a small
summary (frame, render and TA counters, sampled script presses, menu
dispatch hits) and compares the SHA-256 of that summary with the digest
pinned in data/summary-sha256-us-v1.006.json. --record re-pins.

Usage:
    check_startup.py RUNNER BOOT TRACKS [--suite NAME|all] [--record]

Environment: KR_LIBFLAC is passed through when set (WSL builds need it to
read the cdfl-compressed tracks). All other KR_* variables are set by the
checker itself so a stray environment cannot change a run. MKG_PORT_EXACT
makes a runner with the port (docs/port.md) take interrupts at the same
cycle as one without, so the digests hold for both.
"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FRAME_CYCLES = 200_000_000 // 60  # KR_FRAME_CYCLES in kr/kr.h
DIGESTS = ROOT / "data" / "summary-sha256-us-v1.006.json"
NATIVE_DIGESTS = ROOT / "data" / "summary-sha256-native-us-v1.006.json"
WATCH = "8c060a60"  # the menu/input dispatch with the byte jump table

ARCADE = ("2200:0008,2212:0000,2550:0004,2562:0000,3000:0004,3012:0000,"
          "3800:0004,3812:0000,4400:0004,4412:0000,5000:0004,5012:0000,"
          "5300:0080,5550:0084,5580:0080,5700:0000")
VERSUS = ("2200:0008,2212:0000,2550:0004,2562:0000,3000:0004,3012:0000,"
          "3800:0004,3812:0000,4400:0004,4412:0000,5000:0004,5012:0000,"
          "B5300:0008,B5312:0000,5900:0004,5912:0000,"
          "B6000:0004,B6012:0000,6400:0080,B6450:0040")
OPTIONS = ("2200:0008,2212:0000,2550:0010,2562:0000,2620:0004,2632:0000,"
           "2950:0020,2962:0000,3020:0004,3032:0000")
PRACTICE = ("2200:0008,2212:0000,2550:0010,2562:0000,2610:0010,2622:0000,"
            "2700:0004,2712:0000,3200:0080,3212:0000,3300:0004,3312:0000,"
            "3700:0080,3712:0000,3770:0080,3782:0000,3850:0004,3862:0000,"
            "4300:0004,4312:0000,4800:0080,5000:0084,5020:0080,5100:0400,5120:0000")
# 2 on 2: nobody plays, so the first fighter loses and his partner steps in.
PAIRS = ("2200:0008,2212:0000,2550:0004,2562:0000,2800:0080,2812:0000,"
         "3000:0004,3012:0000,3800:0004,3812:0000,4000:0080,4012:0000,"
         "4200:0004,4212:0000,5000:0004,5012:0000,5400:0004,5412:0000")
COMBAT = (VERSUS + ",6550:0480,6570:0080,B6580:0042,B6600:0040,"
          "6620:0280,6640:0000,B6650:0440,B6670:0000")

CASES = {
    "logos": (6_000_000_000, ""),
    "title": (7_500_000_000, ""),
    "options": (12_000_000_000, OPTIONS),
    "practice": (19_000_000_000, PRACTICE),
    "arcade": (20_000_000_000, ARCADE),
    "versus": (23_000_000_000, VERSUS),
    "combat": (24_000_000_000, COMBAT),
    "pairs": (26_000_000_000, PAIRS),
}

ERRORS = ("unresolved jump", "gdrom read failed", "call to unknown function",
          "ignoring KR_MAPLE_SCRIPT")


def run_runner(runner, boot, tracks, cycles, script, with_disc=True):
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("KR_")}
    if "KR_LIBFLAC" in os.environ:
        env["KR_LIBFLAC"] = os.environ["KR_LIBFLAC"]
    env.update(KR_CYCLES=str(cycles), KR_TIMEOUT="600", KR_WATCH=WATCH, MKG_PORT_EXACT="1")
    if with_disc:
        env["KR_DISC"] = str(tracks)
    if script:
        env["KR_MAPLE_SCRIPT"] = script
    result = subprocess.run(
        [str(runner), str(boot), "0x8C010000"],
        capture_output=True, env=env, timeout=900)
    return result.returncode, result.stderr.decode("utf-8", "replace")


def row(log, marker, pattern):
    for line in log.splitlines():
        if marker in line:
            m = re.search(pattern, line)
            if m:
                return m
    raise ValueError(f"missing summary row {marker!r}")


def presses(script, log):
    """Check the game sampled exactly the scripted button changes."""
    expected = []
    for index, change in enumerate((c for c in script.split(",") if c), 1):
        port = "A"
        if change[0] in "ABCDabcd":
            port, change = change[0].upper(), change[1:]
        frame, mask = change.split(":")[:2]
        expected.append((frame, str(index), mask.upper(), port))
    got = []
    for frame, index, mask, port in re.findall(
            r"Maple frame (\d+) sampled script entry (\d+) \(0x([0-9A-F]+)\)(?: on port ([A-D]))?",
            log):
        got.append((frame, index, mask, port or "A"))
    if got != expected:
        raise ValueError(f"controller did not sample the expected changes: "
                         f"expected {expected}, got {got}")
    return got


def summarize(case, target, script, code, log):
    for marker in ERRORS:
        if marker in log:
            raise ValueError(f"runner reported {marker!r}")
    if code != 0:
        raise ValueError(f"runner exited {code}")
    stop = row(log, "cycle target at virtual cycle ",
               r"(\d+) \(frame (\d+)\)(?:, pr [0-9a-f]{8} sr [0-9a-f]{8})?")
    cycles, frame = int(stop.group(1)), int(stop.group(2))
    if cycles < target or frame != cycles // FRAME_CYCLES:
        raise ValueError("inconsistent cycle target or virtual frame")
    metrics = row(log, "yuv_textures=",
                  r"yuv_textures=(\d+) ta_blocks=(\d+) render_requests=(\d+)")
    yuv, blocks, renders = (int(metrics.group(i)) for i in (1, 2, 3))
    ta = row(log, "ta polygons=",
             r"ta polygons=(\d+) sprites=(\d+) modifiers=(\d+) textured=(\d+) "
             r"vertices=(\d+) strips=(\d+)")
    watch = row(log, "watch " + WATCH,
                r"hits=(\d+)")
    hits = int(watch.group(1))
    got = presses(script, log)
    if not renders or not blocks:
        raise ValueError("expected graphics activity")
    if case in ("options", "practice", "arcade", "versus", "combat") and not hits:
        raise ValueError("menu dispatch was never entered")
    return {
        "case": case,
        "cycles": cycles,
        "frame": frame,
        "yuv": yuv,
        "ta_blocks": blocks,
        "render_requests": renders,
        "polygons": int(ta.group(1)),
        "textured": int(ta.group(4)),
        "vertices": int(ta.group(5)),
        "strips": int(ta.group(6)),
        "menu_hits": hits,
        "presses": len(got),
    }


def digest(summary):
    canonical = json.dumps(summary, sort_keys=True, separators=(",", ":"))
    return hashlib.sha256(canonical.encode()).hexdigest()


def check_nodisc(runner, boot, tracks):
    code, log = run_runner(runner, boot, tracks, 300_000_000, "", with_disc=False)
    if "return to the system menu" not in log:
        raise ValueError("no-disc run did not ask to return to the system menu")
    print("nodisc: ok (guest asked to return to the system menu)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner", type=Path)
    parser.add_argument("boot", type=Path)
    parser.add_argument("tracks", type=Path, help="directory containing disc.toc")
    parser.add_argument("--suite", default="all",
                        help="case name, 'nodisc', or 'all' (default)")
    parser.add_argument("--native", action="store_true",
                        help="verify against native-library digests (data/summary-sha256-native-us-v1.006.json)")
    parser.add_argument("--record", action="store_true",
                        help="pin the computed digests instead of verifying")
    args = parser.parse_args()

    digest_path = NATIVE_DIGESTS if args.native else DIGESTS
    pinned = {}
    if digest_path.exists():
        pinned = json.loads(digest_path.read_text()).get("cases", {})
    names = list(CASES) if args.suite == "all" else [args.suite]
    failures = 0
    recorded = {}
    for name in names:
        if name == "nodisc":
            check_nodisc(args.runner, args.boot, args.tracks)
            continue
        target, script = CASES[name]
        code, log = run_runner(args.runner, args.boot, args.tracks, target, script)
        if args.native and "gdrom" in log.lower():
            print(f"{name}: FAIL native build touched GD-ROM drive")
            failures += 1
            continue
        try:
            summary = summarize(name, target, script, code, log)
        except ValueError as err:
            print(f"{name}: FAIL {err}")
            failures += 1
            continue
        print(json.dumps(summary, sort_keys=True))
        got = digest(summary)
        if args.record:
            recorded[name] = {"cycles": target, "script": script, "sha256": got}
        elif name not in pinned:
            print(f"{name}: FAIL no pinned digest (run with --record)")
            failures += 1
        elif pinned[name]["sha256"] != got:
            print(f"{name}: FAIL digest {got} != pinned {pinned[name]['sha256']}")
            failures += 1
        else:
            print(f"{name}: ok")
    if args.record:
        merged = dict(pinned)
        merged.update(recorded)
        digest_path.parent.mkdir(parents=True, exist_ok=True)
        digest_path.write_text(json.dumps(
            {"version": "us-v1.006", "cases": merged}, indent=2, sort_keys=True) + "\n")
        print(f"recorded {len(recorded)} digest(s) in {digest_path.name}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
