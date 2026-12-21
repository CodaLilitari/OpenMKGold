"""Disc-free importer checks. Set MKG_SKULL_TEST_DAT and MKG_SKULL_TEST_DISC for integration."""
import os
from pathlib import Path
import tempfile
import unittest

from tools import import_skull as skull
from tools import skull_pc


class TestSkull(unittest.TestCase):
    def test_bad_source_archive(self):
        with tempfile.TemporaryDirectory() as tmp:
            dat = Path(tmp) / "FILESYS.DAT"
            dat.write_bytes(b"not an MK4 archive")
            with self.assertRaisesRegex(ValueError, "unmodified"):
                skull_pc.load_skull(dat)
            self.assertEqual(dat.read_bytes(), b"not an MK4 archive")

    def test_bad_disc(self):
        with self.assertRaisesRegex(ValueError, "NIGHTS"):
            skull.convert(b"", b"", [], [])

    def test_malformed_run(self):
        with self.assertRaisesRegex(ValueError, "invalid run"):
            skull_pc._page(b"\x00\x80\x00")

    def test_no_output_in_repo(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / ".git").mkdir()
            with self.assertRaisesRegex(ValueError, "outside"):
                skull.import_skull(root / "FILESYS.DAT", root / "game")

    def test_reference_import(self):
        dat = os.getenv("MKG_SKULL_TEST_DAT")
        disc = os.getenv("MKG_SKULL_TEST_DISC")
        if not dat or not disc:
            self.skipTest("optional reference game files")
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "disc.txt").write_text(disc, encoding="utf-8")
            path = skull.import_skull(dat, root)
            self.assertEqual(path.stat().st_size, 568256)
            self.assertEqual(skull.import_skull(dat, root), path)
            path.write_bytes(b"unrelated file")
            with self.assertRaises(FileExistsError):
                skull.import_skull(dat, root)
            self.assertEqual(path.read_bytes(), b"unrelated file")
