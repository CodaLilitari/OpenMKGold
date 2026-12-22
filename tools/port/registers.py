"""What each routine takes, what it changes and what is read after it.

The game passes values in the arcade's registers, which are words in memory. This works out which of them matter around
each routine: liveness over the whole program, with the SH-4's own argument and result registers alongside. Calls through
pointers may lead to any routine whose address is taken, so what it says is an upper bound."""

import collections
import functools
import hashlib
from pathlib import Path
import pickle
import re

from program import BASE, BOOT_SHA256, FILE, FP, GAME, cache_folder, reads_nothing, uses_and_sets

SH4 = [f"r{i}" for i in range(8)] + [f"fr{i}" for i in range(12)]
WORDS = sorted(set(FILE.values()), key=lambda name: (name[0] == "W", name))
ORDER = SH4 + WORDS
BIT = {name: 1 << i for i, name in enumerate(ORDER)}
ALL_WORDS = sum(BIT[n] for n in WORDS)
LOST_IN_CALL = sum(BIT[n] for n in SH4)
MAYBE_READ_BY_ANY = BIT["r4"]


def names(mask):
    return [n for n in ORDER if mask & BIT[n]]


def bit_of(register):
    if register < 8:
        return BIT[f"r{register}"]
    return BIT[f"fr{register - FP}"] if FP <= register < FP + 12 else 0


class Registers:
    def __init__(self, program, cache=None):
        self.program = program
        here = Path(__file__).resolve().parent
        tools = hashlib.sha256(b"".join((here / n).read_bytes() for n in ("program.py", "registers.py", "read.py")))
        kept = cache_folder(cache) / f"registers-{BOOT_SHA256[:16]}-{tools.hexdigest()[:16]}.pickle"
        if kept.is_file():
            self.kept, self.solved = pickle.loads(kept.read_bytes())       # in place of the properties below
        else:
            data = pickle.dumps((self.kept, self.solved))
            kept.parent.mkdir(parents=True, exist_ok=True)
            kept.write_bytes(data)

    @functools.lru_cache(None)
    def blocks(self, routine):
        """{start: ([("u" read, "d" written or "c" called, mask or targets)], successors)}

        The targets of a call are a tuple, or None for a call through a pointer that may lead anywhere."""
        def visit(a, word, regs):
            if a is None:
                return [("c", word if word is None or isinstance(word, tuple) else (word,))]
            if regs is None:                                         # the jump itself, before its delay slot
                through = word & 0xF0FF in (0x400B, 0x402B, 0x0003, 0x0023)
                mask = bit_of(word >> 8 & 15) if through else 0
                return [("u", mask)] if mask else []
            uses, sets = uses_and_sets(word)
            items, found = [], []
            mask = 0 if reads_nothing(word) else functools.reduce(lambda x, r: x | bit_of(r), uses, 0)
            if mask:
                items.append(("u", mask))
            self.program.step(a, word, regs, found)
            items += [("d" if kind == "st" else "u", BIT[FILE[value]]) for kind, form, value in found
                      if form == "M" and value in FILE]
            mask = functools.reduce(lambda x, r: x | bit_of(r), sets, 0)
            if mask:
                items.append(("d", mask))
            return items

        return self.program.explore(routine, visit)[0]

    @functools.cached_property
    def pointed_at(self):
        """routines whose address is kept in data or loaded without being called there"""
        p, out = self.program, set()
        for routine in p.game:
            events = p.events(routine)
            called = {v for k, v in events if k == "C"}
            out |= {v for k, v in events if k == "A" and v in p.known and v not in called and v != routine}
        for a in range(BASE, p.end - 3, 4):
            if not GAME[0] <= a < GAME[1] and p.u32(a) in p.known:
                out.add(p.u32(a))
        return out

    @functools.cached_property
    def kept(self):
        """{routine: registers it only saves on the software stack and puts back}"""
        from read import Reader
        reader, out = Reader(self.program), {}
        for routine in self.program.game:
            lines = reader.lift(routine).split("\n")[1:]
            pushed, popped = [], set()
            for line in lines:
                m = re.match(r"   push (.*)$", line)
                if m:
                    pushed += m.group(1).split(", ")
                elif re.match(r" L[0-9A-F]+:", line) or "goto" in line or re.search(r"c\d+_\d+ = |^   \w+\(|return", line):
                    break
            for line in lines if pushed else []:
                m = re.match(r"   (.*) = pop$", line)
                if m:
                    popped |= set(m.group(1).split(", "))
                m = re.match(r"   (\S+) = (?:\(SP << 2\)\[0\]|t\d+_?\d*\[0\]|\(t\d+_?\d* << 2\)\[-?[0-9A-F]+\])$", line)
                if m:
                    popped.add(m.group(1))
            mask = sum(BIT[n] for n in set(pushed) & popped if n in BIT)
            if mask:
                out[routine] = mask
        return out

    @functools.cached_property
    def graph(self):
        """every routine's blocks, without the reads that only save a register"""
        out = {}
        for routine in self.program.game:
            blocks = self.blocks(routine)
            left = keeps = self.kept.get(routine, 0)
            if keeps:
                items, nexts = blocks[routine]
                new = []
                for kind, value in items:
                    if kind == "u" and value & left:
                        left, value = left & ~value, value & ~keeps
                        if not value:
                            continue
                    new.append((kind, value))
                blocks = {**blocks, routine: (new, nexts)}
            out[routine] = blocks
        return out

    @staticmethod
    def _inside(successors):
        return [s for s in successors if not isinstance(s, tuple)]

    @functools.cached_property
    def solved(self):
        """(taken, surely changed, maybe changed, maybe read afterwards), each {routine: mask}"""
        graph, everything = self.graph, ALL_WORDS | LOST_IN_CALL
        routines = list(graph)
        pointed = [r for r in self.pointed_at if r in graph]
        takes, kills = dict.fromkeys(routines, 0), dict.fromkeys(routines, everything)
        order = {r: sorted(graph[r], reverse=True) for r in routines}
        any_takes = 0

        def across(targets, now):
            """what is live before a call, given what is live after it, and what the call surely changes"""
            taken, killed = any_takes, 0                             # through a pointer: as bad as can be
            if targets:
                taken, killed = 0, everything
                for v in targets:                                    # a library routine is not in takes, and touches none
                    taken, killed = taken | takes.get(v, 0), killed & kills.get(v, 0)
            killed |= LOST_IN_CALL
            return now & ~killed | taken, killed

        while True:
            any_takes = functools.reduce(lambda x, r: x | takes[r], pointed, 0) & ALL_WORDS | MAYBE_READ_BY_ANY
            changed = False
            for r in routines:
                live, dead = dict.fromkeys(graph[r], 0), dict.fromkeys(graph[r], everything)
                again = True
                while again:
                    again = False
                    for b in order[r]:
                        items, nexts = graph[r][b]
                        nexts = self._inside(nexts)
                        now, gone = 0, everything if nexts else 0
                        for s in nexts:
                            now, gone = now | live[s], gone & dead[s]
                        for kind, v in reversed(items):
                            if kind == "u":
                                now |= v
                            elif kind == "d":
                                now, gone = now & ~v, gone | v
                            else:
                                now, killed = across(v, now)
                                gone |= killed
                        if (now, gone) != (live[b], dead[b]):
                            live[b], dead[b], again = now, gone, True
                gone = dead[r] & ~self.kept.get(r, 0)
                if (live[r], gone) != (takes[r], kills[r]):
                    takes[r], kills[r], changed = live[r], gone, True
            if not changed:
                break

        changes, changed = dict.fromkeys(routines, 0), True
        while changed:
            changed = False
            for r in routines:
                mask = changes[r]
                for items, _ in graph[r].values():
                    for kind, v in items:
                        if kind == "d":
                            mask |= v
                        elif kind == "c":
                            mask |= LOST_IN_CALL if v else everything
                            for to in v or ():
                                mask |= changes.get(to, 0)
                mask &= ~self.kept.get(r, 0)
                if mask != changes[r]:
                    changes[r], changed = mask, True

        after, after_unknown, pointed, changed = dict.fromkeys(routines, 0), 0, set(pointed), True

        def back(r, b, live, note):
            nonlocal after_unknown
            items, nexts = graph[r][b]
            nexts = self._inside(nexts)
            now = 0 if nexts else after[r] | (after_unknown if r in pointed else 0)
            for s in nexts:
                now |= live[s]
            grew = False
            for kind, v in reversed(items):
                if kind == "u":
                    now |= v
                elif kind == "d":
                    now &= ~v
                else:
                    if note and v is None and now & ~after_unknown:
                        after_unknown, grew = after_unknown | now, True
                    for to in v or () if note else ():
                        if to in after and now & ~after[to]:
                            after[to], grew = after[to] | now, True
                    now, _ = across(v, now)
            return now, grew

        while changed:
            changed = False
            for r in routines:
                live, again = dict.fromkeys(graph[r], 0), True
                while again:
                    again = False
                    for b in order[r]:
                        now, _ = back(r, b, live, False)
                        if now != live[b]:
                            live[b], again = now, True
                for b in order[r]:
                    changed |= back(r, b, live, True)[1]
        for r in pointed:
            after[r] |= after_unknown
        return takes, kills, changes, after

    # ---- who reads a register after a routine -------------------------------------------------------

    @functools.cached_property
    def call_sites(self):
        sites = collections.defaultdict(list)
        for r, blocks in self.graph.items():
            for b, (items, _) in blocks.items():
                for i, (kind, targets) in enumerate(items):
                    for v in targets or () if kind == "c" else ():
                        sites[v].append((r, b, i))
        return sites

    def _in_calls(self, targets, bit, caller=None):
        """(where a called routine certainly reads a register, whether every one of them changes it)"""
        takes, kills, _, _ = self.solved
        there = next((found for v in targets if v != caller and takes.get(v, 0) & bit
                      and (found := self._first_read(v, bit))), None)
        return there, all(kills.get(v, 0) & bit for v in targets)

    def _first_read(self, routine, bit):
        """where a routine certainly reads the register it is given, if it does"""
        known = self.__dict__.setdefault("_first_reads", {})
        if (routine, bit) not in known:
            known[routine, bit] = None                               # what a routine that calls itself sees
            known[routine, bit] = self._find_first_read(routine, bit)
        return known[routine, bit]

    def _find_first_read(self, routine, bit):
        seen, todo = {routine}, [routine]
        while todo:
            b = todo.pop()
            items, nexts = self.graph[routine][b]
            for kind, v in items:
                if kind == "u" and v & bit:
                    return routine, b
                if kind == "d" and v & bit or kind == "c" and v is None:
                    break
                if kind == "c":
                    there, changed = self._in_calls(v, bit, routine)
                    if there:
                        return there
                    if changed:
                        break
            else:
                fresh = [s for s in self._inside(nexts) if s not in seen]
                seen.update(fresh)
                todo += fresh
        return None

    def readers(self, routine, register):
        """The places that read a register as this routine leaves it, on any way the game may go on. A call through a
        pointer ends a way: what it leads to is not known (see may_keep)."""
        bit, found, seen, todo = BIT[register], set(), set(), list(self.call_sites.get(routine, ()))
        while todo:
            r, b, i = todo.pop()
            items, nexts = self.graph[r][b]
            for kind, v in items[i + 1:]:
                if kind == "u" and v & bit:
                    found.add((r, b))
                    break
                if kind == "d" and v & bit or kind == "c" and v is None:
                    break
                if kind == "c":
                    there, changed = self._in_calls(v, bit)
                    if there:
                        found.add(there)
                    if there or changed:
                        break
            else:
                nexts = self._inside(nexts)
                if nexts:
                    fresh = [(r, s, -1) for s in nexts if (r, s) not in seen]
                    seen.update((r, s) for _, s, _ in fresh)
                    todo += fresh
                elif ("returned", r) not in seen:
                    seen.add(("returned", r))
                    todo += self.call_sites.get(r, ())
        return sorted(found)

    @functools.lru_cache(None)
    def may_keep(self, routine):
        """the arcade registers this changes that might be read afterwards, if only by a routine called through a pointer"""
        _, _, changes, after = self.solved
        return tuple(n for n in names(changes[routine] & after[routine]) if n not in SH4)

    @functools.lru_cache(None)
    def must_keep(self, routine):
        """those of them that something does read on some way on"""
        return tuple(n for n in self.may_keep(routine) if self.readers(routine, n))

    def arguments(self, routine):
        """the SH-4 argument registers it reads: 4 to 7, and 20 to 27 for floats"""
        takes = self.solved[0]
        if routine not in takes:
            return [4, 5, 6, 7]
        return [r for r in range(4, 8) if takes[routine] & BIT[f"r{r}"]] + \
               [FP + r for r in range(4, 12) if takes[routine] & BIT[f"fr{r}"]]

    def returns(self, routine, register="r0"):
        after = self.solved[3]
        return routine not in after or bool(after[routine] & BIT[register])
