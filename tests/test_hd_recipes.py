# SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""HD pack inventory and PNG checks with synthetic inputs only."""
from hashlib import sha256
import json
from pathlib import Path
import struct
import tempfile
import unittest
import zlib

from tools import hd_recipes as hd, zone_art


class RecipeTests(unittest.TestCase):
    def test_native_catalog(self):
        spec = json.loads(hd.RECIPE.read_text(encoding="utf-8"))
        hd.catalog(spec)
        spec["disc"]["images"]["count"] -= 1
        with self.assertRaisesRegex(ValueError, "images"):
            hd.catalog(spec)

    def test_crossing_sheet_and_draw_page(self):
        recipe = json.loads(hd.RECIPE.read_bytes())
        art = recipe["textures"]
        self.assertEqual((art["count"], art["fourfold"]["count"]), (165, 52))
        data = zone_art.MASTER.read_bytes()
        page = zone_art.draw_page(data)
        self.assertEqual(len(page), 512 * 512 * 2)
        self.assertEqual(sha256(page).hexdigest(),
                         "4525db0b14e20158fe5cca59fae0d63dbb9993d3c90c51b50f97294ac69937b6")
        with self.assertRaises(ValueError):
            zone_art.draw_page(data[:-1])
        with tempfile.TemporaryDirectory() as tmp:
            f = Path(tmp) / art["master"]["key"]
            f.write_bytes(data)
            self.assertEqual(hd.check_png(f, art["scale"], art["master"]), 4)
            with self.assertRaisesRegex(ValueError, "header"):
                hd.check_png(f, art["scale"])  # no other page may be indexed
            f.write_bytes(data[:-1])
            with self.assertRaisesRegex(ValueError, "crossing"):
                hd.check_png(f, art["scale"], art["master"])

    def test_twice_original_size_and_crc(self):
        def chunk(kind, raw):
            return (struct.pack(">I", len(raw)) + kind + raw +
                    struct.pack(">I", zlib.crc32(kind + raw)))

        header = chunk(b"IHDR", struct.pack(">IIBBBBB", 4, 2, 8, 6, 0, 0, 0))
        data = chunk(b"IDAT", zlib.compress(bytes(34)))
        png = b"\x89PNG\r\n\x1a\n" + header + data + chunk(b"IEND", b"")
        with tempfile.TemporaryDirectory() as tmp:
            file = Path(tmp) / "2x1-0123456789abcdef.png"
            file.write_bytes(png)
            self.assertEqual(hd.check_png(file, [2, 4]), 2)
            hd.check_png(file, 2)
            with self.assertRaisesRegex(ValueError, "dimensions"):
                hd.check_png(file, 1)
            for damaged in (png[:-1], png + b"?", png[:43] + bytes(3) + png[46:], b"short"):
                file.write_bytes(damaged)
                with self.assertRaises(ValueError):
                    hd.check_png(file, 2)

    def test_reference_includes_payloads_names_and_marker_in_portable_order(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "sounds").mkdir()
            clip = root / "sounds/key.wav"
            stamp = root / "complete.txt"
            stamp.write_bytes(b"ready")
            clip.write_bytes(b"audio" * 60000)
            manifest = (hd.sha256(b"ready").hexdigest() + "  complete.txt\n" +
                        hd.sha256(b"audio" * 60000).hexdigest() + "  sounds/key.wav\n")
            digest = hd.sha256(manifest.encode("ascii")).hexdigest()
            hd.check_reference(root, [clip, stamp], digest)
            with self.assertRaisesRegex(ValueError, "reference build"):
                hd.check_reference(root, [clip], digest)
            # A content change of the same length passes a size-only check.
            clip.write_bytes(b"audio" * 59999 + b"audi0")
            with self.assertRaisesRegex(ValueError, "reference build"):
                hd.check_reference(root, [stamp, clip], digest)

    def test_incomplete_pack_never_passes(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "complete.txt").write_bytes(hd.STAMP)
            spec = json.loads(hd.RECIPE.read_text(encoding="utf-8"))
            with self.assertRaisesRegex(ValueError, "filenames"):
                hd.check_pack(None, root, spec)


if __name__ == "__main__":
    unittest.main()
