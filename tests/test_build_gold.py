"""Unit tests for tools/build_gold.py without requiring any disc or compiler."""

import argparse
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from tools import build_gold


class TestBuildGold(unittest.TestCase):
    def test_external_fighter_module_is_opt_in(self):
        from types import SimpleNamespace

        args = SimpleNamespace(headless=False, cc=None, gui=False, sdl=None,
                               discard_intermediates=False, jobs=1,
                               no_native_files=False, no_native_saves=False)
        cmd = build_gold.build_command(args, Path("boot"), Path("scratch"))
        self.assertNotIn("MKG_EXTRA_FIGHTER", cmd)
        args.fighter_module = Path("local fighter.c")
        extra = build_gold.build_command(args, Path("boot"), Path("scratch"))
        self.assertEqual(extra, cmd + ["--define", "MKG_EXTRA_FIGHTER", "--native",
                                       str(args.fighter_module.resolve())])

    def test_checkout_guard_blocks_repo_paths(self):
        self.assertTrue(build_gold.is_inside(build_gold.ROOT / "sub", build_gold.ROOT))
        with tempfile.TemporaryDirectory() as tmp:
            self.assertFalse(build_gold.is_inside(Path(tmp) / "dist", build_gold.ROOT))

    def test_release_stages_game_but_never_inside_a_checkout(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp).resolve() / "package"
            root.mkdir()
            with patch.object(build_gold, "ROOT", root):
                game = root / "game"
                self.assertFalse(build_gold.output_allowed(game))
                (root / "sdl3").mkdir()
                (root / "OpenMKGold").touch()
                (root / "OpenMKGold.exe").touch()
                self.assertTrue(build_gold.output_allowed(game))
                self.assertFalse(build_gold.output_allowed(root / "tools"))
                self.assertTrue(build_gold.output_allowed(root.parent / "dist"))
                (root / ".git").touch()  # worktree
                self.assertFalse(build_gold.output_allowed(game))
                (root / ".git").unlink()
                (root.parent / ".git").mkdir()
                self.assertFalse(build_gold.output_allowed(game))

    def test_bundled_mingw_compiler_respects_overrides(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(build_gold.sys, "platform", "win32"), \
                patch.dict(build_gold.os.environ, {"CC": ""}):
            sdk = Path(tmp)
            (sdk / "x86_64-w64-mingw32").mkdir()
            args = argparse.Namespace(
                sdl=sdk, cc=None, gui=True, headless=False, discard_intermediates=True,
                jobs=None, no_native_files=False, no_native_saves=False,
            )

            def compiler():
                cmd = build_gold.build_command(args, sdk / "boot", sdk / "scratch")
                return cmd[cmd.index("--cc") + 1]

            self.assertEqual(compiler(), "gcc")
            build_gold.os.environ["CC"] = "envcc"
            self.assertEqual(compiler(), "envcc")
            args.cc = "explicit"
            self.assertEqual(compiler(), "explicit")

    def test_successful_build_preserves_existing_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            kept = out / "build" / "local fighter.c"
            kept.parent.mkdir()
            kept.write_text("preserve", encoding="ascii")
            boot = out / "boot.bin"
            boot.write_bytes(b"test")
            exe = out / "kr_play"
            exe.write_bytes(b"stand-in")
            with patch.object(build_gold, "expected_us_v1006_sha256", return_value=build_gold.sha256_file(boot)), \
                    patch.object(build_gold.subprocess, "run") as run:
                run.return_value.returncode = 0
                run.return_value.stdout = f"Built: {exe}\n"
                run.return_value.stderr = ""
                self.assertEqual(build_gold.main(["--out", tmp, "--boot", str(boot)]), 0)
                command = run.call_args.args[0]
                scratch = Path(command[command.index("--scratch") + 1])
                self.assertFalse(scratch.exists())
            self.assertEqual(kept.read_text(encoding="ascii"), "preserve")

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
            self.assertTrue((out / "controls-2pads.txt").is_file())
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
