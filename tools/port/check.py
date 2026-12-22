"""Run the reference cases with every routine that is in C checked against the recompiled one, call by call.

Needs Linux and a C compiler. The first build takes several minutes; after that only what changed is compiled. The work
folder must be outside the checkout: it holds code made from the game."""

import argparse
import collections
from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys
import time

from program import ADDRESS_OF, BASE, ROOT, Program
from registers import Registers
import table

sys.path.insert(0, str(ROOT / "tools"))
import check_startup  # noqa: E402

HERE = Path(__file__).resolve().parent
KATANA = ROOT / "katana-recomp"
LIBRARIES = {"files": "mkg_files.c", "backup": "mkg_backup.c", "pad": "mkg_pad.c"}
NUMBERS = {"vectors.c"}                      # routines here only take numbers, so random ones will do
ANGLES = {0x8C08EF80, 0x8C08F000}
# Routines the cases hardly call are tried on objects of the running game. What each is given in AR0, AR1, AR2, AR6, R0,
# R1 and the SH-4's r4: o an object, p a part of it, m its model, M the part's motion, t its table of parts, a its
# animation, z its frame, k its kind, n a small number, l the world's list, c a colour, v numbers, r a routine.
ON_OBJECTS = {
    0x8C065C20: ".......", 0x8C065C60: "......c", 0x8C065CE0: "....n.c", 0x8C065D80: "......o", 0x8C065E60: "..vo...",
    0x8C065EC0: "o......", 0x8C065F00: "......r", 0x8C066220: ".......", 0x8C066440: ".......", 0x8C066B20: "o......",
    0x8C066C60: "o......", 0x8C066D40: "p..onk.", 0x8C066DC0: "pl.....", 0x8C066DE0: "pp.....", 0x8C066E80: "p..onk.",
    0x8C066F00: "p..onk.", 0x8C067040: "p..onk.", 0x8C067220: "p..onk.", 0x8C0672A0: "p..onk.", 0x8C067CC0: "o..onk.",
    0x8C067AE0: "o......", 0x8C067E20: "....k..", 0x8C067EA0: "o..onk.", 0x8C067F00: "....k..", 0x8C068300: ".m.o...", 0x8C068B20: "o......",
    0x8C068C00: "pv.....", 0x8C068CC0: "pv.....", 0x8C068EC0: "o..o...", 0x8C069800: ".a.oz..", 0x8C069960: "...o...",
    0x8C069A00: "v..o...", 0x8C069B60: "p....n.", 0x8C069BE0: "pl.o...", 0x8C069C80: "p..o...", 0x8C069D00: "pt.....",
    0x8C069DA0: "o..onk.", 0x8C06A140: "o..onk.", 0x8C06A180: "...o...", 0x8C06A280: "o..onk.", 0x8C06A3E0: "...on..",
    0x8C06A500: "...o...", 0x8C06A520: "o..onk.", 0x8C06A5C0: ".M.....", 0x8C06AB60: "o......", 0x8C06ABA0: "o......", 0x8C06ABE0: ".......",
    0x8C06AC20: ".......", 0x8C06AC60: ".......", 0x8C06ACA0: ".......", 0x8C06ACE0: ".......", 0x8C150DA0: ".......",
    0x8C150E80: "....n..", 0x8C150FE0: "p...n..",
}


def write_if_changed(path, text):
    if not path.is_file() or path.read_text(encoding="utf-8") != text:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")


def generate(program, boot, work):
    """the recompiled game with every routine of its own going through check_enter"""
    tables = work / "every-routine.csv"
    write_if_changed(tables, "address,function\n" + "".join(f"{a:08x},check_{a:08x}\n" for a in program.game))
    out, done = work / "generated", work / "generated.key"
    parts = [tables] + [ROOT / "native" / f"{n}-us-v1.006.csv" for n in LIBRARIES]
    parts += sorted((KATANA / "recomp").rglob("*.py"))
    key = hashlib.sha256(b"".join(p.read_bytes() for p in parts)).hexdigest()
    if out.is_dir() and done.is_file() and done.read_text() == key:
        return out
    command = [sys.executable, "-B", KATANA / "tools/recompile.py", boot, "--out", out, "--base", hex(BASE)]
    for p in parts[:4]:
        command += ["--overrides", p]
    subprocess.run(command, check=True)
    done.write_text(key)
    return out


def wrappers(program, registers, work):
    """the C file with one wrapper and one line of the table for each routine"""
    ported = {address: name for address, _, name in table.ported()}
    lines = ['#include "check.h"']
    rows = []
    for i, a in enumerate(program.game):
        lines.append(f"void f_{a:08x}(kr_ctx *c); void check_{a:08x}(kr_ctx *c) {{ check_enter(c, &check_table[{i}]); }}")
        ours, keep, returns, given = "0", [0] * 4, 0, None
        if a in ported:
            lines.append(f"void port_{a:08x}(kr_ctx *c);")
            ours = f"port_{a:08x}"
            for name in registers.may_keep(a):
                word = (ADDRESS_OF[name] & 0xFFF) // 4
                keep[word // 32] |= 1 << word % 32
            returns = bool(registers.readers(a, "r0")) | bool(registers.readers(a, "fr0")) << 1
            given = "angles" if a in ANGLES else "numbers" if ported[a] in NUMBERS else ON_OBJECTS.get(a)
        words = ", ".join(f"0x{k:x}u" for k in keep)
        rows.append(f'    {{0x{a:08x}u, "{ported.get(a, "")}", f_{a:08x}, {ours}, {{{words}}}, {int(returns)}, '
                    + (f'"{given}"' if given else "0") + ", 0, 0, 0, 0, 0, 0, 0},")
    path = work / "wrappers.c"
    write_if_changed(path, "\n".join(lines) + "\ncheck_routine check_table[] = {\n" + "\n".join(rows) +
                     f"\n}};\nconst uint32_t check_count = {len(rows)};\n")
    return path


def compile_all(cc, generated, wrapper, work):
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
    jobs = [(p, quiet, runtime) for p in sorted(generated.glob("*.c")) + [chd / "unity.c"]]
    jobs += [(p, strict, runtime) for folder in ("src", "lib") for p in sorted((KATANA / "runtime" / folder).glob("*.c"))]
    jobs += [(ROOT / "native" / name, strict, runtime) for name in LIBRARIES.values()]
    jobs += [(p, strict, ours) for p in table.sources() + [HERE / "check.c"]] + [(wrapper, quiet, ours)]

    def one(job):
        source, flags, needs = job
        key = hashlib.sha256(source.read_bytes() + needs + " ".join([cc, *common, *flags]).encode())
        made = objects / f"{source.stem}-{key.hexdigest()[:20]}.o"
        if not made.is_file():
            subprocess.run([cc, *common, *flags, "-c", source, "-o", f"{made}.part"], check=True)
            os.replace(f"{made}.part", made)
        return made

    with ThreadPoolExecutor(os.cpu_count() or 1) as pool:
        made = list(pool.map(one, jobs))
    runner = work / "port_check"
    subprocess.run([cc, "-o", runner, *made, "-Wl,--wrap=_Exit", "-lm", "-lpthread", "-ldl"], check=True)
    return runner


Total = collections.namedtuple("Total", "name calls compared interrupted wrong other_time longest")


def run_cases(runner, boot, tracks, cases, settings):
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
        if "KR_LIBFLAC" in os.environ:
            env["KR_LIBFLAC"] = os.environ["KR_LIBFLAC"]
        if script:
            env["KR_MAPLE_SCRIPT"] = script
        result = subprocess.run([str(runner), str(boot), hex(BASE)], capture_output=True, env=env)
        log = result.stderr.decode("utf-8", "replace")
        if result.returncode:
            raise RuntimeError(f"{case}: the runner exited {result.returncode}\n{log[-2000:]}")
        kept.with_suffix(".part").write_text(log, encoding="utf-8")
        os.replace(kept.with_suffix(".part"), kept)
        return case, log

    with ThreadPoolExecutor(os.cpu_count() or 1) as pool:
        return dict(pool.map(one, cases))


def add_up(logs):
    totals, notes, unmarked = {}, [], 0
    for log in logs.values():
        for line in log.splitlines():
            m = re.match(r"port check total: (\w{8}) (\S+) (\d+) (\d+) (\d+) (\d+) (\d+) (\d+)$", line)
            if m:
                address, now = int(m.group(1), 16), Total(m.group(2), *map(int, m.groups()[2:]))
                old = totals.get(address, Total(now.name, 0, 0, 0, 0, 0, 0))
                totals[address] = Total(now.name, *(x + y for x, y in zip(old[1:6], now[1:6])), max(old.longest, now.longest))
            elif line.startswith("port check unmarked:"):
                unmarked += int(line.split()[-1])
            elif line.startswith("port check:"):
                notes.append(line)
    return totals, notes, unmarked


def main(command, argv):
    parser = argparse.ArgumentParser(prog="tools/port check", description=__doc__)
    parser.add_argument("boot", type=Path, help="1ST_READ.BIN of the US V1.006 disc")
    parser.add_argument("tracks", type=Path, help="the disc: its .gdi, .chd or folder of tracks")
    parser.add_argument("--work", type=Path, required=True, help="folder outside the checkout for the build")
    parser.add_argument("--cases", default=",".join(check_startup.CASES), help="which reference cases to run")
    parser.add_argument("--only", default="", help="addresses with commas: check just these routines")
    parser.add_argument("--random", type=int, default=20000, help="calls with random input for each routine that takes numbers")
    parser.add_argument("--probe", type=int, default=100, help="frames between calls on the running game's objects (0: none)")
    parser.add_argument("--cc", default=os.environ.get("CC", "cc"))
    args = parser.parse_args(argv)
    work = args.work.resolve()
    if work == ROOT or ROOT in work.parents:
        parser.error("choose --work outside the checkout")
    work.mkdir(parents=True, exist_ok=True)
    started = time.time()
    program = Program(args.boot, work)
    generated = generate(program, args.boot, work)
    runner = compile_all(args.cc, generated, wrappers(program, Registers(program, work), work), work)
    print(f"Built {runner} in {time.time() - started:.0f} s", flush=True)

    cases = [c for c in args.cases.split(",") if c]
    settings = {"PORT_CHECK": "check", "PORT_CHECK_ONLY": args.only}
    logs = run_cases(runner, args.boot, args.tracks, cases[:1], {**settings, "PORT_CHECK_RANDOM": str(args.random)}) \
        if args.random else {}
    random_notes = [line for line in add_up(logs)[1] if "random input" in line]
    totals, notes, unmarked = {}, [line for line in add_up(logs)[1] if "random input" not in line], 0
    chosen = args.only
    for turn in range(8):
        found, more, lost = add_up(run_cases(runner, args.boot, args.tracks, cases, {
            **settings, "PORT_CHECK_ONLY": chosen, "PORT_CHECK_PROBE": str(args.probe if not turn else 0)}))
        notes += more
        unmarked += lost
        for address, now in found.items():
            old = totals.get(address, Total(now.name, 0, 0, 0, 0, 0, 0))
            totals[address] = Total(now.name, max(old.calls, now.calls), *(x + y for x, y in zip(old[2:6], now[2:6])),
                                    max(old.longest, now.longest))
        # A routine that is only called from inside others was never compared by itself: do those alone.
        inside = ",".join(f"{a:08x}" for a, t in sorted(totals.items()) if t.calls and not t.compared)
        print(f"Pass {turn + 1}: {sum(t.compared for t in found.values()):,} calls compared, "
              f"{sum(t.wrong for t in found.values())} differences", flush=True)
        if not inside or inside == chosen:
            break
        chosen = inside

    for line in notes[:40]:
        print(line)
    longest = {address: cycles for address, cycles, _ in table.ported()}
    for address, t in sorted(totals.items()):
        if t.wrong or t.other_time:
            print(f"{address:08x} {t.name}: {t.compared} calls compared, {t.wrong} differences, {t.other_time} took other cycles")
        if t.longest > longest[address]:
            print(f"{address:08x} {t.name}: took {t.longest} cycles; its PORT line says {longest[address]}")
    tried = {line.split()[2] for line in random_notes}
    alone = sum(1 for t in totals.values() if t.compared)
    unseen = [f"{a:08x}" for a, t in sorted(totals.items()) if not t.compared and f"{a:08x}" not in tried]
    wrong = sum(t.wrong for t in totals.values()) + sum(1 for line in random_notes if not line.endswith(" 0 differences"))
    print(f"{len(totals)} routines in C: {alone} compared in {sum(t.compared for t in totals.values()):,} calls, "
          f"{len(tried)} with {args.random:,} random inputs each. Differences: {wrong}. Other cycles: "
          f"{sum(t.other_time for t in totals.values())}. Unmarked writes: {unmarked}. Not compared because an interrupt "
          f"came in between: {sum(t.interrupted for t in totals.values())}. "
          f"Never compared: {' '.join(unseen) or 'none'}. ({time.time() - started:.0f} s)")
    return 1 if wrong or unmarked or any(t.other_time for t in totals.values()) else 0
