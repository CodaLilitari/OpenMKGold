"""Which routines are C: the recompiler's replacement table, and how much of the game that is."""

import argparse
import csv
import hashlib
import io
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
TABLE = ROOT / "native" / "port-us-v1.006.csv"
REVISION = ROOT / "port" / "mkg_port_revision.h"
MAP = ROOT / "symbols" / "mkg_us_v1.006-routines.csv"
LINE = re.compile(r"^PORT\(([0-9a-f]{8}), (\d+)\)", re.M)
GAME = (0x8C05D6A0, 0x8C16E76C)             # Eurocom's own code


def sources():
    return sorted((ROOT / "port").glob("*.c"))


def ported():
    """[(address, longest, file)] of every PORT(...) line"""
    rows = []
    for path in sources():
        text = path.read_text(encoding="utf-8")
        if text.count("\nPORT(") != len(LINE.findall(text)):
            raise ValueError(f"{path.name}: a PORT line is not PORT(8c123456, 24): eight lower-case digits, then cycles")
        rows += [(int(address, 16), int(longest), path.name) for address, longest in LINE.findall(text)]
    seen = {}
    for address, _, name in rows:
        if address in seen:
            raise ValueError(f"{address:08x} is in {seen[address]} and in {name}")
        if not GAME[0] <= address < GAME[1]:
            raise ValueError(f"{address:08x} in {name} is outside the game's code")
        seen[address] = name
    return sorted(rows)


def others():
    """{address: table} for every address another replacement table already claims"""
    claimed = {}
    for path in sorted((ROOT / "native").glob("*-us-v1.006.csv")):
        if path == TABLE or "check" in path.name:
            continue
        with path.open(encoding="utf-8") as f:
            for row in csv.DictReader(f):
                claimed[int(row["address"], 16)] = path.name
    return claimed


def table_text():
    claimed = others()
    out = io.StringIO()
    out.write("address,function\n")
    for address, _, name in ported():
        # The combined reference build still gives the hook first refusal. In a
        # standalone build that hook calls the C body instead of a generated original.
        if claimed.get(address) == "enhancements-us-v1.006.csv":
            continue
        if address in claimed:
            raise ValueError(f"{address:08x} in {name} is already replaced by {claimed[address]}")
        out.write(f"{address:08x},port_{address:08x}\n")
    return out.getvalue()


def revision_text():
    """The two sides of an online game compare their whole memory, and a routine in C leaves other values behind in
    registers nobody reads. So a room takes only players whose port is the same."""
    digest = hashlib.sha256()
    for path in sources() + sorted(p for p in (ROOT / "port").glob("*.h") if p != REVISION):
        digest.update(path.name.encode() + b"\0" + path.read_bytes().replace(b"\r\n", b"\n") + b"\0")
    return ("/* Which port this is, for online play: written by `python3 -B tools/port table`. */\n"
            f"#define MKG_PORT_REVISION 0x{digest.hexdigest()[:8]}u\n")


def routines():
    """{address: row} of the map of the game's routines"""
    with MAP.open(encoding="utf-8") as f:
        return {int(row["address"], 16): row for row in csv.DictReader(line for line in f if not line.startswith("#"))}


def coverage():
    known = routines()
    sizes = {address: int(row["size"]) for address, row in known.items()}
    done = {address for address, _, _ in ported()}
    missing = done - set(sizes)
    if missing:
        raise ValueError("not in the map: " + " ".join(f"{a:08x}" for a in sorted(missing)))
    twins = {address for address, row in known.items() if row["pc"] or row["arcade"]}
    return {
        "routines": len(sizes), "bytes": sum(sizes.values()),
        "done": len(done), "done_bytes": sum(sizes[a] for a in done),
        "twins": len(twins), "twins_bytes": sum(sizes[a] for a in twins),
        "named": sum(1 for row in known.values() if row["name"]),
    }


def main(command, argv):
    parser = argparse.ArgumentParser(prog=f"tools/port {command}", description=__doc__)
    if command == "table":
        parser.add_argument("--check", action="store_true", help="only say whether the table is up to date")
    args = parser.parse_args(argv)
    if command == "table":
        texts = {TABLE: table_text(), REVISION: revision_text()}
        if args.check:
            old = [path.name for path, text in texts.items()
                   if not path.is_file() or path.read_text(encoding="utf-8") != text]
            print(f"out of date: {', '.join(old)}; run python3 -B tools/port table" if old else "up to date")
            return 1 if old else 0
        for path, text in texts.items():
            path.write_text(text, encoding="utf-8", newline="\n")
        print(f"{TABLE.relative_to(ROOT)}: {texts[TABLE].count(chr(10)) - 1} routines")
        return 0
    c = coverage()
    print(f"In C:           {c['done']:5} of {c['routines']} routines, {c['done_bytes']:7,} of {c['bytes']:,} bytes "
          f"({c['done_bytes'] / c['bytes']:.2%})")
    print(f"With a twin:    {c['twins']:5} routines, {c['twins_bytes']:7,} bytes ({c['twins_bytes'] / c['bytes']:.1%})")
    print(f"With a name:    {c['named']:5} routines")
    by_file = {}
    known = routines()
    for address, _, name in ported():
        n, size = by_file.get(name, (0, 0))
        by_file[name] = (n + 1, size + int(known[address]["size"]))
    for name, (n, size) in sorted(by_file.items()):
        print(f"  port/{name:<12} {n:4} routines {size:7,} bytes")
    return 0
