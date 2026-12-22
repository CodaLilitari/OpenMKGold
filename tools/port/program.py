"""The game's executable as these tools see it: where its routines begin and lead, and what is known about its registers."""

import functools
import hashlib
import operator
import os
from pathlib import Path
import pickle
import struct
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
BOOT_SHA256 = "0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a"
BASE = 0x8C010000
GAME = (0x8C05D6A0, 0x8C16E76C)             # Eurocom's own code
MASK = 0xFFFFFFFF
FP = 16                                     # float registers follow the sixteen integer ones

# The arcade CPU's registers, kept as words in memory. RAM_WORD(xxx) names the rest of that page by its offset.
FILE_PAGE = 0x8C2F3000
FILE = {FILE_PAGE + offset: f"W{offset:03X}" for offset in range(0, 0x200, 4)}
FILE.update({0x8C2F3104 + 4 * i: f"AR{i}" for i in range(8)})
FILE.update({0x8C2F3130 + 4 * i: f"R{i}" for i in range(8)})
FILE.update({0x8C2F3074: "SW", 0x8C2F30CC: "SP", 0x8C2F30EC: "RC", 0x8C2F30F8: "IE", 0x8C2F3100: "ER",
             0x8C2F3128: "CC", 0x8C2F312C: "COND"})
ADDRESS_OF = {name: address for address, name in FILE.items()}


def cache_folder(chosen=None):
    """where the tools keep what they work out once"""
    return Path(chosen) if chosen else Path(tempfile.gettempdir()) / "openmkgold-port"


def signed(value, bits):
    return value - (1 << bits) if value >> (bits - 1) & 1 else value


def uses_and_sets(word):
    """(registers read, registers written) by one instruction; 16 up are the float registers"""
    op, n, m, d, low = word >> 12, word >> 8 & 15, word >> 4 & 15, word & 15, word & 255
    if op == 0:
        if d in (4, 5, 6):
            return [m, 0, n], []
        if d in (12, 13, 14):
            return [0, m], [n]
        if d == 7:
            return [m, n], []
        if d == 15:
            return [m, n], [m, n]
        if d in (2, 10) or low == 0x29:
            return [], [n]
        if d == 3:
            return ([0, n] if low == 0xC3 else [n]), []
        return [], []
    if op == 1:
        return [m, n], []
    if op == 2:
        return [m, n], ([n] if d in (4, 5, 6, 9, 10, 11, 13) else [])
    if op == 3:
        return [m, n], ([n] if d in (4, 8, 10, 11, 12, 14, 15) else [])
    if op == 4:
        if d in (12, 13):
            return [m, n], [n]
        if d == 15:
            return [m, n], [m, n]
        return [n], ([] if low in (0x11, 0x15, 0x1B, 0x0B, 0x2B) or d in (10, 14) else [n])
    if op == 5:
        return [m], [n]
    if op == 6:
        return [m], ([m, n] if d in (4, 5, 6) else [n])
    if op == 7:
        return [n], [n]
    if op == 8:
        return ([0, m], []) if n < 2 else ([m], [0]) if n in (4, 5) else ([0], []) if n == 8 else ([], [])
    if op in (9, 13, 14):
        return [], [n]
    if op == 12:
        if n in (4, 5, 6, 7):
            return [], [0]
        return ([0], [0]) if n in (9, 10, 11) else ([], []) if n == 3 else ([0], [])
    if op == 15:
        fn, fm = FP + n, FP + m
        if d < 4:
            return [fm, fn], [fn]
        if d in (4, 5):
            return [fm, fn], []
        if d == 6:
            return [0, m], [fn]
        if d == 7:
            return [0, n, fm], []
        if d == 8:
            return [m], [fn]
        if d == 9:
            return [m], [m, fn]
        if d == 10:
            return [n, fm], []
        if d == 11:
            return [n, fm], [n]
        if d == 12:
            return [fm], [fn]
        if d == 14:
            return [FP, fm, fn], [fn]
        if d == 13:
            if low in (0x0D, 0x2D, 0x8D, 0x9D, 0xAD):
                return [], [fn]
            if low in (0x1D, 0x3D, 0xBD):
                return [fn], []
            if low in (0x4D, 0x5D, 0x6D, 0x7D):
                return [fn], [fn]
            if low == 0xED:                                         # dot product of two vectors
                a, b = (n & 3) * 4, (n >> 2) * 4
                return [FP + a + i for i in range(4)] + [FP + b + i for i in range(4)], [FP + b + 3]
            if word in (0xFBFD, 0xF3FD):
                return [], []
            if n & 3 == 1:                                          # vector times matrix
                b = FP + (n >> 2) * 4
                return [b + i for i in range(4)], [b + i for i in range(4)]
            if not n & 1:                                           # sine and cosine
                return [], [fn, fn + 1]
    return [], []


def reads_nothing(word):
    """a register combined with itself to clear it"""
    return word >> 12 in (2, 3) and word & 15 == (10 if word >> 12 == 2 else 8) and word >> 8 & 15 == word >> 4 & 15


class Program:
    """1ST_READ.BIN with the starts of its routines and its jump tables, which katana-recomp finds once and this keeps."""

    def __init__(self, boot, cache=None):
        self.data = Path(boot).read_bytes()
        digest = hashlib.sha256(self.data).hexdigest()
        if digest != BOOT_SHA256:
            raise ValueError(f"{boot} is not the US V1.006 1ST_READ.BIN these tools know (SHA-256 {digest})")
        self.end = BASE + len(self.data)
        self.entries, self.jumps = self._layout(boot, cache_folder(cache))
        self._after = dict(zip(self.entries, self.entries[1:] + [self.end]))
        self.known = set(self.entries)
        self.game = [a for a in self.entries if GAME[0] <= a < GAME[1]]

    @staticmethod
    def _layout(boot, cache):
        """(where every routine begins, {a jump through a table: where it may lead})"""
        kept = cache / f"layout-{BOOT_SHA256[:16]}.pickle"
        if kept.is_file():
            return pickle.loads(kept.read_bytes())
        sys.path.insert(0, str(ROOT / "katana-recomp"))
        from recomp.sh4.analysis import discover
        from recomp.sh4.files import read_image
        routines = discover(read_image(str(boot), BASE), [BASE]).functions
        jumps = {}
        for routine in routines.values():
            jumps.update({a: sorted(set(to)) for a, to in routine.braf_targets.items()})
            jumps.update({a: sorted(set(to)) for a, (_, _, to) in routine.absolute_tables.items()})
        layout = sorted(routines), jumps
        cache.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(dir=cache, delete=False) as f:
            f.write(pickle.dumps(layout))
        os.replace(f.name, kept)
        return layout

    def after(self, routine):
        """where the next routine begins"""
        return self._after[routine]

    def size(self, routine):
        return self._after[routine] - routine

    def u16(self, a):
        return struct.unpack_from("<H", self.data, a - BASE)[0]

    def u32(self, a):
        return struct.unpack_from("<I", self.data, a - BASE)[0] if BASE <= a <= self.end - 4 else None

    @functools.lru_cache(None)
    def text(self, a):
        """the string at an address, if there is one"""
        if not BASE <= a < self.end:
            return ""
        stop = self.data.find(b"\0", a - BASE, a - BASE + 80)
        raw = self.data[a - BASE:stop] if stop > 0 else b""
        return raw.decode("latin1") if len(raw) >= 4 and all(32 <= c < 127 for c in raw) else ""

    # ---- one instruction --------------------------------------------------------------------------

    def step(self, a, word, regs, out):
        """Run one instruction on the constants known in regs. Appends (kind, type, value) for each memory access and
        constant: kind st, ld or k; type M a known address, P an offset from an unknown pointer, I an indexed table,
        X unknown, K or Q a constant, A an amount added to an unknown register."""
        op, n, m, d, low = word >> 12, word >> 8 & 15, word >> 4 & 15, word & 15, word & 255

        def access(kind, base, offset, index=None):
            if base == 15:
                return
            at = regs.get(base)
            if index is not None:
                step = regs.get(index)
                if at is None and step is None:
                    out.append((kind, "X", 0))
                    return
                if at is None or step is None:
                    out.append((kind, "I", step if at is None else at))
                    return
                offset += step
            out.append((kind, "P", offset) if at is None else (kind, "M", (at + offset) & MASK))

        def forget(*which):
            for r in which:
                regs.pop(r, None)

        def combine(r, other, how):
            x, y = regs.get(r), regs.get(other)
            if x is None or y is None:
                forget(r)
            else:
                regs[r] = how(x, y) & MASK

        if op in (0xD, 9):
            value = self.u32(((a + 4) & ~3) + low * 4) if op == 0xD else signed(self.u16(a + 4 + low * 2), 16) & MASK
            regs[n] = value
            if value is None:
                forget(n)
            elif value not in FILE:
                out.append(("k", "Q", value))
        elif op == 0xE:
            regs[n] = signed(low, 8) & MASK
            out.append(("k", "K", regs[n]))
        elif op == 7:
            if regs.get(n) is not None:
                regs[n] = (regs[n] + signed(low, 8)) & MASK
            else:
                forget(n)
                if n != 15:
                    out.append(("k", "A", signed(low, 8)))
        elif op == 1:
            access("st", n, d * 4)
        elif op == 5:
            access("ld", m, d * 4)
            forget(n)
        elif op == 2:
            if d < 3:
                access("st", n, 0)
            elif d in (4, 5, 6):
                if n != 15:
                    access("st", n, -4)
                    forget(n)
            elif d in (9, 10, 11):
                combine(n, m, {9: operator.and_, 10: operator.xor, 11: operator.or_}[d])
        elif op == 3:
            if d in (8, 12):
                combine(n, m, operator.sub if d == 8 else operator.add)
            elif d in (4, 10, 11, 14, 15):
                forget(n)
        elif op == 6:
            if d == 3 and regs.get(m) is not None:
                regs[n] = regs[m]
            elif d in (0, 1, 2, 4, 5, 6):
                access("ld", m, 0)
                forget(n)
            else:
                forget(n)
        elif op == 4:
            left = {0x00: 1, 0x08: 2, 0x18: 8, 0x28: 16, 0x20: 1}.get(low)
            right = {0x01: 1, 0x09: 2, 0x19: 8, 0x29: 16, 0x21: 1}.get(low)
            if left or right:
                if regs.get(n) is not None:
                    regs[n] = regs[n] << left & MASK if left else regs[n] >> right
                else:
                    forget(n)
            elif d == 13:
                combine(n, m, lambda x, by: x >> (-by & 31) if by >> 31 else x << (by & 31))
            elif low == 0x10 or d == 12 or low in (0x04, 0x05, 0x24, 0x25):
                forget(n)
        elif op == 0:
            if d in (12, 13, 14):
                access("ld", m, 0, index=0)
                forget(n)
            elif d in (4, 5, 6):
                access("st", n, 0, index=0)
            elif d in (2, 9, 10):
                forget(n)
        elif op == 8:
            if n in (0, 1):
                access("st", m, d << n)
            elif n in (4, 5):
                access("ld", m, d << (n - 4))
                forget(0)
            elif n == 8:
                out.append(("k", "K", signed(low, 8) & MASK))
        elif op == 0xC:
            if n == 7:
                regs[0] = ((a + 4) & ~3) + low * 4
            elif n in (8, 9, 10, 11):
                out.append(("k", "K", low))
                if n != 8:
                    forget(0)
            elif n in (4, 5, 6):
                forget(0)
        elif op == 0xF:
            if d == 8:
                access("ld", m, 0)
            elif d == 9:
                access("ld", m, 0)
                if m != 15:
                    forget(m)
            elif d == 10:
                access("st", n, 0)
            elif d == 11 and n != 15:
                access("st", n, -4)
                forget(n)
            elif d == 6:
                access("ld", m, 0, index=0)
            elif d == 7:
                access("st", n, 0, index=0)
            elif low == 0x9D:
                out.append(("k", "K", 0x3F800000))

    # ---- one routine ------------------------------------------------------------------------------

    @staticmethod
    def leaves(word):
        """does a word end a stretch of code or call something? (op, is a call)"""
        op, tail = word >> 12, word & 0xF0FF
        call = op == 0xB or tail in (0x400B, 0x0003)
        jump = op == 0xA or tail in (0x402B, 0x0023) or word in (0x000B, 0x002B)
        return jump, call

    def target(self, a, word, regs):
        """where a jump or call goes: an address, a tuple of them if it may be one of several, or None"""
        op, n = word >> 12, word >> 8 & 15
        if op in (0xA, 0xB):
            return a + 4 + signed(word & 0xFFF, 12) * 2
        return regs.get(n, regs.get(~n)) if word & 0xF0FF in (0x400B, 0x402B) else None

    def meet(self, one, other):
        """What is known where two ways come together: constants both agree on. Where a register holds a different
        routine on each way, regs[~register] is the tuple of them."""
        both = {}
        for r in range(16):
            v, w = one.get(r), other.get(r)
            if v is not None and v == w:
                both[r] = v
                continue
            here, there = ((x,) if x in self.known else regs.get(~r, ()) for x, regs in ((v, one), (w, other)))
            if here and there and len({*here, *there}) <= 8:
                both[~r] = tuple(sorted({*here, *there}))
        return both

    def walk(self, routine, visit, starts=()):
        """Explore a routine block by block, carrying the constants known on every way in. visit(address, word, regs)
        is called for each instruction, in the order they run, and visit(None, target, None) for each call. Returns
        {start: (what visit returned, successors)}; a successor outside the routine is ("x", address)."""
        limit = self.after(routine)
        known, blocks, todo = {routine: {}}, {}, [routine]

        def run(a, regs):
            word = self.u16(a)
            items = visit(a, word, regs) or []
            if any(r < 0 for r in regs):
                for r in uses_and_sets(word)[1]:
                    regs.pop(~r, None)
            return items

        while todo:
            start = todo.pop()
            regs, a, items, nexts = dict(known[start]), start, [], []
            while routine <= a < limit or a == routine:
                if a != start and (a in starts or a in known and a in blocks):
                    nexts.append((a, dict(regs)))
                    break
                word = self.u16(a)
                op, n = word >> 12, word >> 8 & 15
                jump, call = self.leaves(word)
                if jump or call:
                    to = self.target(a, word, regs)
                    items += visit(a, word, None) or []
                    if a + 2 < self.end:
                        items += run(a + 2, regs)
                    if call:
                        items += visit(None, to, None) or []
                        for r in range(8):
                            regs.pop(r, None)
                            regs.pop(~r, None)
                        a += 4
                        continue
                    if a in self.jumps:
                        nexts += [(to, dict(regs)) for to in self.jumps[a]]
                    elif op == 0xA and routine <= to < limit:
                        nexts.append((to, dict(regs)))
                    elif to is not None or word & 0xF0FF == 0x402B:
                        items += visit(None, to, None) or []
                    break
                if op == 8 and n in (9, 11, 13, 15):
                    to = a + 4 + signed(word & 255, 8) * 2
                    if n in (13, 15):
                        items += run(a + 2, regs)
                        a += 2
                    a += 2
                    nexts += [(to, dict(regs)), (a, dict(regs))]
                    break
                items += run(a, regs)
                a += 2
            else:                                            # it runs on into the next routine
                items += visit(None, a if a in self.known else None, None) or []
            blocks[start] = (items, [to if routine <= to < limit else ("x", to) for to, _ in nexts])
            for to, there in nexts:
                if not routine <= to < limit:
                    continue
                if to not in known:
                    known[to] = there
                    todo.append(to)
                else:
                    both = self.meet(known[to], there)
                    if both != known[to]:
                        known[to] = both
                        todo.append(to)
        return blocks, known

    def explore(self, routine, visit):
        """walk, again until no block runs into the start of another"""
        starts = set()
        while True:
            blocks, known = self.walk(routine, visit, starts)
            if set(blocks) <= starts:
                return blocks, known
            starts |= set(blocks)

    @functools.lru_cache(None)
    def events(self, routine):
        """What a routine does, in terms another compiler's version shares: W and L a register of the file written and
        read, V and U another known address written and read, F and D a field at an offset written and read, F2 an
        offset added to a pointer, K a constant, A an address, S a string, C a call."""
        def visit(a, word, regs):
            if a is None:
                return [("c", "C", to) for to in (word if isinstance(word, tuple) else (word,))]
            found = []
            if regs is not None:
                self.step(a, word, regs, found)
            return found

        blocks, _ = self.explore(routine, visit)
        out = []
        for start in sorted(blocks):
            for kind, form, value in blocks[start][0]:
                wrote = kind == "st"
                if form == "M":
                    out.append((("W" if wrote else "L"), FILE[value]) if value in FILE and FILE[value][0] != "W"
                               else (("V" if wrote else "U"), value))
                elif form in "PIX":
                    out.append(("F" if wrote else "D", value if form == "P" else "x"))
                elif form == "C":
                    out.append(("C", value))
                elif form in "KQ":
                    out.append(self._constant(value))
                elif form == "A":
                    out.append(("F2", value))
        return out

    def _constant(self, value):
        if value in self.known:
            return "A", value
        for address in (value, value * 4 & MASK if value > 0x20000000 else 0):
            if 0x8C000000 <= address < 0x8D000000:
                return ("S", self.text(address)) if address == value and self.text(address) else ("A", address)
        return "K", value
