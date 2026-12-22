"""Show routines of the game as short pseudo-code, to understand them before writing them in C.

What this prints is made from the game's code: read it, never commit it. AR0 to AR7, R0 to R7, SP (the software stack) and
CC (its flags: 1 carry, 4 zero) are the arcade's registers. AR0->1C is the word 0x1C bytes into what AR0 points to,
word(x) turns an address into such a pointer and at(x) turns it back. (+8) after a jump back is what the jump costs
in cycles."""

import argparse
import collections
import csv
import functools
import re
import struct

from program import FILE, FP, GAME, MASK, ROOT, Program, reads_nothing, signed, uses_and_sets
from registers import BIT, Registers, bit_of, names
import table

T, MACL, MACH, FPUL, PR, COUNT = 32, 33, 34, 35, 36, 37
REGISTER = [f"r{i}" for i in range(16)] + [f"f{i}" for i in range(16)] + ["T", "macl", "mach", "fpul", "pr"]
RAM = 0x8C000000
WIDTH = {4: "", 2: ".h", 1: ".b"}


def const(value):
    return "c", value & MASK


def as_float(value):
    return struct.unpack("<f", struct.pack("<I", value & MASK))[0]


def looks_float(value):
    size = abs(as_float(value))
    return value not in (0, 0x80000000) and (1e-6 < size < 1e9 and not value & 0xFF or
                                             1e-5 < size < 1e6 and value > 0x30000000 and not RAM <= value < 0x8D000000)


def join(op, a, b):
    """an expression, folded where that makes the game's pointer arithmetic readable"""
    def is_op(e, *ops):
        return e[0] == "b" and e[1] in ops

    if a[0] == b[0] == "c":
        x, y = a[1], b[1]
        folded = {"+": x + y, "-": x - y, "&": x & y, "|": x | y, "^": x ^ y, "*": x * y,
                  "<<": x << (y & 31), ">>u": x >> (y & 31)}.get(op)
        if folded is not None:
            return const(folded)
    if op == "-" and a == const(0):
        return "u", "-", b
    if b[0] == "c":
        if op == "-":
            return join("+", a, const(-b[1]))
        if op in ("<<>>u", "<<>>"):                                # shift by a register: left, or right if negative
            return join("<<", a, b) if not b[1] >> 31 else join(">>u" if op[-1] == "u" else ">>", a, const(-b[1] & 31))
        if op == ">>u":
            if is_op(a, ">>u") and a[3][0] == "c" and a[3][1] + b[1] < 32:
                a, b = a[2], const(a[3][1] + b[1])
            if b[1] == 10 and is_op(a, "<<") and a[3] == const(8):
                return a[2][2] if a[2][0] == "f" and a[2][1] == "at" else ("f", "word", a[2])
        if op in "|+" and b[1] == RAM and a[0] == "b":
            by_shift = a[1] == ">>u" and a[3] == const(6) and is_op(a[2], "<<") and a[2][3] == const(8)
            by_mask = a[1] == "<<" and a[3] == const(2) and is_op(a[2], "&") and a[2][3] == const(0xFFFFFF)
            if by_shift or by_mask:
                x, more = a[2][2], 0
                if is_op(x, "+") and x[3][0] == "c" and x[2][0] == "f" and x[2][1] == "word":
                    x, more = x[2], x[3][1]
                return join("+", x[2], const(more * 4)) if x[0] == "f" and x[1] == "word" else ("f", "at", x)
    if op == "+" and a[0] == "c" or op in "&|^" and a[0] == "c":
        a, b = b, a
    if op == "+" and b == const(0):
        return a
    if a == b and op in "^-":
        return const(0)
    if a == b and op in "&|":
        return a
    if b[0] == "c" and op in ("+", "<<") and is_op(a, op) and a[3][0] == "c":
        return join(op, a[2], const(a[3][1] + b[1]))
    if op == "+" and b == const(RAM) and is_op(a, "+") and a[3][0] == "c":
        return "b", "+", join("+", a[2], b), a[3]
    if op == "+" and is_op(b, "+") and b[3][0] == "c":
        return join("+", join("+", a, b[2]), b[3])
    if op == "+" and is_op(a, "+") and a[3][0] == "c" and b[0] != "c":
        return join("+", join("+", a[2], b), a[3])
    if op == "<<" and is_op(a, "+") and a[3][0] == "c" and b == const(2):
        return join("+", join("<<", a[2], b), const(a[3][1] * 4))
    return "b", op, a, b


def mentions_memory(e):
    return e[0] == "m" or any(isinstance(x, tuple) and mentions_memory(x) for x in e[1:])


class Reader:
    def __init__(self, program, registers=None):
        self.program, self.registers = program, registers
        self.name = {}
        for path in (ROOT / "symbols" / "mkg_us_v1.006.csv", table.MAP):
            if path.is_file():
                with path.open(encoding="utf-8") as f:
                    for row in csv.DictReader(line for line in f if not line.startswith("#")):
                        if row["name"]:
                            self.name[int(row["address"], 16)] = row["name"]

    # ---- expressions as text ----------------------------------------------------------------------

    def constant(self, value, is_float=False):
        value &= MASK
        if value in FILE and FILE[value][0] != "W":
            return "&" + FILE[value]
        if value in self.name:
            return self.name[value] if value in self.program.known else "&" + self.name[value]
        if value in self.program.known:
            return f"f_{value:08X}"
        if RAM <= value < 0x8D000000:
            text = self.program.text(value)
            return repr(text) if text else "RAM" if value == RAM else f"@{value & 0xFFFFFF:06X}"
        if is_float:
            return f"{as_float(value):.7g}f" if value else "0.0f"
        if abs(signed(value, 32)) < 4096:
            return str(signed(value, 32))
        if looks_float(value):
            return f"{as_float(value):.7g}f"
        return "w" + self.constant(value * 4) if 0x23000000 <= value < 0x23400000 else hex(value)

    def show(self, e, is_float=False, outer=True):
        kind = e[0]
        if kind == "c":
            return self.constant(e[1], is_float)
        if kind == "v":
            return e[1]
        if kind == "m":
            return self.memory(e[1], e[2])
        if kind == "u":
            return f"{e[1]}{self.show(e[2], is_float, False)}"
        if kind == "f":
            whole = e[1] in ("float", "s8", "s16", "u8", "u16", "word", "at", "int")
            return f"{e[1]}({', '.join(self.show(x, is_float and not whole) for x in e[2:])})"
        op = e[1]
        is_float = op[-1] == "."
        a, b = self.show(e[2], is_float, False), self.show(e[3], is_float, False)
        if op == "+" and e[3][0] == "c" and e[3][1] >> 31:
            op, b = "-", str((1 << 32) - e[3][1])
        return f"{a} {op} {b}" if outer else f"({a} {op} {b})"

    def memory(self, size, at):
        width = WIDTH[size]
        if at[0] == "c":
            address = at[1]
            return (FILE.get(address) or self.name.get(address) or f"g_{address & 0xFFFFFF:06X}") + width
        base, offset = at, 0
        if at[0] == "b" and at[1] == "+" and at[3][0] == "c" and at[3][1] != RAM:
            base, offset = at[2], at[3][1]
        near = signed(offset, 32)
        away = f"{near:X}" if near >= 0 else f"-{-near:X}"
        if base[0] == "f" and base[1] == "at":
            return f"{self.show(base[2], False, False)}->{away}{width}"
        if RAM < offset < 0x8D000000:
            return f"{self.constant(offset)}[{self.show(base)}]{width}"
        return f"{self.show(base, False, False)}[{away}]{width}"

    # ---- one instruction ----------------------------------------------------------------------------

    def run(self, a, regs, load, store, emit):
        """one instruction on the expressions the registers hold"""
        word, p = self.program.u16(a), self.program
        op, n, m, d, low = word >> 12, word >> 8 & 15, word >> 4 & 15, word & 15, word & 255
        r = regs

        def extended(size, value):
            return value if size == 4 else ("f", f"s{8 * size}", value)

        if op == 0xE:
            r[n] = const(signed(low, 8))
        elif op == 0xD:
            r[n] = const(p.u32(((a + 4) & ~3) + low * 4))
        elif op == 9:
            r[n] = const(signed(p.u16(a + 4 + low * 2), 16))
        elif op == 7:
            r[n] = join("+", r[n], const(signed(low, 8)))
        elif op == 1:
            store(4, join("+", r[n], const(d * 4)), r[m])
        elif op == 5:
            r[n] = load(4, join("+", r[m], const(d * 4)))
        elif op == 2:
            if d < 3:
                store(1 << d, r[n], r[m])
            elif d in (4, 5, 6):
                size = 1 << (d - 4)
                r_n = join("+", r[n], const(-size))
                if n != 15:
                    store(size, r_n, r[m])
                r[n] = r_n
            elif d == 8:
                r[T] = join("==", r[n] if n == m else join("&", r[n], r[m]), const(0))
            elif d in (9, 10, 11):
                r[n] = join({9: "&", 10: "^", 11: "|"}[d], r[n], r[m])
            elif d in (14, 15):
                part = "u16" if d == 14 else "s16"
                r[MACL] = join("*", ("f", part, r[n]), ("f", part, r[m]))
            elif d in (7, 12):
                r[T] = ("f", "div0s" if d == 7 else "cmpstr", r[n], r[m])
            else:
                r[n] = ("f", "xtrct", r[m], r[n])
        elif op == 3:
            if d in (0, 2, 3, 6, 7):
                r[T] = ("b", {0: "==", 2: ">=u", 3: ">=", 6: ">u", 7: ">"}[d], r[n], r[m])
            elif d in (8, 12):
                r[n] = join("-" if d == 8 else "+", r[n], r[m])
            elif d in (5, 13):
                r[MACH] = ("f", "high64u" if d == 5 else "high64", r[n], r[m])
                r[MACL] = join("*", r[n], r[m])
            elif d == 10:
                r[n], r[T] = ("u", "-", r[T]) if n == m else ("b", "-", ("b", "-", r[n], r[m]), r[T]), ("f", "borrow")
            elif d == 14:
                r[n], r[T] = ("b", "+", ("b", "+", r[n], r[m]), r[T]), ("f", "carry")
            elif d == 4:
                r[n], r[T] = ("f", "div1", r[n], r[m], r[T]), ("f", "divT")
        elif op == 6:
            size = {0: 1, 1: 2, 2: 4, 4: 1, 5: 2, 6: 4}.get(d)
            if d < 3:
                r[n] = extended(size, load(size, r[m]))
            elif d == 3:
                r[n] = r[m]
            elif size and m == 15:
                r[n], r[15] = ("v", REGISTER[n]), join("+", r[15], const(4))
            elif size:
                value, r[m] = extended(size, load(size, r[m])), join("+", r[m], const(size))
                r[n] = value
            elif d in (7, 11):
                r[n] = ("u", "~" if d == 7 else "-", r[m])
            elif d == 10:
                r[n] = ("f", "negc", r[m], r[T])
            else:
                r[n] = ("f", {8: "swapb", 9: "swapw", 12: "u8", 13: "u16", 14: "s8", 15: "s16"}[d], r[m])
        elif op == 4:
            left = {0x00: 1, 0x08: 2, 0x18: 8, 0x28: 16, 0x20: 1}.get(low)
            right = {0x01: 1, 0x09: 2, 0x19: 8, 0x29: 16, 0x21: 1}.get(low)
            if left:
                if low in (0, 0x20):
                    r[T] = ("b", "<", r[n], const(0))
                r[n] = join("<<", r[n], const(left))
            elif right:
                if low in (1, 0x21):
                    r[T] = join("&", r[n], const(1))
                r[n] = join(">>" if low == 0x21 else ">>u", r[n], const(right))
            elif low == 0x10:
                r[n] = join("-", r[n], const(1))
                r[T] = ("b", "==", r[n], const(0))
            elif low in (0x11, 0x15):
                r[T] = ("b", ">=" if low == 0x11 else ">", r[n], const(0))
            elif low in (4, 5):
                r[n] = ("f", "rotl" if low == 4 else "rotr", r[n])
            elif low in (0x24, 0x25):
                r[n], r[T] = ("f", "rotcl" if low == 0x24 else "rotcr", r[n], r[T]), ("f", "bitout", r[n])
            elif d in (12, 13):
                r[n] = join("<<>>" if d == 12 else "<<>>u", r[n], r[m])
            elif low in (0x5A, 0x0A, 0x1A, 0x2A):
                r[{0x5A: FPUL, 0x0A: MACH, 0x1A: MACL, 0x2A: PR}[low]] = r[n]
            elif low in (0x22, 0x12, 0x02, 0x52, 0x26, 0x16, 0x06, 0x56):
                r[n] = join("+", r[n], const(-4 if low & 15 == 2 else 4))
            elif low == 0x6A:
                emit(f"fpscr = {self.show(r[n])}")
            else:
                emit(f"?? {word:04x} at {a:08X}")
        elif op == 0:
            if d in (4, 5, 6):
                store(1 << (d - 4), join("+", r[n], r[0]), r[m])
            elif d in (12, 13, 14):
                size = 1 << (d - 12)
                r[n] = extended(size, load(size, join("+", r[m], r[0])))
            elif d == 7:
                r[MACL] = join("*", r[n], r[m])
            elif low == 0x29:
                r[n] = ("f", "int", r[T])
            elif low in (0x1A, 0x0A, 0x5A, 0x2A):
                r[n] = r[{0x1A: MACL, 0x0A: MACH, 0x5A: FPUL, 0x2A: PR}[low]]
            elif low == 0x6A:
                r[n] = ("v", "fpscr")
            elif word == 0x18:
                r[T] = const(1)
            elif word in (8, 0x19):
                r[T] = const(0)
            elif low in (0x83, 0x93, 0xA3, 0xB3):
                emit(f"{'pref' if low == 0x83 else 'cache'}({self.show(r[n])})")
            elif low == 0xC3:
                store(4, r[n], r[0])
            elif word != 9:
                emit(f"?? {word:04x} at {a:08X}")
        elif op == 8:
            if n in (0, 1):
                store(1 << n, join("+", r[m], const(d << n)), r[0])
            elif n in (4, 5):
                r[0] = extended(1 << (n - 4), load(1 << (n - 4), join("+", r[m], const(d << (n - 4)))))
            elif n == 8:
                r[T] = ("b", "==", r[0], const(signed(low, 8)))
        elif op == 0xC:
            if n == 7:
                r[0] = const(((a + 4) & ~3) + low * 4)
            elif n == 8:
                r[T] = ("b", "==", join("&", r[0], const(low)), const(0))
            elif n in (9, 10, 11):
                r[0] = join({9: "&", 10: "^", 11: "|"}[n], r[0], const(low))
            else:
                emit(f"?? {word:04x} at {a:08X}")
        elif op == 0xF:
            self.run_float(a, word, regs, load, store, emit)

    def run_float(self, a, word, r, load, store, emit):
        n, m, d, low = word >> 8 & 15, word >> 4 & 15, word & 15, word & 255
        fn, fm = FP + n, FP + m
        if d < 4:
            r[fn] = ("b", "+-*/"[d] + ".", r[fn], r[fm])
        elif d in (4, 5):
            r[T] = ("b", "==." if d == 4 else ">.", r[fn], r[fm])
        elif d == 6:
            r[fn] = load(4, join("+", r[m], r[0]))
        elif d == 7:
            store(4, join("+", r[n], r[0]), r[fm], True)
        elif d == 8:
            r[fn] = load(4, r[m])
        elif d == 9:
            r[fn] = ("v", REGISTER[fn]) if m == 15 else load(4, r[m])
            r[m] = join("+", r[m], const(4))
        elif d == 10:
            store(4, r[n], r[fm], True)
        elif d == 11:
            at = join("+", r[n], const(-4))
            if n != 15:
                store(4, at, r[fm], True)
            r[n] = at
        elif d == 12:
            r[fn] = r[fm]
        elif d == 14:
            r[fn] = ("b", "+.", ("b", "*.", r[FP], r[fm]), r[fn])
        elif low == 0x0D:
            r[fn] = r[FPUL] if r[FPUL][0] == "c" else ("f", "bits", r[FPUL])
        elif low in (0x1D, 0x3D):
            r[FPUL] = ("f", "raw" if low == 0x1D else "trunc", r[fn])
        elif low == 0x2D:
            r[fn] = ("f", "float", r[FPUL])
        elif low == 0x4D:
            r[fn] = ("u", "-", r[fn])
        elif low in (0x5D, 0x6D, 0x7D):
            r[fn] = ("f", {0x5D: "fabs", 0x6D: "sqrtf", 0x7D: "rsqrt"}[low], r[fn])
        elif low in (0x8D, 0x9D):
            r[fn] = const(0 if low == 0x8D else 0x3F800000)
        elif low == 0xED:
            x, y = FP + (n & 3) * 4, FP + (n >> 2) * 4
            r[y + 3] = ("f", "dot4", *r_slice(r, y), *r_slice(r, x))
        elif word in (0xFBFD, 0xF3FD):
            emit("frchg" if word == 0xFBFD else "fschg")
        elif low == 0xFD and n & 3 == 1:
            y = FP + (n >> 2) * 4
            emit(f"fv{y - FP} = XMTRX * ({', '.join(self.show(q, True) for q in r_slice(r, y))})")
            for i in range(4):
                r[y + i] = ("v", f"fv{y - FP}.{i}")
        elif low == 0xFD and not n & 1:
            r[fn], r[fn + 1] = ("f", "sin65536", r[FPUL]), ("f", "cos65536", r[FPUL])
        else:
            emit(f"?? {word:04x} at {a:08X}")

    # ---- one routine --------------------------------------------------------------------------------

    @functools.lru_cache(None)
    def shape(self, routine):
        """(blocks, constants at each start, registers wanted at each start)"""
        p = self.program
        blocks, known = p.explore(routine, lambda a, word, regs: p.step(a, word, regs, []) if regs is not None else None)
        nexts = {b: Registers._inside(s) for b, (_, s) in blocks.items()}
        reads, sets = {}, {}
        for b in blocks:
            use, made, a = set(), set(), b

            def one(at):
                word = p.u16(at)
                uses, defs = uses_and_sets(word)
                use.update(q for q in ([] if reads_nothing(word) else uses) if q not in made)
                made.update(defs)

            while a < p.after(routine) and (a == b or a not in blocks):
                word = p.u16(a)
                jump, call = p.leaves(word)
                branch = word >> 12 == 8 and word >> 8 & 15 in (9, 11, 13, 15)
                one(a)
                if jump or call or branch and word >> 8 & 15 in (13, 15):
                    one(a + 2)
                if call:
                    made |= set(range(8)) | set(range(FP, FP + 12))
                    a += 4
                    continue
                if jump or branch:
                    break
                a += 2
            reads[b], sets[b] = use, made
        wanted, again = {b: set() for b in blocks}, True
        while again:
            again = False
            for b in sorted(blocks, reverse=True):
                now = reads[b] | set().union(*(wanted[s] for s in nexts[b])) - sets[b]
                if now != wanted[b]:
                    wanted[b], again = now, True
        constants = {b: {r: v for r, v in regs.items() if v is not None and r != 15 and ~r != 15}
                     for b, regs in known.items()}
        return nexts, constants, wanted

    def lift(self, routine):
        p, limit = self.program, self.program.after(routine)
        nexts, constants, wanted = self.shape(routine)
        order = sorted(nexts)
        arguments = [REGISTER[q] for q in sorted(wanted[routine]) if 4 <= q < 8 or FP + 4 <= q < FP + 12]
        out = [f"{self.constant(routine)}({', '.join(arguments)})  // {routine:08X}, {limit - routine} bytes"]
        targets = {s for b in order for s in nexts[b]}
        for index, start in enumerate(order):
            following = order[index + 1] if index + 1 < len(order) else None
            if start in targets:
                out.append(f" L{start & 0xFFFF:04X}:")
            out += ["   " + line for line in self.block(routine, start, index, len(order) > 1, following)]
        return tidy(out)

    def block(self, routine, start, index, many, following):
        p, limit = self.program, self.program.after(routine)
        nexts, constants, wanted = self.shape(routine)
        regs = {i: ("v", REGISTER[i]) for i in range(COUNT)}
        for q, v in constants[start].items():
            regs[q if q >= 0 else ~q] = const(v) if q >= 0 else ("f", "one of", *map(const, v))
        lines, made = [], [0]
        emit = lines.append

        def steady(e, at):
            """does a value read from memory survive a store to `at` (None: a call)?"""
            if at is None:
                return False
            if e[0] == "m":
                if e[2][0] == at[0] == "c":
                    return e[2] != at
                fixed = e[2] if e[2][0] == "c" else at if at[0] == "c" else None
                if fixed and fixed[1] in FILE:                      # nothing points into the register page
                    return all(steady(x, at) for x in e[2][1:] if isinstance(x, tuple) and mentions_memory(x))
                return False
            return all(steady(x, at) for x in e[1:] if isinstance(x, tuple))

        def settle(at):
            """values held in registers that a store or call would change get a name first"""
            for q in range(COUNT):
                e = regs[q]
                if mentions_memory(e) and not steady(e, at):
                    made[0] += 1
                    name = f"t{index}_{made[0]}" if many else f"t{made[0]}"
                    for z in range(COUNT):
                        if regs[z] == e:
                            regs[z] = ("v", name)
                    emit(f"{name} = {self.show(e, FP <= q < T)}")

        def store(size, at, value, is_float=False):
            same = [z for z in range(COUNT) if size == 4 and value[0] not in "cv" and regs[z] == value]
            for z in same:
                regs[z] = ("v", "?")
            settle(at)
            emit(f"{self.memory(size, at)} = {self.show(value, is_float)}")
            for z in same:
                regs[z] = ("m", 4, at)

        def run(a):
            self.run(a, regs, lambda size, at: ("m", size, at), store, emit)

        def call(where):
            target = where[1] if where[0] == "c" else None
            if target is None or self.registers is None:
                given = [self.show(regs[4])] if regs[4] != ("v", "r4") else []
            else:
                given = [self.show(regs[q], q >= FP) for q in self.registers.arguments(target)]
            settle(None)
            result = f"c{index}_{made[0]}"
            made[0] += 1
            name = f"(*{self.show(where)})" if target is None else self.constant(target)
            gives = self.registers is None or target is None or self.registers.returns(target)
            emit((f"{result} = " if gives else "") + f"{name}({', '.join(given)})")
            for q in range(8):
                regs[q] = ("v", "?" + REGISTER[q] if q else result)
            for q in range(FP, FP + 12):
                regs[q] = ("v", "?" + REGISTER[q] if q > FP else result + "f")
            regs[T] = ("v", "?T")

        a, last, tail = start, start, None
        while tail is None:
            if a != start and a in nexts:
                tail = ("next", a)
            elif a >= limit:                                         # it runs on into the next routine
                tail = ("go on in", const(a))
            else:
                word = p.u16(a)
                op, n = word >> 12, word >> 8 & 15
                jump, is_call = p.leaves(word)
                if jump or is_call:
                    to = const(a + 4 + signed(word & 0xFFF, 12) * 2) if op in (0xA, 0xB) else regs[n]
                    run(a + 2)
                    last = a + 2
                    if is_call:
                        call(to)
                        a += 4
                    elif op == 0xA:
                        tail = ("goto", to[1]) if routine <= to[1] < limit else ("go on in", to)
                    elif a in p.jumps or word & 0xF0FF == 0x0023:
                        tail = ("table", to, a)
                    else:
                        tail = ("go on in", to) if word & 0xF0FF == 0x402B else ("return",)
                elif op == 8 and n in (9, 11, 13, 15):
                    to, condition = a + 4 + signed(word & 255, 8) * 2, regs[T]
                    if n in (13, 15):
                        run(a + 2)
                        a += 2
                    last = a
                    tail = ("if", condition, n in (11, 15), to, a + 2)
                else:
                    run(a)
                    a += 2

        def cost(to):
            return f"   (+{(last - to) // 2 + 1})" if to <= last else ""

        if tail[0] in ("next", "goto", "if", "table"):
            leaving = set().union(*(wanted[s] for s in nexts[start]))
            changed = [(q, regs[q]) for q in sorted(leaving) if regs[q] != ("v", REGISTER[q]) and
                       not all(constants[s].get(q) is not None for s in nexts[start])]
            texts = {q: self.show(e, FP <= q < T) for q, e in changed}
            clash = any(re.search(rf"\b{REGISTER[q]}\b", text) for q in texts for other, text in texts.items() if other != q)
            condition = self.show(tail[1]) if tail[0] == "if" else ""
            if any(re.search(rf"\b{REGISTER[q]}\b", condition) for q in texts):
                emit(f"cond = {condition}")
                condition = "cond"
            if texts:
                together = "; ".join(f"{REGISTER[q]} = {text}" for q, text in texts.items())
                emit("{ " + together + " } // together" if clash else together)
            if tail[0] == "if":
                other = "" if tail[4] == following else f" else goto L{tail[4] & 0xFFFF:04X}"
                emit(f"{'unless' if tail[2] else 'if'} {condition} goto L{tail[3] & 0xFFFF:04X}{other}{cost(tail[3])}")
            elif tail[0] == "goto" and tail[1] != following:
                emit(f"goto L{tail[1] & 0xFFFF:04X}{cost(tail[1])}")
            elif tail[0] == "table":
                there = " ".join(f"L{to & 0xFFFF:04X}" for to in p.jumps.get(tail[2], ())) or "?"
                emit(f"goto one of {there}, by {self.show(tail[1])}")
        else:
            if tail[0] == "go on in":
                call(tail[1])
                emit("return")
            elif (self.registers is None or self.registers.returns(routine)) and \
                    (regs[0][0] != "v" or regs[0][1][0] in "ct"):
                emit(f"return {self.show(regs[0])}")
            elif self.registers and self.registers.returns(routine, "fr0"):
                emit(f"return {self.show(regs[FP], True)}")
            else:
                emit("return")
        return lines

    def about(self, routine):
        """what goes in and out by the arcade's registers"""
        if self.registers is None or routine not in self.registers.solved[0]:
            return ""
        takes, _, changes, after = self.registers.solved

        def words(mask):
            found = [n for n in names(mask) if n[0] not in "rf"]
            return " ".join(found) if len(found) < 26 else f"({len(found)} words)"

        return f"     // takes {words(takes[routine])}; may be read afterwards: {words(changes[routine] & after[routine])}"


def r_slice(regs, first):
    return [regs[first + i] for i in range(4)]


KNOWN_VALUES = re.compile(r"^r\d+ = (&\w+|RAM|0xffffff|-6|508|528|532)$")


def tidy(lines):
    """drop what only the compiler needed: masks, stack slots, saved registers, temporaries nobody reads"""
    out = []
    for line in lines:
        if "r14[" not in line and "r15[" not in line:
            line = re.sub(r"(?:; )?r14 = r15 - \d+", "", line)
        body = line.strip().removeprefix("; ")
        if not body:
            continue
        line = line[:len(line) - len(line.lstrip())] + body
        together = re.match(r"^\{ (.*) \} // together$", body)
        inner = together.group(1) if together else body
        if re.match(r"^(r\d+|f\d+) = ", inner):
            parts = [q for q in inner.split("; ") if q and not KNOWN_VALUES.match(q)]
            if not parts:
                continue
            text = "; ".join(parts)
            line = "   " + ("{ " + text + " } // together" if together and len(parts) > 1 else text)
        out.append(line.rstrip())

    lines, out, i = out, [], 0
    while i < len(lines):                                            # pushes and pops on the software stack
        here = lines[i].strip()
        after = lines[i + 1].strip() if i + 1 < len(lines) else ""
        pushed = re.match(r"\(SP << 2\)\[0\] = (.*)$", after)
        popped = re.match(r"(\S+) = \(SP << 2\)\[0\]$", here)
        if here == "SP = SP + 1" and pushed:
            out.append(f"   push {pushed.group(1)}")
            i += 2
        elif popped and after == "SP = SP - 1":
            out.append(f"   {popped.group(1)} = pop")
            i += 2
        else:
            out.append(lines[i])
            i += 1

    lines, out, last = out, [], None
    for line in lines:                                               # runs of pushes, pops and equal stores
        if out and line.startswith("   push ") and out[-1].startswith("   push "):
            out[-1] += ", " + line[8:]
            continue
        if out and line.endswith(" = pop") and out[-1].endswith(" = pop"):
            out[-1] = f"{out[-1][:-6]}, {line.strip()}"
            continue
        m = re.match(r"   (.*?)(\[|->)([0-9A-F]+)(\]?)(\.\w)? = (0|0\.0f|-1|\w+)$", line)
        same = m and (m.group(1), m.group(2), m.group(5), m.group(6))
        if m and last and last[0] == same and int(m.group(3), 16) == last[2] + 4:
            last[2] += 4
            out[-1] = (f"   {m.group(1)}{m.group(2)}{last[1]:X}..{last[2]:X}{m.group(4)}{m.group(5) or ''}"
                       f" = {m.group(6)}")
            continue
        out.append(line)
        last = [same, int(m.group(3), 16), int(m.group(3), 16)] if m else None

    while True:                                                      # temporaries nothing reads
        uses = collections.Counter(re.findall(r"\bt\d+(?:_\d+)?\b", "\n".join(out)))
        keep = [line for line in out if not ((m := re.match(r"^   (t\d+(?:_\d+)?) = ", line)) and uses[m.group(1)] == 1)]
        if len(keep) == len(out):
            break
        out = keep

    text = "\n".join(out)
    end = re.search(r"\n (L[0-9A-F]+):\n   return[^\n]*$", text)
    if end:                                                          # every call may ask the caller to leave
        text = re.sub(rf"\n   unless SW == 0 goto {end.group(1)}(?=\n)", "   (or leave)", text)
    results = set(re.findall(r"\bc\d+_\d+f?\b(?! = )", text))
    text = re.sub(r"\b(c\d+_\d+) = ", lambda m: m.group(0) if {m.group(1), m.group(1) + "f"} & results else "", text)
    used = {label for line in text.split("\n") if "goto" in line for label in re.findall(r"\bL[0-9A-F]{4}\b", line)}
    return "\n".join(line for line in text.split("\n")
                     if not (re.match(r"^ L[0-9A-F]+:$", line) and line.strip()[:-1] not in used))


def main(command, argv):
    parser = argparse.ArgumentParser(prog=f"tools/port {command}", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("boot", help="1ST_READ.BIN of the US V1.006 disc")
    parser.add_argument("addresses", nargs="+", help="routines, or LOW-HIGH for all in a stretch" if command == "read"
                        else "LOW HIGH: the stretch to list")
    parser.add_argument("--cache", help="folder for what is worked out once (default: the system's temporary folder)")
    args = parser.parse_args(argv)
    program = Program(args.boot, args.cache)
    if command == "list":
        return listing(program, *(int(a, 16) for a in args.addresses))
    reader = Reader(program, Registers(program, args.cache))
    for given in args.addresses:
        low, _, high = given.partition("-")
        chosen = [r for r in program.entries if int(low, 16) <= r < int(high, 16)] if high else [int(low, 16)]
        for routine in chosen:
            if routine not in program.known:
                raise SystemExit(f"{routine:08X} is not the start of a routine")
            print(reader.lift(routine))
            print(reader.about(routine))
    return 0


def listing(program, low, high):
    known, done = table.routines(), {address: name for address, _, name in table.ported()}
    callers = collections.Counter()
    for routine in program.game:
        callers.update({v for k, v in program.events(routine) if k == "C"})
    game = set(program.game)
    for routine in program.game:
        if not low <= routine < high:
            continue
        calls = {v for k, v in program.events(routine) if k == "C"}
        kind = "leaf" if not calls else "by pointer" if None in calls else \
            "library" if calls - game else "ready" if calls <= set(done) else f"calls {len(calls)}"
        row = known[routine]
        print(f"{routine:08X} {program.size(routine):6} bytes  callers {callers[routine]:4}  {kind:10} "
              f"{'port/' + done[routine] if routine in done else '':18} "
              f"{('PC ' + row['pc']) if row['pc'] else '':11} {('arcade ' + row['arcade']) if row['arcade'] else '':14} "
              f"{row['name'] or row['mk4decomp']}")
    return 0
