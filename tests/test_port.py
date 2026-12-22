"""Tests for the port's tables, its map of the game's routines and the tools in tools/port, on made-up SH-4 code."""

import csv
import json
from pathlib import Path
import re
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "port"))

import check  # noqa: E402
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
