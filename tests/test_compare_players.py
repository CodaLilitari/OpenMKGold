"""Controller scripts and fingerprint comparisons without a game image.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""

import argparse
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from tools import check_native_play, compare_players as cp


class NativeComparisons(unittest.TestCase):
    def test_controller_coverage(self):
        self.assertEqual(set(range(1, 26)), {cell for m in cp.MATCHES for cell in (m.one, m.two)})
        self.assertEqual(set(range(-3, 16)), {m.zone for m in cp.MATCHES})
        self.assertEqual(len(cp.MATCHES), len({m.name for m in cp.MATCHES}))
        for match in cp.MATCHES:
            for side in (0, 1):
                with self.subTest(case=match.name, side=side):
                    events = cp.pad(match, side, 16800).split(",")
                    prefix = [e for e in events if int(e.split(":")[0]) < 9000]
                    self.assertEqual(cp.pad(match, side, 9000).split(","), prefix)
                    ticks = [int(e.split(":")[0]) for e in events]
                    self.assertEqual(ticks, sorted(set(ticks)))
                    self.assertLess(ticks[-1], 16800)
                    self.assertGreater(ticks[-1], 16400)
                    self.assertTrue(all(0 <= int(e.split(":")[1], 16) <= 0x3ffff for e in events))

    def test_trigger_masks_match_gold(self):
        self.assertEqual(cp.BLOCK, 0x20000)  # Left trigger. Right would take the hit.
        self.assertEqual(cp.RUN, 0x10000)
        match = next(m for m in cp.MATCHES if m.name == "crossing")
        # Preserve both analog inputs in the reference fight.
        buttons = cp.pad(match, 0, 8150).split(",")
        self.assertIn("7804:20080", buttons)
        self.assertIn("8118:10000", buttons)

    def test_roof_checks_the_route_and_owner(self):
        station = "music 6801 track 32 loop 1\n"
        roof = "music 7278 track 31 loop 1\n"
        mark = "[cyber] blood spawn pr=8c093ff2 list=31b538 victim=001acc p1=001acc p2=001d85 slot=14 oil=1\n"
        impact = "sfx 7278 bank 0 sample 73 voice 6\n"
        crack = "sfx 7279 bank 0 sample 110 voice 7\n"
        tumble = "sfx 7283 bank 0 sample 113 voice 8\n"
        debris = "sfx 7308 bank 0 sample 111 voice 10\n"
        jump = "sfx 7349 bank 0 sample 70 voice 14\n"
        metal = "sfx 7357 bank 0 sample 52 voice 15\n"
        climb = station + roof + impact + crack + tumble + debris + mark + jump + metal
        cp.check_roof(climb, from_station=True, name="uppercut")
        cp.check_roof(climb.replace(roof, roof * 2), from_station=True, name="rollback")
        cp.check_roof(roof + mark, from_station=False, name="direct")
        for wrong in (climb.replace(station, ""), mark + climb.replace(mark, ""),
                      climb.replace(roof, "").replace(station, roof + station),
                      climb.replace("p1=001acc", "p1=001d85"),
                      climb.replace("oil=1", "oil=0"), climb.replace("31b538", "31b4d8"),
                      climb.replace(impact, ""), climb.replace(crack, ""),
                      climb.replace(tumble, ""), climb.replace(debris, ""),
                      climb.replace("7308", "7307"), climb.replace("7283", "7284"),
                      climb.replace(jump, ""), climb.replace(metal, ""),
                      climb.replace("7357", "7358")):
            with self.assertRaises(ValueError):
                cp.check_roof(wrong, from_station=True, name="uppercut")
        with self.assertRaises(ValueError):
            cp.check_roof(station + roof + mark, from_station=False, name="direct")

    def test_online_red_rain_only_shifts_the_input_clock(self):
        match = next(m for m in cp.MATCHES if m.name == "red-rain")
        frames, pads = check_native_play.red_rain_inputs()
        self.assertEqual(frames, 15277)

        def parse(text):
            return [(int(t), int(b, 16)) for t, b in (item.split(":") for item in text.strip(",").split(","))]

        for side, intro in enumerate((check_native_play.MENU, check_native_play.JOIN)):
            online = parse(pads[side])
            self.assertEqual(online[:len(parse(intro))], parse(intro))
            self.assertEqual([(t + 1523, b) for t, b in online], parse(cp.pad(match, side, 16800)))

    def test_clock_gaps_and_every_frame_matter(self):
        # A movie changed the clock. A window of disagreement can also open
        # and close between two of the online checks.
        a = cp.parse_trace(b"1 0000000000000000\r\n29 0000000000000001\r\n30 ffffffffffffffff\r\n", 30)
        b = cp.parse_trace(b"1 0000000000000000\n29 0000000000000002\n30 ffffffffffffffff\n", 30)
        result = cp.compare(a, b)
        self.assertEqual(result["different"], 1)
        self.assertEqual(result["first"][0], 29)
        self.assertIsNone(result["first_multiple"])
        self.assertEqual(cp.compare(a, a)["different"], 0)
        self.assertEqual(cp.compare(a, b[:-1] + [(30, "0" * 16)])["first_multiple"], 30)
        for bad in (b[:-1], [b[0], (28, b[1][1]), b[2]]):
            with self.assertRaises(ValueError):
                cp.compare(a, bad)

    def test_no_empty_truncated_or_duplicate_frames(self):
        one = b"1 0000000000000000\n"
        two = b"2 0000000000000001\n"
        for bad in (b"", one, two, one + one + two, one + b"2 1234\n", one + b"2 000000000000000g\n"):
            with self.assertRaises(ValueError):
                cp.parse_trace(bad, 2)

    def test_shared_fighter_and_stage_ids_are_not_enough(self):
        match = next(m for m in cp.MATCHES if m.name == "red-rain")
        a = {"fighter_id": 0, "robot": "smoke_purple"}
        b = {"fighter_id": 4, "robot": "cyber_sub_zero"}
        state = dict(p1=a, p2=b, arena=dict(stage_id=4, weather="red"), select_visible=False)
        cp.selection(match, state)
        for wrong in (dict(select_visible=True), dict(p1=dict(a, robot=None)),
                      dict(p2=dict(b, robot=None)), dict(arena=dict(stage_id=4, weather="rain"))):
            with self.assertRaises(ValueError):
                cp.selection(match, state | wrong)

    def test_headless_trace_is_isolated_and_counted(self):
        def player(command, **options):
            self.assertNotIn("MKG_HOST", options["env"])
            self.assertNotIn("KR_MAPLE_MEMORY", options["env"])
            self.assertEqual(options["env"]["KR_LIBFLAC"], "local")
            self.assertEqual("1", options["env"]["KR_CLASSIC_MODE"])
            self.assertEqual(45, options["timeout"])
            path = options["cwd"] / options["env"]["MKG_HASHES"]
            path.write_bytes(b"1 0000000000000000\n9000 1234567890abcdef\n")
            options["stderr"].write(b"Frames submitted: 7580\n")
            return subprocess.CompletedProcess(command, 0, stdout=b"{}")
        classic = next(m for m in cp.MATCHES if not m.zone)
        with tempfile.TemporaryDirectory() as work, patch.dict(
                "os.environ", MKG_HOST="0", KR_MAPLE_MEMORY="vmu", KR_LIBFLAC="local"):
            with patch.object(cp.subprocess, "run", player), self.assertRaisesRegex(ValueError, "frame count"):
                cp.run(["test"], classic, Path("disc"), Path(work) / "solo", 9000, 45)

    def test_new_opponent_after_the_verified_fight_is_ok(self):
        match = next(m for m in cp.MATCHES if m.name == "red-rain")
        stage = dict(stage_id=4, weather="red")
        early = cp.Replay([(1, "a"), (9000, "b")], dict(
            p1=dict(fighter_id=0, robot="smoke_purple"), p2=dict(fighter_id=4, robot="cyber_sub_zero"),
            arena=stage, select_visible=False), "early")
        later = cp.Replay(early.trace + [(16800, "c")], {"select_visible": True}, "later")
        args = (["one", "two"], match, Path("disc"), Path("work"), 16800, 90)
        with patch.object(cp, "run", side_effect=[early, later, later]):
            self.assertEqual(cp.fight(*args), (later, later, stage))
        wrong = cp.Replay([(1, "x"), *later.trace[1:]], later.state, "wrong")
        with patch.object(cp, "run", side_effect=[early, wrong]), self.assertRaisesRegex(ValueError, "repeat"):
            cp.fight(*args)

    def test_finisher_requires_a_real_dispatch_and_checks_every_tick(self):
        from tools import check_native_fighters as driver

        def player(command, **options):
            self.assertEqual(command[:4], ["qemu", "-L", "root", "player"])
            self.assertEqual(530, options["timeout"])
            env = options["env"]
            self.assertEqual(env["KR_CLASSIC_MODE"], "1")
            self.assertEqual(env["MKG_TEST_FINISH"].split()[-1], "1")
            end = int(command[-1])
            Path(env["MKG_HASHES"]).write_text(f"1 0123456789abcdef\n{end} 0000000000000000\n", encoding="ascii")
            log = f"used {target} 1\nFrames submitted: 2\nEnd at {end}, mode 7\n"
            options["stdout"].write(log.encode())
            return subprocess.CompletedProcess(command, 0)

        with tempfile.TemporaryDirectory() as work, patch.object(cp.subprocess, "run", player):
            args = (driver, ["qemu", "-L", "root", "player"], Path("disc"))
            target = "8c0f7720"
            with patch("builtins.print"):
                result = cp.finisher(*args, Path(work) / "good", "cyrax", 1, 530)
            self.assertEqual(result.state, {int(target, 16)})
            self.assertEqual(len(result.trace), 2)
            target = "8c0f7740"
            with self.assertRaisesRegex(RuntimeError, "finisher 1 failed"):
                cp.finisher(*args, Path(work) / "bad", "cyrax", 1, 530)

    def test_confirmed_frames_use_the_negotiated_settings_and_allow_no_gaps(self):
        good = ("OpenMKGold online: 2 players, 1 frames of delay, delay 1 rollback 8, features local=02 shared=02\n"
                "OpenMKGold online: 2 confirmed, 1 rollbacks, 5 replayed, 0 unmarked\n")
        trace = b"1 0123456789abcdef\r\n2 0123456789abcdef\r\n"
        check = check_native_play.confirmed_trace
        self.assertEqual(check("guest", good, trace, 2), trace.splitlines())
        for old, new in (("0 unmarked", "10 unmarked"), ("2 confirmed", "12 confirmed"), ("rollback 8", "rollback 6")):
            with self.assertRaises(ValueError):
                check("host", good.replace(old, new), trace, 2)
        for bad in (b"", trace.replace(b"\n2 ", b"\n1 "), trace.replace(b"f\r", b"g\r")):
            with self.assertRaises(ValueError):
                check("host", good, bad, 2)

    def test_lag_matches_runtime(self):
        for valid in ("0", "40:10", "2000:2000"):
            self.assertEqual(check_native_play.net_lag(valid), valid)
        for bad in ("", "-1", "2001", ":10", "1:2001", "40:10:1"):
            with self.assertRaises(argparse.ArgumentTypeError):
                check_native_play.net_lag(bad)


if __name__ == "__main__":
    unittest.main()
