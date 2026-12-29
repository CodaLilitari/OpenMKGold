"""Native entry points, distribution layout and reference guardrails. No disc needed.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

from tools import native_game as build
from tools import package_native as package

sys.path.insert(0, str(build.ROOT / "tools/port"))
from diagnostic import run_player  # noqa: E402


class NativePlayer(unittest.TestCase):
    def test_enhancement_originals_resolve_without_a_recompiler(self):
        files = [path for folder in ("engine", "port") for path in (build.ROOT / folder).glob("*.c")]
        plain, unused = build.registry(files, False)
        enhanced, aliases = build.registry(files, True)
        self.assertNotIn("#define f_", unused)
        self.assertTrue("{0x8c16e76cu, mkg_start}" in plain)
        self.assertTrue("{0x8c02aa40u, mkg_cloak_header}" in enhanced)
        alias_set = set(aliases.splitlines())
        self.assertTrue("#define f_8c02aa40 mkg_material_header" in alias_set)
        self.assertFalse(" f_8c" in plain + enhanced)
        for line in plain.splitlines():
            if line.startswith("    {0x"):
                address, name = line.strip(" {},").split(", ")
                self.assertTrue(f"#define f_{address[2:-1]} {name}" in alias_set, name)

    def test_movie_display_does_not_split_headless_compatibility(self):
        class GotRevision(Exception):
            pass

        def inputs(out, headless, enhanced):
            with patch.object(build, "sdl_flags", return_value=([], [])), \
                 patch.object(build, "revision", side_effect=GotRevision) as version:
                with self.assertRaises(GotRevision):
                    build.build(out, sys.executable, headless=headless, enhanced=enhanced)
            return set(version.call_args.args[0])

        with tempfile.TemporaryDirectory() as tmp:
            for enhanced in (True, False):
                expected = inputs(tmp, False, enhanced)
                self.assertIn(build.ROOT / "native/mkg_cinema.c", expected)
                self.assertEqual(inputs(tmp, True, enhanced), expected)

    def test_duplicate_entry_is_a_build_error(self):
        with tempfile.TemporaryDirectory() as scratch:
            source = Path(scratch) / "conflict.c"
            source.write_text("PORT(8c100000, 24) {}\nGAME(8c100000, stub) {}\n")
            with self.assertRaisesRegex(ValueError, "two C functions"):
                build.registry([source], False)

    def test_package_links_work_without_a_checkout(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp).resolve()
            (root / "docs").mkdir()
            (root / "docs/play.md").write_text("# Play")
            (root / "CHANGELOG.md").touch()
            readme = root / "README.md"
            links = "[Play](docs/play.md#play) ![Fight](docs/fight.png) [Code](engine/game.c)"
            readme.write_text(links)
            package.portable_guides(root, "v1.2.0")
            text = readme.read_text()
            self.assertIn("[Play](docs/play.md#play)", text)
            self.assertIn("blob/v1.2.0/docs/fight.png", text)
            self.assertNotIn("![Fight]", text)
            readme.write_text(links)
            package.portable_guides(root, "v1.2.0-preview")
            self.assertEqual(readme.read_text(), "[Play](docs/play.md#play) Fight Code (`engine/game.c`)")

    def test_quickstart_explains_both_engines_for_each_package(self):
        buttons = ("Play Native Enhanced Port", "Play Native Classic Port",
                   "Play Enhanced Recomp", "Play Original Recomp")
        for system, full, tools in (("nt", False, "MinGW-w64 GCC"),
                                    ("nt", True, "Windows Full includes"),
                                    ("posix", False, "Python 3.10 or later and a C compiler")):
            with self.subTest(system=system, full=full):
                with patch.object(package.os, "name", system):
                    guide = package.quickstart("v1.3.0", full)
                for button in buttons:
                    self.assertIn(button, guide)
                for label in ("HD Cinematics", "Preview Intro", "Get FFmpeg", "Resume Build", "Playback"):
                    self.assertIn(label, guide)
                self.assertIn(tools, guide)
                self.assertEqual("Windows Full includes" in guide, full)

    def test_release_names_match_existing_channels(self):
        for host, machine, full, name in (("win32", "AMD64", True, "windows-x64-full"),
                                          ("win32", "AMD64", False, "windows-x64"),
                                          ("linux", "x86_64", False, "linux-x64"),
                                          ("darwin", "arm64", False, "macos-arm64")):
            with self.subTest(name), patch.object(package.sys, "platform", host), \
                    patch.object(package.platform, "machine", return_value=machine):
                self.assertEqual(package.package_name("v1.2.0", full), f"openmkgold-v1.2.0-{name}")
        with self.assertRaises(ValueError):
            package.package_name("v1.2.0/../../wrong", False)

    def test_generated_files_stay_outside_checkouts(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            (root / ".git").touch()
            with self.assertRaises(ValueError):
                build.build(root / "game", sys.executable)
            with self.assertRaises(ValueError):
                package.external(root / "package")
            self.assertFalse((root / "game").exists())


class ComparisonLimits(unittest.TestCase):
    def command(self, code):
        return [sys.executable, "-B", "-c", code]

    def test_diagnostic_captured(self):
        r = run_player(self.command("import sys;sys.stderr.write('measured');sys.exit(7)"), os.environ)
        self.assertEqual((r.returncode, r.stderr), (7, b"measured"))

    def test_excess_output_stops_only_this_test(self):
        with self.assertRaisesRegex(RuntimeError, "diagnostic bytes"):
            run_player(self.command("import sys;sys.stderr.write('a'*100000)"), os.environ, limit=1024)

    def test_stalled_case_has_a_deadline(self):
        with self.assertRaisesRegex(RuntimeError, "exceeded"):
            run_player(self.command("import time;time.sleep(15)"), os.environ, timeout=0.3)
