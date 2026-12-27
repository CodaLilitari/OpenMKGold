# SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""HD pack inventory and PNG checks with synthetic inputs only."""
import json
from pathlib import Path
import struct
import tempfile
import unittest
import zlib

from tools import hd_recipes as hd


class RecipeTests(unittest.TestCase):
    def test_native_catalog(self):
        spec = json.loads(hd.RECIPE.read_text(encoding="utf-8"))
        hd.catalog(spec)
        spec["disc"]["images"]["count"] -= 1
        with self.assertRaisesRegex(ValueError, "images"):
            hd.catalog(spec)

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
