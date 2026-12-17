"""Unit tests for tools/build_gold.py without requiring any disc or compiler."""

from pathlib import Path
import tempfile
import unittest

from tools import build_gold


class TestBuildGold(unittest.TestCase):
    def test_checkout_guard_blocks_repo_paths(self):
        self.assertTrue(build_gold.is_inside(build_gold.ROOT / "sub", build_gold.ROOT))
        with tempfile.TemporaryDirectory() as tmp:
            self.assertFalse(build_gold.is_inside(Path(tmp) / "dist", build_gold.ROOT))

    def test_expected_sha256_loaded(self):
        sha = build_gold.expected_us_v1006_sha256()
        self.assertEqual(len(sha), 64)
        self.assertEqual(sha, "0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a")

    def test_write_player_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "dist"
            out.mkdir()
            fake_disc = Path(tmp) / "mkg.chd"
            fake_disc.write_bytes(b"")
            build_gold.write_player_files(out, fake_disc, scale=3, msaa=4, wide=True)
            self.assertTrue((out / "controls.txt").is_file())
            self.assertTrue((out / "controls-2p.txt").is_file())
            self.assertTrue((out / "saves").is_dir())
            self.assertTrue((out / "states").is_dir())
            opts = (out / "options.txt").read_text(encoding="utf-8")
            self.assertIn("--scale 3", opts)
            self.assertIn("--msaa 4", opts)
            self.assertIn("--wide", opts)
            self.assertIn("--bindings controls.txt", opts)
            self.assertIn("--memory saves", opts)
            self.assertEqual((out / "disc.txt").read_text(encoding="utf-8").strip(), str(fake_disc.resolve()))

    def test_find_built_binary(self):
        p = build_gold.find_built_binary("Compiling...\nBuilt: /tmp/foo/kr_play\n", headless=False)
        self.assertEqual(p, Path("/tmp/foo/kr_play"))


if __name__ == "__main__":
    unittest.main()
