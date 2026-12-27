"""Run the reference cases with every routine that is in C checked against the recompiled one, call by call.

Needs Linux and a C compiler. The first build takes several minutes; after that only what changed is compiled. The work
folder must be outside the checkout: it holds code made from the game."""

import argparse
import collections
from concurrent.futures import ThreadPoolExecutor
import hashlib
import inspect
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time

from diagnostic import run_player
import finish
from program import ADDRESS_OF, BASE, FP, ROOT, Program
from registers import Registers
import table

sys.path.insert(0, str(ROOT / "tools"))
import check_startup  # noqa: E402

HERE = Path(__file__).resolve().parent
KATANA = ROOT / "katana-recomp"
LIBRARIES = {"files": "mkg_files.c", "backup": "mkg_backup.c", "pad": "mkg_pad.c"}
NUMBERS = {"vectors.c", "rotations.c"}                      # routines here only take numbers, so random ones will do (but see ON_OBJECTS)
ANGLES = {0x8C08EF80, 0x8C08F000}
BEGIN_SCRIPT = 0x8C0DC920
LEAVE = 0x8C2F3074
FIRST_MOVES = {"versus": 0, "combat": 280, "arcade": 560, "practice": 800}
# Routines the cases hardly call are also tried on objects of the running game, with these in their registers: o an object,
# p a part of it, m its model, M the part's motion, t its table of parts, a its animation, z its frame, k its kind, n a
# small number, l the world's list, c a colour, v numbers (V by byte address), r a routine, f a fighter's process and g that fighter, A the
# fighter with a weapon in his hand, w a weapon to hold, W one lying there, T one that flies, K one at his feet, R a
# process that holds a rope, s a script to be in, i words behind the call, B a script of bursts, u a burst, L a list of
# routines, N one without its count, G what only Goro does, P weapons in an arena, h a portrait (1..20), b 0 or 1, a digit itself.
# A routine that is not in this list gets a fighter and numbers (check.c), and one with + has those and the rest.
# Upper-case registers are the arcade's, and 8C...... is a variable of the game.
ON_OBJECTS = {
    0x8C065C20: "", 0x8C065C60: "r4=c", 0x8C065CE0: "R0=n r4=c", 0x8C065D80: "r4=o", 0x8C065E60: "AR2=v AR6=o",
    0x8C065EC0: "AR0=o", 0x8C065F00: "r4=r", 0x8C066220: "", 0x8C066440: "", 0x8C066B20: "AR0=o", 0x8C066C60: "AR0=o",
    0x8C066D40: "AR0=p AR6=o R0=n R1=k", 0x8C066DC0: "AR0=p AR1=l", 0x8C066DE0: "AR0=p AR1=p",
    0x8C066E80: "AR0=p AR6=o R0=n R1=k", 0x8C066F00: "AR0=p AR6=o R0=n R1=k", 0x8C067040: "AR0=p AR6=o R0=n R1=k",
    0x8C067220: "AR0=p AR6=o R0=n R1=k", 0x8C0672A0: "AR0=p AR6=o R0=n R1=k", 0x8C067AE0: "AR0=o",
    0x8C067CC0: "AR0=o AR6=o R0=n R1=k", 0x8C067E20: "R0=k", 0x8C067EA0: "AR0=o AR6=o R0=n R1=k", 0x8C067F00: "R0=k",
    0x8C068300: "AR1=m AR6=o", 0x8C068B20: "AR0=o", 0x8C068C00: "AR0=p AR1=v", 0x8C068CC0: "AR0=p AR1=v",
    0x8C068EC0: "AR0=o AR6=o", 0x8C069800: "AR1=a AR6=o R0=z", 0x8C069960: "AR6=o", 0x8C069A00: "AR0=v AR6=o",
    0x8C069B60: "AR0=p R1=n", 0x8C069BE0: "AR0=p AR1=l AR6=o", 0x8C069C80: "AR0=p AR6=o", 0x8C069D00: "AR0=p AR1=t",
    0x8C069DA0: "AR0=o AR6=o R0=n R1=k", 0x8C06A140: "AR0=o AR6=o R0=n R1=k", 0x8C06A180: "AR6=o",
    0x8C06A280: "AR0=o AR6=o R0=n R1=k", 0x8C06A3E0: "AR6=o R0=n", 0x8C06A500: "AR6=o",
    0x8C06A520: "AR0=o AR6=o R0=n R1=k", 0x8C06A5C0: "AR1=M", 0x8C06AB60: "AR0=o", 0x8C06ABA0: "AR0=o",
    0x8C06ABE0: "", 0x8C06AC20: "", 0x8C06AC60: "", 0x8C06ACA0: "", 0x8C06ACE0: "", 0x8C073F60: "AR4=o",
    0x8C12FDA0: "R0=n", 0x8C12FE60: "R0=n", 0x8C130040: "R0=n", 0x8C130080: "R0=n", 0x8C1300E0: "", 0x8C1301E0: "",
    0x8C130200: "", 0x8C130280: "", 0x8C130380: "", 0x8C1303A0: "", 0x8C136440: "AR6=o R0=n", 0x8C136A80: "AR7=f",
    0x8C13DC40: "AR7=f R0=n", 0x8C150DA0: "", 0x8C150E80: "R0=n", 0x8C150FE0: "AR0=p R0=n",
    0x8C08B9E0: "", 0x8C08BAA0: "", 0x8C08BB00: "", 0x8C093000: "AR7=f", 0x8C095260: "", 0x8C09ADE0: "r4=v", 0x8C09AEE0: "r4=v",
}
# What a button starts, in the phases that the cases press nothing in.
PRESSED = """1520 15c0 15e0 1600 1680 18e0 1920 1960 1980 1a00 1a40 1a80 1b20 1b60 1b80 1c00 1c40 1c80 1cc0 1d80 1da0 1e20 1e60
    1e80 1ea0 1f20 1f40 1fa0 1fc0 2080 20c0 20e0 2160 21a0 21e0 2600 2680 26c0 2700 2720 2780 27c0 27e0 2860 28a0 28e0 2900
    2980 2ca0 2d00 2da0 2e00"""
ON_OBJECTS.update({0x8C0E0000 + int(low, 16): "AR7=f 8C33619C=b 8C3361A0=b" for low in PRESSED.split()})
ON_OBJECTS.update({a: "AR7=f 8C31631C=4 8C33619C=1 8C3361A0=1" for a in (0x8C0E2200, 0x8C0E2300, 0x8C0E2400, 0x8C0E2500)})
# What only a few moves of some characters need. In these a fighter is asked something.
ASKED = """0e4020 0e4080 0e4140 0e4180 0e41e0 0e42a0 0e4300 0e4360 0e4420 0e4480 0e44e0 0e4540 0e45a0 0e4600 0e4660 0e4680 0e4700
    0e47a0 0e47e0 0e4840 0e4860 0e48c0 0e4920 0e4940 0e49c0 0e4a00 0e4a60 0e4b00 0e4bc0 0e4be0 0e4ce0 0e4dc0 0e4e20 0e4fe0
    0e5060 0e5120 0e5180 0e5200 0e5220 0e53c0 0e55c0 0e5620 0e7740 0e77c0 135f20 136220 136280 136ba0 136d20 137040 1375c0
    137ce0 137d40 137da0 137e00 137f00 137f40 1380a0 1383c0 138760 138860 1388c0 138900 138a00 138b40 138b80 138ca0 139900
    139d40 13a0c0 1361a0 0fd5e0 102fc0 101fa0 101ee0 1028a0 1030c0 103100"""
ON_OBJECTS.update({0x8C000000 + int(low, 16): "AR7=f AR6=g" for low in ASKED.split()})
ON_OBJECTS.update({0x8C0E4960: "AR7=f AR6=g R1=n", 0x8C0E5500: "AR7=f AR6=g R1=n", 0x8C0E5560: "AR7=f AR6=g R1=n",
                   0x8C0E4D60: "AR0=o", 0x8C139E00: "AR0=o", 0x8C139960: "AR6=o AR5=o", 0x8C06A920: "AR0=o AR1=v",
                   0x8C151E40: "AR7=f AR6=g AR4=g AR5=B", 0x8C151C40: "AR7=f AR6=g AR4=g AR1=u",
                   0x8C06B1E0: "AR0=v AR1=b AR2=8 AR3=p AR4=n", 0x8C165C40: "AR0=v AR1=b AR2=8 AR3=p AR4=n",
                   0x8C1363C0: "AR7=f AR6=g R0=n", 0x8C139FE0: "AR7=f AR6=g R0=n", 0x8C0E75A0: "AR7=f AR6=g",
                   0x8C138020: "AR7=f AR6=g", 0x8C139E60: "AR7=f AR6=g", 0x8C138780: "AR7=f AR6=g",
                   0x8C0E59E0: "AR7=f AR6=g 8C309A7C=K", 0x8C0E4EC0: "AR7=f AR6=g 8C309A7C=K",
                   0x8C0FD1E0: "AR7=f AR6=g R4=w", 0x8C0FA060: "AR7=f AR6=g AR0=W", 0x8C0DFAA0: "AR7=f AR6=g R0=s",
                   0x8C0DED40: "AR7=f AR6=g R1=n R0=s", 0x8C096320: "AR7=f AR6=g R0=i",
                   0x8C13C5C0: "+AR6=A", 0x8C13D8E0: "+AR6=A", 0x8C1235A0: "+AR6=A", 0x8C144DE0: "+AR6=A", 0x8C1443A0: "+AR6=A",
                   0x8C144B60: "+AR6=A", 0x8C0B1AE0: "AR7=f AR6=g r4=L", 0x8C0B35C0: "AR7=f AR6=g r4=N",
                   0x8C0B3BC0: "AR7=f AR6=g r4=G", 0x8C13CEA0: "+AR6=T", 0x8C13CE00: "+AR6=T", 0x8C148DE0: "AR7=R AR6=o",
                   0x8C148C80: "AR7=R AR6=o", 0x8C148B00: "AR7=R AR6=o"})
ON_OBJECTS[0x8C08C300] = "AR5=P"
# A frame belongs to one of two players and blinks between two pictures. The place used to look up a
# character is a one-based portrait number. An arbitrary bit pattern here can index the SH-4 stack.
ON_OBJECTS.update({0x8C09A960: "AR7=f AR4=n", 0x8C1531E0: "R0=b R1=b", 0x8C155E20: "R3=h",
                   0x8C155EA0: "+AR4=b", 0x8C1566A0: "+AR4=b", 0x8C1581E0: "AR0=o",
                   0x8C158580: "r4=o r5=V", 0x8C158900: "AR0=v AR1=v"})
# The characters' costumes: an object, and which one.
ON_OBJECTS.update({0x8C130000 + int(low, 16): "AR0=o R2=n" for low in """4000 4080 40e0 4140 4180 41e0 4240 4280 42e0 4320 4380 43e0
    4440 44a0 4500 4560 45c0 4600 4680 46c0""".split()})


def write_if_changed(path, text):
    if not path.is_file() or path.read_text(encoding="utf-8") != text:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")


COMPARED = re.compile(r"    /\* 8c[0-9a-f]{6}: fcmp/\w\w fr(\d+),fr(\d+)")
WHOLE = re.compile(r"    /\* 8c[0-9a-f]{6}: ftrc fr(\d+)")
LABEL = re.compile(r"L_(8c[0-9a-f]{6}):;$")
STEP = re.compile(r" {4,}/\* (?:slot )?(8c[0-9a-f]{6}): (b[tf])?")
JUMP = re.compile(r"( +if \((?:!?c->t|cond)\)) (?:\{ (.*goto L_\w+;) \}|(goto L_\w+;))$")
LOADED = re.compile(r" {4}c->r\[(\d+)\] = 0x(8c[0-9a-f]{6})u;$")
CHANGED = re.compile(r"\bc->r\[(\d+)\] (?:[-+|&^]|<<|>>)?= ")
STORED = re.compile(r"kr_write32\(c, c->r\[(\d+)\](?: \+ (\d+)u)?, ")
FETCHED = re.compile(r" {4}c->r\[(\d+)\] = kr_read32\(c, c->r\[(\d+)\]\);$")
TESTED = re.compile(r"c->t = \(\(c->r\[(\d+)\] & c->r\[(\d+)\]\) == 0\);")
NUMBER = re.compile(r"(\+=)? ?\b0x([0-9a-fA-F]{1,8})u")
NOT_NUMBERS = {0xFFFFFF, 0x80000000, *range(0xFFFFFFE0, 0xFFFFFFFF)}    # an address's and a sign's bits, and shifts
INTO_THE_ORIGINALS = """extern uint8_t check_seen[]; void check_see(uint32_t place);
#define BLOCK(a) do { if (!check_seen[(a) - 0x%08Xu]) check_see((a) - 0x%08Xu); } while (0)
extern int check_on_trial; void check_read(uint32_t address, uint32_t stack), check_write(uint32_t address), check_call(uint32_t target);
void check_floats(float a, float b), check_whole(float a);
static inline uint32_t try_read32(kr_ctx *c, uint32_t a) { if (check_on_trial) check_read(a, c->r[15]); return kr_read32(c, a); }
static inline uint16_t try_read16(kr_ctx *c, uint32_t a) { if (check_on_trial) check_read(a, c->r[15]); return kr_read16(c, a); }
static inline uint8_t try_read8(kr_ctx *c, uint32_t a) { if (check_on_trial) check_read(a, c->r[15]); return kr_read8(c, a); }
static inline void try_write32(kr_ctx *c, uint32_t a, uint32_t v) { if (check_on_trial) check_write(a); kr_write32(c, a, v); }
static inline void try_write16(kr_ctx *c, uint32_t a, uint16_t v) { if (check_on_trial) check_write(a); kr_write16(c, a, v); }
static inline void try_write8(kr_ctx *c, uint32_t a, uint8_t v) { if (check_on_trial) check_write(a); kr_write8(c, a, v); }
static inline void try_call(kr_ctx *c, uint32_t target) { if (check_on_trial) check_call(target); kr_call(c, target); }
#define kr_read32 try_read32
#define kr_read16 try_read16
#define kr_read8 try_read8
#define kr_write32 try_write32
#define kr_write16 try_write16
#define kr_write8 try_write8
#define kr_call try_call
""" % (table.GAME[0], table.GAME[0])


def mark_blocks(out, work):
    """Each stretch of recompiled code without a jump tells the checker that it runs, and so does each conditional jump that
    is taken, under the odd address after its own. (One after a test of LEAVE hardly ever is, so it only counts if it
    takes time.) On trial, the checker also sees each address the code uses. blocks.json has the stretches with their
    lengths, the jumps with a 0, the numbers in the code, to try, and the variables that some routine writes."""
    blocks, written = {}, set()
    for path in sorted(out.glob("func_*.c")):
        lines, routine, begins, points_at, leave, asks = [], 0, 0, {}, set(), False
        for line in path.read_text(encoding="utf-8").splitlines():
            if line.startswith("void f_8c"):
                routine, begins, points_at, leave = int(line[7:15], 16), 0, {}, set()
                if table.GAME[0] <= routine < table.GAME[1]:
                    found, jumps, numbers = blocks[routine] = [], [], []
                else:
                    routine = 0
            label, step = LABEL.match(line), STEP.match(line)
            for register, offset in STORED.findall(line):
                if register in points_at:
                    written.add(points_at[register] + int(offset or 0))
            fetched, tested = FETCHED.match(line), TESTED.search(line)
            if "c->t = " in line:
                asks = bool(tested) and tested.group(1) == tested.group(2) and tested.group(1) in leave
            is_leave = fetched and points_at.get(fetched.group(2)) == LEAVE
            for register in CHANGED.findall(line):
                points_at.pop(register, None)
                leave.discard(register)
            if is_leave:
                leave.add(fetched.group(1))
            if loaded := LOADED.match(line):
                points_at[loaded.group(1)] = int(loaded.group(2), 16)
            compared, whole = COMPARED.match(line), WHOLE.match(line)
            if routine and label:
                found.append([int(label.group(1), 16), 0])
                line, begins = f"{line} BLOCK(0x{label.group(1)}u);", 0
            elif routine and step:
                if begins and line.startswith("    /*"):
                    found.append([int(step.group(1), 16), 0])
                    lines.append(f"    BLOCK(0x{step.group(1)}u);")
                    begins = 0
                found[-1][1] += 1
                begins = begins or (int(step.group(1), 16) if step.group(2) else 0)
            elif routine and begins and (jump := JUMP.match(line)):
                if not asks or "KR_POLL_AT" in line:
                    jumps.append([begins + 1, 0])
                    line = f"{jump.group(1)} {{ BLOCK(0x{begins + 1:08x}u); {jump.group(2) or jump.group(3)} }}"
            elif routine and found and "r[15]" not in line:
                for added, digits in NUMBER.findall(line):
                    number = int(digits, 16)
                    if added:                      # -5 is how it finds out whether something is 5
                        number = 0x100000000 - number if number > 0x80000000 else 0x8C000000
                    if number >> 24 != 0x8C and number not in NOT_NUMBERS:
                        numbers.append(number)
            lines.append(line)
            if compared:
                lines.append("    if (check_on_trial) check_floats(kr_f(c, %s), kr_f(c, %s));" % compared.groups())
            if whole:
                lines.append("    if (check_on_trial) check_whole(kr_f(c, %s));" % whole.group(1))
            if line == '#include "funcs.h"':
                lines.append(INTO_THE_ORIGINALS)
        path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    known = {a: (found + jumps, sorted(set(numbers))) for a, (found, jumps, numbers) in blocks.items()}
    write_if_changed(work / "blocks.json", json.dumps({**known, "written": sorted(written)}))


# draw_device.c and draw_textures.c call device services directly. Only
# the live pass may initialize the display or drive, or upload a texture.
# Record each call and replay its result, timing and RAM changes on the
# comparison copy. Bits 0..3 mark the argument registers r4..r7.
SERVICES = {
    0x8C046114: 0, 0x8C04613E: 0,
    0x8C02B14C: 1, 0x8C02B1DC: 0x0F, 0x8C02BFA6: 1,
    0x8C16E910: 0, 0x8C042AAA: 0x0F,
    0x8C02DE7A: 0x0F,  # texture upload, including the source and destination
}


def checked_entries(program):
    return sorted([*program.game, *SERVICES])


def generate(program, boot, work):
    """the recompiled game with every routine of its own going through check_enter"""
    tables = work / "every-routine.csv"
    write_if_changed(tables, "address,function\n" + "".join(f"{a:08x},check_{a:08x}\n" for a in checked_entries(program)))
    out, done = work / "generated", work / "generated.key"
    parts = [tables] + [ROOT / "native" / f"{n}-us-v1.006.csv" for n in LIBRARIES]
    parts += sorted((KATANA / "recomp").rglob("*.py"))
    marks = INTO_THE_ORIGINALS + inspect.getsource(mark_blocks)     # what goes into them besides the game
    key = hashlib.sha256(marks.encode() + b"".join(p.read_bytes() for p in parts)).hexdigest()
    if out.is_dir() and done.is_file() and done.read_text() == key:
        return out
    command = [sys.executable, "-B", KATANA / "tools/recompile.py", boot, "--out", out, "--base", hex(BASE)]
    for p in parts[:4]:
        command += ["--overrides", p]
    subprocess.run(command, check=True)
    mark_blocks(out, work)
    done.write_text(key)
    return out


def taken(registers, routine):
    """the arguments of a routine, as bits: r4 to r7, then fr4 to fr7"""
    bits = [q - 4 if q < 8 else q - FP for q in registers.arguments(routine)]
    return [bit for bit in bits if bit < 8]


def leave_the_game(program, registers):
    """the routines that call the console's libraries"""
    low, high = table.GAME
    found = set()
    for routine in program.game:
        for items, _ in registers.graph[routine].values():
            if any(kind == "c" and targets and any(not low <= t < high for t in targets) for kind, targets in items):
                found.add(routine)
    return found


def begin_scripts(program, registers):
    """the routines that begin the script of a move"""
    return {routine for routine in program.game for items, _ in registers.graph[routine].values()
            if any(kind == "c" and targets and BEGIN_SCRIPT in targets for kind, targets in items)}


def see_that_native_code_is_called(registers):
    """Other native code stands at some addresses, the enhancements' above all. The C must call those. If it did their work
    itself, an enhancement would be gone from the game, and a check without enhancements would not notice."""
    elsewhere = table.others()
    port = "".join(path.read_text(encoding="utf-8") for path in (ROOT / "port").glob("*.[ch]")).lower()
    for routine, _, name in table.ported():
        called = {t for items, _ in registers.graph[routine].values() for kind, to in items if kind == "c" for t in to or ()}
        for address in sorted(called & elsewhere.keys()):
            if f"0x{address:08x}" not in port:
                raise SystemExit(f"{name}: {routine:08x} calls {address:08x}, which {elsewhere[address]} replaces. "
                                 f"Call it with port_call(c, 0x{address:08X}u).")


def wrappers(program, registers, work):
    """the C file with one wrapper and one line of the table for each routine"""
    leave, begin = leave_the_game(program, registers), begin_scripts(program, registers)
    blocks = json.loads((work / "blocks.json").read_text())
    ported = {address: name for address, _, name in table.ported()}
    lines = ['#include "check.h"']
    rows = []
    for i, a in enumerate(checked_entries(program)):
        lines.append(f"void f_{a:08x}(kr_ctx *c); void check_{a:08x}(kr_ctx *c) {{ check_enter(c, &check_table[{i}]); }}")
        ours, keep, returns, given, known = "0", [0] * 4, 0, None, "0, 0, 0, 0"
        if a in ported:
            parts, numbers = [block for block, _ in blocks[str(a)][0]], blocks[str(a)][1] or [1]
            lines.append(f"void port_{a:08x}(kr_ctx *c);")
            for name, values in (("blocks", parts), ("numbers", numbers)):
                lines.append(f"static const uint32_t {name}_{a:08x}[] = {{{', '.join(map(hex, values))}}};")
            known = f"blocks_{a:08x}, {len(parts)}, numbers_{a:08x}, {len(numbers)}"
            ours = f"port_{a:08x}"
            for name in registers.may_keep(a):
                word = (ADDRESS_OF[name] & 0xFFF) // 4
                keep[word // 32] |= 1 << word % 32
            returns = bool(registers.readers(a, "r0")) | bool(registers.readers(a, "fr0")) << 1
            given = "angles" if a in ANGLES else ON_OBJECTS.get(a, "numbers" if ported[a] in NUMBERS else None)
        words = ", ".join(f"0x{k:x}u" for k in keep)
        external = a in leave or a in SERVICES
        arguments = SERVICES.get(a, 0)
        if a in leave:
            arguments = sum(1 << bit for bit in taken(registers, a))
        rows.append(f'    {{0x{a:08x}u, "{ported.get(a, "")}", f_{a:08x}, {ours}, {{{words}}}, {int(returns)}, '
                    + ("0" if given is None else f'"{given}"')
                    + f", {int(external)}, {arguments}"
                    + f", {int(a in begin)}, {known}"
                    + ", 0, 0, 0, 0, 0, 0, 0},")
    path = work / "wrappers.c"
    written = ", ".join(map(hex, blocks["written"]))
    write_if_changed(path, "\n".join(lines) + "\ncheck_routine check_table[] = {\n" + "\n".join(rows) +
                     f"\n}};\nconst uint32_t check_count = {len(rows)};\n"
                     f"const uint32_t check_written[] = {{{written}}}, check_written_count = {len(blocks['written'])};\n")
    return path


def compile_all(cc, generated, wrapper, work, jobs=None):
    """the runner, compiling only what changed since last time"""
    chd = KATANA / "third_party/libchdr"
    objects = work / "objects"
    objects.mkdir(exist_ok=True)
    common = ["-std=c11", "-O1", "-DKR_TRACE", "-DKR_WITH_CHD", "-D_DEFAULT_SOURCE", "-ffp-contract=off",
              "-fno-strict-aliasing", f"-I{KATANA}/runtime/include", f"-I{generated}", f"-I{chd}/include", f"-I{HERE}"]
    quiet = ["-w", f"-I{chd}/deps/lzma-26.02/include", f"-I{chd}/deps/miniz-3.1.2", f"-I{chd}/deps/zstd-1.6.0"]
    strict = ["-Wall", "-Wextra", "-Werror"]

    def headers(*folders):
        return b"".join(h.read_bytes() for folder in folders for h in sorted(folder.glob("*.h")))

    runtime = headers(KATANA / "runtime/include/kr", KATANA / "runtime/src", generated)
    ours = runtime + headers(ROOT / "port", HERE)
    sources = [(p, quiet, runtime) for p in sorted(generated.glob("*.c")) + [chd / "unity.c"]]
    sources += [(p, strict, runtime) for folder in ("src", "lib") for p in sorted((KATANA / "runtime" / folder).glob("*.c"))]
    sources += [(ROOT / "native" / name, strict, runtime) for name in LIBRARIES.values()]
    sources += [(p, strict, ours) for p in table.sources() + [HERE / "check.c"]] + [(wrapper, quiet, ours)]

    def one(job):
        source, flags, needs = job
        key = hashlib.sha256(source.read_bytes() + needs + " ".join([cc, *common, *flags]).encode())
        made = objects / f"{source.stem}-{key.hexdigest()[:20]}.o"
        if not made.is_file():
            subprocess.run([cc, *common, *flags, "-c", source, "-o", f"{made}.part"], check=True)
            os.replace(f"{made}.part", made)
        return made

    with ThreadPoolExecutor(jobs or 1) as pool:
        made = list(pool.map(one, sources))
    runner = work / "port_check"
    subprocess.run([cc, "-o", runner, *made, "-Wl,--wrap=_Exit", "-Wl,--wrap=kr_call",
                    "-Wl,--wrap=kr_event", "-Wl,--wrap=kr_event_at", "-Wl,--wrap=kr_trace_hit",
                    "-Wl,--wrap=kr_ta_write", "-Wl,--wrap=kr_write32_slow", "-Wl,--wrap=kr_state_load",
                    "-lm", "-lpthread", "-ldl"], check=True)
    return runner


Total = collections.namedtuple("Total", "name calls compared interrupted wrong other_time longest")


def run_cases(runner, boot, tracks, cases, settings, jobs=None):
    """Run cases side by side; {case: log}. A run always goes the same way, so its log is kept for as long as the runner
    stays the same, and a check that was cut off goes on where it stopped."""
    logs = runner.parent / "logs"
    logs.mkdir(exist_ok=True)
    program = hashlib.sha256(runner.read_bytes()).hexdigest()

    def one(case):
        cycles, script = check_startup.CASES[case]
        run = hashlib.sha256(repr((program, case, cycles, script, sorted(settings.items()))).encode()).hexdigest()
        kept = logs / f"{case}-{run[:20]}.log"
        if kept.is_file():
            return case, kept.read_text(encoding="utf-8")
        env = {k: v for k, v in os.environ.items() if not k.upper().startswith(("KR_", "PORT_CHECK", "MKG_"))}
        env.update(KR_CYCLES=str(cycles), KR_TIMEOUT="3600", KR_WATCH=check_startup.WATCH, KR_DISC=str(tracks), **settings)
        env["PORT_CHECK_FIRST_MOVE"] = str(FIRST_MOVES.get(case, 0))
        if "KR_LIBFLAC" in os.environ:
            env["KR_LIBFLAC"] = os.environ["KR_LIBFLAC"]
        if script:
            env["KR_MAPLE_SCRIPT"] = script
        result = run_player([str(runner), str(boot), hex(BASE)], env)
        log = result.stderr.decode("utf-8", "replace")
        if result.returncode:
            whole = logs / f"{case}-failed.txt"
            whole.write_text(log, encoding="utf-8")
            raise RuntimeError(f"{case}: the runner exited {result.returncode}. All it said is in {whole}\n{log[-2000:]}")
        kept.with_suffix(".part").write_text(log, encoding="utf-8")
        os.replace(kept.with_suffix(".part"), kept)
        return case, log

    with ThreadPoolExecutor(jobs or 1) as pool:
        return dict(pool.map(one, cases))


def add_up(logs):
    totals, notes, unmarked = {}, [], 0
    for case, log in logs.items():
        for line in log.splitlines():
            m = re.match(r"port check total: (\w{8}) (\S+) (\d+) (\d+) (\d+) (\d+) (\d+) (\d+)$", line)
            if m:
                address, now = int(m.group(1), 16), Total(m.group(2), *map(int, m.groups()[2:]))
                old = totals.get(address, Total(now.name, 0, 0, 0, 0, 0, 0))
                totals[address] = Total(now.name, *(x + y for x, y in zip(old[1:6], now[1:6])), max(old.longest, now.longest))
            elif line.startswith("port check unmarked:"):
                unmarked += int(line.split()[-1])
            elif line.startswith("port check:"):
                # Failure traces need their input case. Random summaries have a fixed
                # machine-readable suffix consumed by the totals below.
                notes.append(line if "random input" in line else f"{line} [{case}]")
    return totals, notes, unmarked


def verify_game(case, control, checked):
    """Ensure the comparison actually played the same game as the uninstrumented calls."""
    def results(log):
        try:
            summary = check_startup.summarize(case, *check_startup.CASES[case], 0, log)
        except ValueError as exc:
            raise RuntimeError(f"{case}: {exc}") from exc
        match = re.search(r"^port check game: (\d+) ([0-9a-f]{16})$", log, re.MULTILINE)
        if not match:
            raise RuntimeError(f"{case}: missing final game state")
        return {**summary, "steps": int(match[1]), "state": match[2]}

    expected, actual = results(control), results(checked)
    errors = [f"{key} {value} instead of {expected[key]}" for key, value in actual.items() if expected[key] != value]
    if errors:
        raise RuntimeError(f"{case}: checking changed the game: " + ", ".join(errors))


def trial_counts(logs, probe, moves, only=""):
    """Count actual trial starts and completions, never the scenario's starting index."""
    counts = [0, 0, 0, 0]
    for log in logs.values():
        for line in log.splitlines():
            if line.startswith("port check trials:"):
                attempts, compared, started, completed = map(int, line.split()[3:])
                for i, value in enumerate((attempts, compared, started, completed)):
                    counts[i] += value
    # A title-only run may never enter a fight. A focused run may select
    # only a routine with no object inputs. The full suite must do both
    # when asked, long before it starts the much slower finisher checks.
    if not only and FIRST_MOVES.keys() <= logs.keys():
        if 0 < probe <= 100 and not counts[1]:
            raise RuntimeError("No object trial reached a comparison. Check the frame trigger.")
        if moves and not counts[3]:
            raise RuntimeError("No simulated move completed. Check the fight trigger.")
    return tuple(counts)


def what_ran(blocks, logs, routines):
    """How much of the originals has been compared: (instructions, those that ran in a comparison), (conditional jumps,
    those that were taken in one) and {routine: [(block, instructions) that did not run]}. An odd block is a jump."""
    seen = {int(block, 16) for log in logs for line in log.splitlines() if line.startswith("port check seen:")
            for block in line.split()[3:]}
    code, jumps, missing = [0, 0], [0, 0], {}
    for routine in sorted(routines):
        for block, length in blocks[str(routine)][0]:
            count, step = (jumps, 1) if block & 1 else (code, length)
            count[0] += step
            if block in seen:
                count[1] += step
            else:
                missing.setdefault(routine, []).append((block, length))
    return tuple(code), tuple(jumps), missing


def main(command, argv):
    parser = argparse.ArgumentParser(prog="tools/port check", description=__doc__)
    parser.add_argument("boot", type=Path, help="1ST_READ.BIN of the US V1.006 disc")
    parser.add_argument("tracks", type=Path, help="the disc: its .gdi, .chd or folder of tracks")
    parser.add_argument("--work", type=Path, required=True, help="folder outside the checkout for the build")
    parser.add_argument("--cases", default=",".join(check_startup.CASES), help="which reference cases to run")
    parser.add_argument("--only", default="", help="addresses with commas: check just these routines")
    parser.add_argument("--random", type=int, default=20000, help="calls with random input for each routine that takes numbers")
    parser.add_argument("--probe", type=int, default=100, help="frames between calls on the running game's objects (0: none)")
    parser.add_argument("--moves", type=int, default=0, help="frames for each of the moves that fighters make on trial (0: none)")
    parser.add_argument("--fatalities", default="", metavar="NAMES", help="play these characters' finishing moves too, whole; or all")
    parser.add_argument("--unseen", action="store_true", help="list what no comparison reached: blocks+instructions, jumps>")
    parser.add_argument("--cc", default=os.environ.get("CC", "cc"))
    parser.add_argument("-j", "--jobs", type=int, default=1, help="maximum parallel compiles, game runs and finishing moves (default 1)")
    args = parser.parse_args(argv)
    if args.jobs is not None and args.jobs < 1:
        parser.error("--jobs must be positive")
    work = args.work.resolve()
    if work == ROOT or ROOT in work.parents:
        parser.error("choose --work outside the checkout")
    work.mkdir(parents=True, exist_ok=True)
    started = time.time()
    program = Program(args.boot, work)
    generated = generate(program, args.boot, work)
    registers = Registers(program, work)
    see_that_native_code_is_called(registers)
    runner = compile_all(args.cc, generated, wrappers(program, registers, work), work, args.jobs)
    print(f"Built {runner} in {time.time() - started:.0f} s", flush=True)

    cases = [c for c in args.cases.split(",") if c]
    # Same executable, disc, controller script and libraries. Run the control
    # without replacements or synthetic trials. A cycle limit alone does not
    # tell us whether the game made progress or was stuck waiting for events.
    controls = run_cases(runner, args.boot, args.tracks, cases, {"PORT_CHECK_VERIFY": "1"}, args.jobs)
    settings = {"PORT_CHECK": "check", "PORT_CHECK_ONLY": args.only, "PORT_CHECK_VERIFY": "1"}
    logs = run_cases(runner, args.boot, args.tracks, cases[:1], {**settings, "PORT_CHECK_RANDOM": str(args.random)}, args.jobs) \
        if args.random else {}
    random_notes = [line for line in add_up(logs)[1] if "random input" in line]
    notes = [line for line in add_up(logs)[1] if "random input" not in line]
    played = run_cases(runner, args.boot, args.tracks, cases,
                       {**settings, "PORT_CHECK_PROBE": str(args.probe), "PORT_CHECK_MOVES": str(args.moves)}, args.jobs)
    for runs in (logs, played):
        for case, log in runs.items():
            verify_game(case, controls[case], log)
    print(f"Control runs matched on inputs, rendering, scheduler steps and final state ({len(played)} total).", flush=True)
    attempted, compared, started_moves, completed = trial_counts(played, args.probe, args.moves, args.only)
    if args.probe or args.moves:
        print(f"Object trials compared {compared:,} of {attempted:,} attempts. "
              f"Simulated moves completed {completed:,} of {started_moves:,} attempts.", flush=True)
    other_ends = []
    if args.fatalities:
        whole, other_ends, shifted = finish.play_all(runner, args.boot, args.tracks, work, finish.names_of(args.fatalities), settings, args.jobs)
        played.update(whole)
        print(f"{len(whole)} fatalities played by the original and by the port: "
              f"{'gameplay memory matched at the next common logic tick' if not other_ends else 'NOT the same'}. "
              f"With deferred interrupts, {shifted} vblank saves had a logic tick offset.", flush=True)
    totals, more, unmarked = add_up(played)
    notes += other_ends + more
    if args.only:
        totals = {a: t for a, t in totals.items() if f"{a:08x}" in args.only.lower()}

    for line in notes[:40]:
        print(line)
    longest = {address: cycles for address, cycles, _ in table.ported()}
    late = 0                                       # a routine that takes longer than it says can keep an interrupt waiting
    for address, t in sorted(totals.items()):
        if t.wrong or t.other_time:
            print(f"{address:08x} {t.name}: {t.compared} calls compared, {t.wrong} differences, {t.other_time} took other cycles")
        if t.longest > longest[address]:
            print(f"{address:08x} {t.name}: took {t.longest} cycles; its PORT line says {longest[address]}")
            late += 1
    code, jumps, missing = what_ran(json.loads((work / "blocks.json").read_text()), [*logs.values(), *played.values()], totals)
    for address, rest in missing.items() if args.unseen else ():
        print(f"{address:08x} {totals[address].name}: {sum(length for _, length in rest)} instructions never compared:",
              " ".join(f"{block - 1:08x}>" if block & 1 else f"{block:08x}+{length}" for block, length in rest))
    print(f"{code[1]:,} of the originals' {code[0]:,} instructions ran in a comparison ({code[1] / max(code[0], 1):.1%}), and "
          f"{jumps[1]:,} of their {jumps[0]:,} conditional jumps were taken in one ({jumps[1] / max(jumps[0], 1):.1%}).")
    tried = {line.split()[2] for line in random_notes}
    alone = sum(1 for t in totals.values() if t.compared)
    unseen = [f"{a:08x}" for a, t in sorted(totals.items()) if not t.compared and f"{a:08x}" not in tried]
    wrong = sum(t.wrong for t in totals.values()) + sum(1 for line in random_notes if not line.endswith(" 0 differences"))
    print(f"{len(totals)} routines in C: {alone} compared in {sum(t.compared for t in totals.values()):,} calls, "
          f"{len(tried)} with {args.random:,} random inputs each. Differences: {wrong}. Other cycles: "
          f"{sum(t.other_time for t in totals.values())}. Unmarked writes: {unmarked}. Not compared because an interrupt "
          f"came in between: {sum(t.interrupted for t in totals.values())}. "
          f"Never compared: {' '.join(unseen) or 'none'}. ({time.time() - started:.0f} s)")
    return 1 if wrong or other_ends or unmarked or late or any(t.other_time for t in totals.values()) else 0
