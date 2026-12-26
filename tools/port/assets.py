"""Verify that Gold US V1.006 includes its completed script tables.

The executable is also a resource file. Check the static initializers against the
linked-in data, using the port reader's constant expressions. No code or game data
is written. The native player needs only the verified data, never this tool.
"""

from __future__ import annotations

import argparse
import hashlib
from pathlib import Path
import struct

from program import BASE, BOOT_SHA256, Program, signed
from read import Reader, COUNT, const
import table


FIRST_DATA = 0x8C17A02C
INITIALIZERS = 0x8C58F44C
ZERO_FILL = 0x8C175670
TEMP_TOP = 0x10000                     # symbolic addresses, disjoint from the image
TEMP_BASE = TEMP_TOP - 4096


class Resources:
    """Read-only literals. Unlike Program, this needs neither Katana nor its code discovery."""

    u16 = Program.u16
    u32 = Program.u32

    def __init__(self, boot):
        self.data = Path(boot).read_bytes()
        if hashlib.sha256(self.data).hexdigest() != BOOT_SHA256:
            raise ValueError("expected the US V1.006 1ST_READ.BIN")
        self.end = BASE + len(self.data)
        self.known = frozenset(table.routines())

    def constructors(self):
        addresses = struct.unpack_from("<41I", self.data, INITIALIZERS - BASE)
        if addresses[-1] or not set(addresses[:-1]) <= self.known or len(set(addresses[:-1])) != 40:
            raise ValueError("unexpected table directory")
        return addresses[:-1]


def literal(expr):
    if expr[0] == "c":
        return expr[1]
    if expr[0:2] == ("b", ">>"):       # signed right shift of a packed word address
        return signed(literal(expr[2]), 32) >> literal(expr[3]) & 0xFFFFFFFF
    if expr[0:2] == ("b", "+"):
        return (literal(expr[2]) + literal(expr[3])) & 0xFFFFFFFF
    raise ValueError(f"table depends on a non-constant value: {expr}")


def collect(reader, start, limit):
    """Find the final contents of one table. Accept only unconditional constant stores.

    The compiler spills intermediates to short-lived slots. A symbolic address
    identifies each slot. Inputs are otherwise unknown, including across calls.
    A read that influences the result must be from a literal or a known slot.
    """
    image = reader.program
    words = {}
    slots = {}
    constants = [("v", "unknown")] * COUNT
    constants[15] = const(TEMP_TOP)

    def load(size, address):
        a = literal(address)
        if size == 4 and TEMP_BASE <= a < TEMP_TOP:
            return slots[a]
        if size == 4 and BASE <= a <= image.end - 4 and not a % 4:
            return const(words.get(a, image.u32(a)))
        raise ValueError(f"invalid literal {a:08x}")

    def store(size, address, value, floating=False):
        a = literal(address)
        if size != 4 or a % 4:
            raise ValueError(f"unaligned table word {a:08x}")
        if TEMP_BASE <= a < TEMP_TOP:
            slots[a] = value
        elif FIRST_DATA <= a <= image.end - 4:
            words[a] = literal(value)
        else:
            raise ValueError(f"table outside data {a:08x}")

    def unsupported(text):
        raise ValueError(f"unrecognised table expression at {pos:08x}: {text}")

    pos = start
    while pos + 2 <= limit:
        word = image.u16(pos)
        if word == 0x000B or word >> 12 == 10 or word & 0xF0FF == 0x400B:
            if pos + 4 > limit:
                raise ValueError("truncated table record")
            call = word & 0xF0FF == 0x400B
            if call and literal(constants[(word >> 8) & 15]) != ZERO_FILL:
                raise ValueError("unexpected table helper")
            reader.run(pos + 2, constants, load, store, unsupported)
            pos += 4
            if word == 0x000B:
                return words
            if call:
                a, value, size = map(literal, constants[4:7])
                if value or (size | a) & 3 or not (FIRST_DATA <= a < a + size <= image.end):
                    raise ValueError("unexpected table padding")
                words.update(dict.fromkeys(range(a, a + size, 4), 0))
                constants[:8] = [("v", "unknown")] * 8
                constants[16:28] = [("v", "unknown")] * 12
            else:                      # skip an inline pool of literals, never follow a loop
                skip = signed(word & 4095, 12) * 2
                if skip < 0:
                    raise ValueError("loop in a constant table")
                pos += skip
        else:
            if word >> 12 in (8, 11):
                raise ValueError("conditional table")
            reader.run(pos, constants, load, store, unsupported)
            pos += 2
    raise ValueError(f"table at {start:08x} has no end")


def tables(image):
    reader = Reader(image)
    sizes = table.routines()
    for address in image.constructors():
        yield address, collect(reader, address, address + int(sizes[address]["size"]))


def verify(image):
    seen = set()
    count = 0
    for start, entries in tables(image):
        if not entries or not seen.isdisjoint(entries):
            raise ValueError(f"empty or overlapping table at {start:08x}")
        for at, word in entries.items():
            if word != image.u32(at):
                raise ValueError(f"initializer {start:08x} would change the data at {at:08x}")
        count += 1
        seen.update(entries)
    return count, len(seen)


def main(command, argv):
    parser = argparse.ArgumentParser(prog=f"tools/port {command}", description=__doc__)
    parser.add_argument("boot", type=Path, help="1ST_READ.BIN from the US V1.006 disc")
    args = parser.parse_args(argv)
    image = Resources(args.boot)
    count, words = verify(image)
    digest = hashlib.sha256(image.data[FIRST_DATA - BASE:]).hexdigest()
    print(f"{count} initializers, {words:,} words, all already present. Data SHA-256 {digest}")
    return 0
