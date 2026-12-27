"""Tests for the port's tables, its map of the game's routines and the tools in tools/port, on made-up SH-4 code."""

import csv
import json
from pathlib import Path
import re
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "port"))

import check  # noqa: E402
import finish  # noqa: E402
import program  # noqa: E402
import read  # noqa: E402
import registers  # noqa: E402
import table  # noqa: E402

FIRST = program.GAME[0]
AR0, R0, R1, R2 = 0x8C2F3104, 0x8C2F3130, 0x8C2F3134, 0x8C2F3138


class TestTables(unittest.TestCase):
    def test_table_and_revision_are_up_to_date(self):
        hint = "run python3 -B tools/port table"
        self.assertEqual(table.TABLE.read_text(encoding="utf-8"), table.table_text(), hint)
        self.assertEqual(table.REVISION.read_text(encoding="utf-8"), table.revision_text(), hint)

    def test_no_address_is_replaced_twice(self):
        seen = {}
        for path in sorted((ROOT / "native").glob("*-us-v1.006.csv")):
            if "check" in path.name:                    # used in place of the files table, not beside it
                continue
            with path.open(encoding="utf-8") as f:
                for row in csv.DictReader(f):
                    address = int(row["address"], 16)
                    self.assertNotIn(address, seen, f"{address:08x} is in {path.name} and {seen.get(address)}")
                    seen[address] = path.name
        self.assertGreater(len(seen), 200)

    def test_every_port_line_names_a_routine_of_the_map(self):
        c = table.coverage()                            # raises for an address that is not one
        self.assertEqual(c["done"], len(table.ported()))
        self.assertGreater(c["done"], 100)
        self.assertLess(c["done_bytes"], c["bytes"])


class TestMap(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rows = list(table.routines().values())

    def test_routines_follow_one_another_without_gaps(self):
        at = program.GAME[0]
        for row in self.rows:
            self.assertEqual(int(row["address"], 16), at)
            at += int(row["size"])
        self.assertEqual(at, program.GAME[1])

    def test_names_and_twins(self):
        names = [row["name"] for row in self.rows if row["name"]]
        self.assertEqual(len(names), len(set(names)), "two routines have the same name")
        for name in names:
            self.assertRegex(name, r"^[A-Za-z_][A-Za-z0-9_]*$")
        for column, confidence in (("pc", "confidence"), ("arcade", "arcade_confidence")):
            twins = [row[column] for row in self.rows if row[column]]
            self.assertEqual(len(twins), len(set(twins)), f"two routines have the same {column} twin")
            for row in self.rows:
                known = row[confidence] in ("confirmed", "likely", "guess")
                self.assertEqual(bool(row[column]), known, row["address"])
        for row in self.rows:
            if row["mk4decomp"]:
                self.assertTrue(row["pc"], f"{row['address']}: a name from mk4decomp comes by way of the PC twin")

    def test_names_agree_with_the_symbol_list(self):
        with (ROOT / "symbols" / "mkg_us_v1.006.csv").open(encoding="utf-8") as f:
            ours = {int(r["address"], 16): r["name"] for r in csv.DictReader(l for l in f if not l.startswith("#"))}
        for row in self.rows:
            name = ours.get(int(row["address"], 16))
            if name and row["name"]:
                self.assertEqual(row["name"], name)


# ---- SH-4 instructions, as many as the made-up routines need ------------------------------------------

def load(n, address): return "literal", n, address                      # mov.l @(disp,PC),Rn
def fetch(n, m): return 0x6002 | n << 8 | m << 4                         # mov.l @Rm,Rn
def store(n, m): return 0x2002 | n << 8 | m << 4                         # mov.l Rm,@Rn
def add(n, value): return 0x7000 | n << 8 | value & 0xFF                 # add #imm,Rn
def call(n): return 0x400B | n << 8                                      # jsr @Rn
def dt(n): return 0x4010 | n << 8
def test(n): return 0x2008 | n << 8 | n << 4                             # tst Rn,Rn
def both(n, m): return 0x2009 | n << 8 | m << 4                          # and Rm,Rn
def either(n, m): return 0x200B | n << 8 | m << 4                        # or Rm,Rn
def braf(n): return 0x0023 | n << 8
def bf(words): return 0x8B00 | words & 0xFF                              # from the instruction after next
def bra(words): return 0xA000 | words & 0xFFF
RTS, NOP, PUSH_PR, POP_PR = 0x000B, 0x0009, 0x4F22, 0x4F26


def assemble(at, code):
    """the bytes of one routine, its literals behind it"""
    words, literals = [], []
    behind = (at + 2 * len(code) + 3) & ~3
    for i, item in enumerate(code):
        if isinstance(item, tuple):
            _, n, value = item
            if value not in literals:
                literals.append(value)
            here = (at + 2 * i + 4) & ~3
            item = 0xD000 | n << 8 | (behind + 4 * literals.index(value) - here) // 4
        words.append(item)
    if (at + 2 * len(code)) & 3:
        words.append(NOP)
    return struct.pack(f"<{len(words)}H", *words) + struct.pack(f"<{len(literals)}I", *literals)


def made_up(*routines):
    """a Program of routines that stand one after the other, and their addresses"""
    body, starts = b"", []
    for code in routines:
        starts.append(FIRST + len(body))
        body += assemble(starts[-1], code(starts) if callable(code) else code)
    p = object.__new__(program.Program)
    p.data = bytes(FIRST - program.BASE) + body
    p.end = program.BASE + len(p.data)
    p.entries = p.game = starts
    p.jumps = {}
    p._after = dict(zip(starts, starts[1:] + [p.end]))
    p.known = set(starts)
    return p, starts


COUNT_UP = [load(1, R0), fetch(2, 1), add(2, 1), store(1, 2), load(3, R1), store(3, 2), RTS, NOP]


COUNT_R1 = [load(1, R1), fetch(2, 1), add(2, 1), store(1, 2), RTS, NOP]
READ_R1 = [load(1, R1), fetch(0, 1), POP_PR, RTS, NOP]


def uses_first(starts):
    return [PUSH_PR, load(3, starts[0]), call(3), NOP, load(1, R0), fetch(0, 1), POP_PR, RTS, NOP]


class TestFinish(unittest.TestCase):
    def test_tick_compare_keeps_gameplay_and_adjacent_words(self):
        live = [finish.HEALTH_2 & 0xFFFFFF, 0x04671C, 0x046724, 0x5995DC, 0x599708, 0x5F2330, 0x5F2344]
        stack = [0x046720, 0x5995E0, 0x599704]
        probes = [0x5F2334, 0x5F2338, 0x5F233C, 0x5F2340]
        words = live + stack + probes
        self.assertEqual(finish.at_tick(words, False), (live + probes, 3, 0))
        self.assertEqual(finish.at_tick(words, True), (live, 3, 4))

    def test_state_blocks_include_refresh_clock_and_reject_truncation(self):
        def block(name, data):
            return struct.pack("<B", len(name)) + name + struct.pack("<BQ", 1, len(data)) + data

        start = bytes(16) + block(b"ram", bytes(12))
        state = start + block(b"vblank-in", struct.pack("<Q", 29026377951))
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "test.state"
            path.write_bytes(state)
            self.assertEqual(finish.Memory(path).next_vblank(), 29026377951)
            for bad in (start, state[:-1], start + block(b"vblank-in", bytes(4))):
                path.write_bytes(bad)
                with self.assertRaises(ValueError):
                    finish.Memory(path).next_vblank()

    def test_compare_ends_uses_same_refresh_and_limits_catch_up(self):
        # Same save index, but the earlier snapshot precedes a game tick.
        # Exact mode must also preserve the initial tick and the aligned cycle.
        saves = dict(original=(120, 52), port=(120, 52), check=(120, 52),
                     play=(119, 50), **{"play.next": (120, 52)})
        advances = []
        skew = {}

        class Fixture:
            def __init__(self, path, *, tick=None):
                self.name = path.stem

            def next_vblank(self):
                return saves[self.name][0] * finish.FRAME_CYCLES

            def counter(self, block):
                assert block == b"clock"
                return self.next_vblank() - 100 + skew.get(self.name, 0)

            def word(self, address):
                return saves[self.name][1]

            def differs(self, other):
                return []

        class Player:
            def run(self, source, sink, stop, *, tick=None, **kwargs):
                if tick is None:
                    advances.append((source.stem, stop, kwargs))

        with tempfile.TemporaryDirectory() as root, patch.object(finish, "Memory", Fixture):
            paths = {name: Path(root) / (name + ".state") for name in finish.WAYS}

            def run():
                return finish.compare_ends(Player(), paths, 500, "case")

            errors, shifted, report = run()
            self.assertEqual(errors, [])
            self.assertFalse(shifted)
            self.assertIn("initial tick offset -2", report)
            self.assertEqual(advances, [("play", 501, finish.WAYS["play"])])
            saves["play.next"] = (120, 50)
            self.assertIn("case: play tick offset -2", run()[0])
            saves["play.next"] = (121, 52)
            self.assertIn("vblank deadlines differ", run()[0][0])
            saves.update(play=(121, 54), **{"original.next": (121, 54)})
            errors, _, report = run()
            self.assertFalse(errors)
            self.assertIn("tick 55", report)
            self.assertEqual(advances[-1], ("original", 501, finish.WAYS["original"]))
            saves.update(play=(120, 52), port=(121, 52), **{"original.next": (121, 52)})
            self.assertFalse(run()[0])
            self.assertEqual(advances[-1], ("original", 501, finish.WAYS["original"]))
            skew["port"] = 1
            self.assertIn("cycle count differs", run()[0][0])
            skew.clear()
            saves.update(port=(119, 51), **{"port.next": (120, 52)})
            self.assertIn("initial tick offset -1", run()[0][0])
            saves["port.next"] = (120, 53)
            saves["port"] = (119, 52)
            self.assertIn("case: port tick offset +1", run()[0])
            advances.clear()
            saves.update(play=(118, 52), port=(118, 52), check=(119, 52))
            self.assertEqual(sum("vblank deadlines differ" in e for e in run()[0]), 3)
            self.assertFalse(advances)

    def test_compare_ends_samples_after_latest_tick_and_rejects_live_drift(self):
        calls = []
        ticks = dict(original=52, port=52, play=53, check=52)

        class Fixture:
            def __init__(self, path, *, tick=None):
                self.name = path.stem
                self.tick = tick

            def next_vblank(self):
                return 100 * finish.FRAME_CYCLES

            def word(self, address):
                return ticks[self.name]

            def differs(self, other):
                if self.tick is None:
                    return [] if other.name == "check" else [0x5995E0]
                if other.name == "play":
                    return [0x5F233C, finish.HEALTH_2 & 0xFFFFFF]
                return [0x5995E0]

        class Player:
            def run(self, source, sink, stop, *, tick, **kwargs):
                calls.append((source.stem, tick))

        with tempfile.TemporaryDirectory() as root, patch.object(finish, "Memory", Fixture):
            paths = {name: Path(root) / (name + ".state") for name in ticks}
            errors, shifted, report = finish.compare_ends(Player(), paths, 500, "case")
            self.assertEqual(calls, [("original", 54), ("port", 54), ("play", 54)])
            self.assertTrue(shifted)
            self.assertEqual(errors, ["case: play at tick 54, 1 words differ, first 0x8C31624C"])
            self.assertIn("port 1 at vblank (+0), 0 live, 1 stack", report)
            ticks.update(port=53, play=50)
            errors = finish.compare_ends(Player(), paths, 500, "case")[0]
            self.assertIn("case: port tick offset +1", errors)
            self.assertIn("case: play tick offset -2", errors)


class TestTools(unittest.TestCase):
    def test_events(self):
        p, (first, second) = made_up(COUNT_UP, uses_first)
        self.assertEqual(p.events(first), [("L", "R0"), ("F2", 1), ("W", "R0"), ("W", "R1")])
        self.assertIn(("C", first), p.events(second))

    def test_pseudo_code(self):
        p, (first, _) = made_up(COUNT_UP, uses_first)
        lines = [line.strip() for line in read.Reader(p).lift(first).split("\n")]
        self.assertIn("R0 = R0 + 1", lines)
        self.assertTrue(any(re.match(r"R1 = (R0|t\d* \+ 1)$", line) for line in lines), lines)

    def test_a_loop_shows_what_its_jump_costs(self):
        #        r2 = 5;  do { *r1 = r2; r1 += 4 } while (--r2)
        loop = [0xE205, load(1, AR0), fetch(1, 1), store(1, 2), add(1, 4), dt(2), 0x8B00 | (-5 & 0xFF), RTS, NOP]
        p, (start,) = made_up(loop)
        text = read.Reader(p).lift(start)
        self.assertRegex(text, r"goto L[0-9A-F]{4}   \(\+4\)")          # from the jump back to the store: 4 instructions

    def test_only_what_is_read_afterwards_must_be_kept(self):
        p, (first, second) = made_up(COUNT_UP, uses_first)
        with tempfile.TemporaryDirectory() as folder:
            r = registers.Registers(p, folder)
            self.assertEqual(r.must_keep(first), ("R0",))                # R1 changes too, and nobody looks at it
            self.assertEqual(r.must_keep(second), ())
            takes = registers.names(r.solved[0][first])
            self.assertIn("R0", takes)
            self.assertNotIn("R1", takes)

    def test_a_call_to_one_of_two_routines_counts_for_both(self):
        def one_of_two(starts):
            return [PUSH_PR, load(1, R0), fetch(2, 1), test(2), bf(2), load(3, starts[0]), bra(1), NOP,
                    load(3, starts[1]), call(3), NOP] + READ_R1

        p, (first, second, third) = made_up(COUNT_UP, COUNT_R1, one_of_two)
        self.assertEqual({v for k, v in p.events(third) if k == "C"}, {first, second})
        with tempfile.TemporaryDirectory() as folder:
            r = registers.Registers(p, folder)
            self.assertEqual((r.must_keep(first), r.must_keep(second)), (("R1",), ("R1",)))

    def test_the_game_s_pointer_arithmetic_is_worked_out(self):
        def masked(starts):
            return [PUSH_PR, load(1, starts[0]), load(0, 0xFFFFFF), load(4, 0x8C000000), both(1, 0), either(1, 4),
                    call(1), NOP] + READ_R1

        p, (first, second) = made_up(COUNT_UP, masked)
        self.assertIn(("C", first), p.events(second))

    def test_jump_tables_are_followed(self):
        def by_table(starts):
            return [PUSH_PR, load(3, starts[0]), call(3), NOP, load(1, R2), fetch(2, 1), braf(2), NOP] + READ_R1

        p, (first, second) = made_up(COUNT_UP, by_table)
        jump = second + 2 * 6
        with tempfile.TemporaryDirectory() as folder:
            self.assertEqual(registers.Registers(p, folder).must_keep(first), ())
        p, (first, second) = made_up(COUNT_UP, by_table)
        p.jumps = {jump: [jump + 4]}
        with tempfile.TemporaryDirectory() as folder:
            self.assertEqual(registers.Registers(p, folder).must_keep(first), ("R1",))
        self.assertRegex(read.Reader(p).lift(second), r"goto one of L[0-9A-F]{4}, by R2")

    def test_check_adds_up_its_reports(self):
        log = ("port check total: 8c06b300 lists.c 10 8 1 0 0 24\n"
               "port check: 8c06b4e0 lists.c, call 3: word 8c001000 is 00000001, ours 00000002\n"
               "port check total: 8c06b4e0 lists.c 5 5 0 1 0 24\nport check unmarked: 0\n")
        totals, notes, unmarked = check.add_up({"a": log, "b": log})
        self.assertEqual(totals[0x8C06B300], check.Total("lists.c", 20, 16, 2, 0, 0, 24))
        self.assertEqual((totals[0x8C06B4E0].wrong, len(notes), unmarked), (2, 2, 0))
        self.assertEqual(notes, [f"{log.splitlines()[1]} [{case}]" for case in ("a", "b")])
        random = "port check: 8c06b4e0 lists.c: 100 calls with random input, 0 differences"
        self.assertEqual(check.add_up({"title": random})[1], [random])

    def test_comparison_rejects_a_shortened_control_script(self):
        # The same virtual cycle limit can be reached by waiting in a
        # device loop instead of running the remaining game steps.
        log = ("katana-recomp: cycle target at virtual cycle 24000004020 (frame 7200)\n"
               "katana-recomp: yuv_textures=710 ta_blocks=500 render_requests=6325\n"
               "katana-recomp: ta polygons=32 sprites=0 modifiers=0 textured=10 vertices=24 strips=8\n"
               "katana-recomp: watch 8c060a60 hits=433\n"
               "Maple frame 100 sampled script entry 1 (0x0008)\n"
               "port check game: 5600 1234567890abcdef\n")
        with patch.dict(check.check_startup.CASES, {"combat": (24000000000, "100:0008")}):
            check.verify_game("combat", log, log)
            for old, new, reason in (("5600", "3300", "steps"), ("1234567890", "2234567890", "state"),
                                     ("6325", "3200", "render_requests"), ("0x0008", "0x0000", "controller"),
                                     ("port check game:", "ignored:", "missing")):
                with self.subTest(reason=reason), self.assertRaisesRegex(RuntimeError, reason):
                    check.verify_game("combat", log, log.replace(old, new))

    def test_object_and_move_trials_are_measured_from_actual_runs(self):
        # The first move index can be nonzero before any move starts.
        cases = dict.fromkeys(check.FIRST_MOVES, "port check moves: up to 280 of 0, 0 left\n")
        with self.assertRaisesRegex(RuntimeError, "object"):
            check.trial_counts(cases, 100, 90)
        cases["versus"] = "port check trials: 20 19 2 0\n"
        with self.assertRaisesRegex(RuntimeError, "move"):
            check.trial_counts(cases, 100, 90)
        cases["arcade"] = "port check trials: 80 60 5 4\n"
        self.assertEqual(check.trial_counts(cases, 100, 90), (100, 79, 7, 4))
        # Deliberately narrow runs can stop before a fight or select no objects.
        for reports, interval, length, only in (({"title": ""}, 100, 90, ""),
                                               (dict.fromkeys(cases, ""), 0, 0, ""),
                                               (dict.fromkeys(cases, ""), 100, 90, "8c070000")):
            self.assertEqual(check.trial_counts(reports, interval, length, only), (0, 0, 0, 0))

    def test_check_knows_which_code_it_has_compared(self):
        code = """#include "funcs.h"
void f_8c070000(kr_ctx *c) {
L_8c070000:;
    /* 8c070000: add #-5,r1 */
    c->r[1] += 0xfffffffbu;
    /* 8c070002: bt/s 0x8c070008 */
    {
        /* slot 8c070004: nop */ ;
        if (cond) { goto L_8c070008; }
    }
    /* 8c070006: mov #7,r2 */
    c->r[2] = 0x00000007u;
    c->r[3] = 0x8c300000u;
    kr_write32(c, c->r[3] + 4u, c->r[2]);
    c->r[3] += 0x00000010u;
    kr_write32(c, c->r[3], c->r[2]);
L_8c070008:;
    /* 8c070008: fcmp/gt fr1,fr2 */
    c->t = (kr_f(c, 2) > kr_f(c, 1));
}
"""
        with tempfile.TemporaryDirectory() as folder:
            work = Path(folder)
            (work / "func_000.c").write_text(code, encoding="utf-8")
            check.mark_blocks(work, work)
            marked = (work / "func_000.c").read_text(encoding="utf-8")
            blocks = json.loads((work / "blocks.json").read_text())
        self.assertEqual(blocks, {str(0x8C070000): [[[0x8C070000, 3], [0x8C070006, 1], [0x8C070008, 1], [0x8C070003, 0]],
                                                    [5, 7]], "written": [0x8C300004]})
        self.assertEqual(re.findall(r"BLOCK\((0x8c\w+)u\);", marked),
                         ["0x8c070000", "0x8c070003", "0x8c070006", "0x8c070008"])
        self.assertIn("if (cond) { BLOCK(0x8c070003u); goto L_8c070008; }", marked)
        self.assertIn("check_floats(kr_f(c, 1), kr_f(c, 2));", marked)
        log = "port check seen: 8c070000 8c070008\nport check unmarked: 0\n"
        self.assertEqual(check.what_ran(blocks, [log], [0x8C070000]),
                         ((5, 4), (1, 0), {0x8C070000: [(0x8C070006, 1), (0x8C070003, 0)]}))


if __name__ == "__main__":
    unittest.main()
