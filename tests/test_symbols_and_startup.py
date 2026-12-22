"""Unit tests for symbols/mkg_us_v1.006.csv, native override CSVs, and check_startup.py."""

import csv
from pathlib import Path
import unittest

from tools import check_startup

ROOT = Path(__file__).resolve().parents[1]


class TestSymbolsAndOverrides(unittest.TestCase):
    def test_symbol_map_well_formed_sorted_unique(self):
        path = ROOT / "symbols" / "mkg_us_v1.006.csv"
        addrs = []
        names = set()
        with path.open(encoding="utf-8") as f:
            rows = [ln for ln in f if not ln.startswith("#") and ln.strip()]
        reader = csv.DictReader(rows)
        for row in reader:
            addr = int(row["address"], 16)
            self.assertGreaterEqual(addr, 0x8C010000)
            self.assertLess(addr, 0x8C620000)
            self.assertNotIn(row["name"], names, f"duplicate symbol name {row['name']}")
            names.add(row["name"])
            addrs.append(addr)
        self.assertGreaterEqual(len(addrs), 250)
        self.assertEqual(addrs, sorted(addrs), "symbol map must be sorted by ascending address")
        self.assertEqual(len(addrs), len(set(addrs)), "duplicate symbol addresses")

    def test_native_override_csvs_valid(self):
        for rel in (
            "native/files-us-v1.006.csv",
            "native/files-check-us-v1.006.csv",
            "native/backup-us-v1.006.csv",
            "native/pad-us-v1.006.csv",
            "native/port-us-v1.006.csv",
        ):
            path = ROOT / rel
            self.assertTrue(path.is_file(), f"missing {rel}")
            with path.open(encoding="utf-8") as f:
                reader = csv.DictReader(f)
                addrs = []
                for row in reader:
                    addr = int(row["address"], 16)
                    self.assertGreaterEqual(addr, 0x8C010000)
                    self.assertTrue(row["function"].strip())
                    addrs.append(addr)
                self.assertEqual(len(addrs), len(set(addrs)), f"duplicate override in {rel}")

    def test_check_startup_cases_and_presses(self):
        self.assertGreaterEqual(len(check_startup.CASES), 7)
        script = "2200:0008,B5300:0004"
        log = (
            "katana-recomp: Maple frame 2200 sampled script entry 1 (0x0008)\n"
            "katana-recomp: Maple frame 5300 sampled script entry 2 (0x0004) on port B\n"
        )
        got = check_startup.presses(script, log)
        self.assertEqual(got, [("2200", "1", "0008", "A"), ("5300", "2", "0004", "B")])


if __name__ == "__main__":
    unittest.main()
