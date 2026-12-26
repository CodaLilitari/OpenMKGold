"""Unit tests for tools/build_gold.py without requiring any disc or compiler."""

import argparse
from contextlib import redirect_stderr, redirect_stdout
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

from tools import build_gold


class TestBuildGold(unittest.TestCase):
    def check_tools(self, *options):
        out = io.StringIO()
        with redirect_stdout(out), redirect_stderr(out):
            code = build_gold.main(["--check-tools", *options])
        return code, out.getvalue()

    def test_check_tools_without_disc_or_output(self):
        for platform, cc, target in (("win32", "gcc", "x86_64-w64-mingw32"),
                                     ("linux", "cc", "x86_64-linux-gnu"),
                                     ("darwin", "cc", "arm64-apple-darwin24.0.0")):
            with (self.subTest(platform=platform), patch.object(sys, "platform", platform),
                  patch.dict(os.environ, {"CC": ""}), patch.object(build_gold.shutil, "which") as which,
                  patch.object(build_gold.subprocess, "run") as run):
                which.return_value = sys.executable
                run.side_effect = [subprocess.CompletedProcess([], 0, target + "\n"),
                                   subprocess.CompletedProcess([], 0)]
                code, output = self.check_tools()
                self.assertEqual(code, 0, output)
                which.assert_called_once_with(cc)
                self.assertIn(sys.executable, output)
                self.assertIn(target, output)
                self.assertIn("-std=c11", run.call_args.args[0])
                self.assertIn("-fsyntax-only", run.call_args.args[0])

    def test_windows_full_prefers_packaged_compiler_and_checks_linker(self):
        with (tempfile.TemporaryDirectory() as tmp, patch.object(sys, "platform", "win32"),
              patch.object(build_gold, "ROOT", Path(tmp)),
              patch.dict(os.environ, {"CC": "wrong-gcc"}),
              patch.object(build_gold.shutil, "which") as which,
              patch.object(build_gold.subprocess, "run") as run):
            root = Path(tmp)
            (root / "WINDOWS_FULL.txt").touch()
            compiler = root / "toolchain" / "bin" / "clang.exe"
            which.return_value = str(compiler)
            run.side_effect = [subprocess.CompletedProcess([], 0, "x86_64-w64-windows-gnu"),
                               subprocess.CompletedProcess([], 0)]
            code, output = self.check_tools()
            self.assertEqual(code, 0, output)
            which.assert_called_once_with(str(compiler))
            self.assertIn("-o", run.call_args.args[0])
            self.assertIn("int main(void)", run.call_args.kwargs["input"])
            self.assertIn("windows.h", run.call_args.kwargs["input"])
            args = argparse.Namespace(sdl=None, cc=None, gui=True, headless=False, jobs=None,
                                      no_native_files=False, no_native_saves=False,
                                      discard_intermediates=True)
            cmd = build_gold.build_command(args, root / "boot", root / "scratch")
            self.assertIn("NO_OLDNAMES", cmd)
            self.assertEqual(cmd[cmd.index("--cc") + 1], str(compiler))
            args.cc = "custom-gcc"
            self.assertEqual(build_gold.compiler_name(args), "custom-gcc")

    def test_incomplete_windows_full_fails_before_reading_disc(self):
        with (tempfile.TemporaryDirectory() as tmp, patch.object(sys, "platform", "win32"),
              patch.object(build_gold, "ROOT", Path(tmp)),
              patch.object(build_gold.shutil, "which", return_value=None),
              patch.object(build_gold, "extract_boot") as extract):
            (Path(tmp) / "WINDOWS_FULL.txt").touch()
            code, output = self.check_tools()
            self.assertEqual(code, 2)
            self.assertIn("Extract the complete Windows full ZIP", output)
            extract.assert_not_called()

    def test_wrong_windows_compiler_stops_before_extraction(self):
        with (tempfile.TemporaryDirectory() as tmp, patch.object(sys, "platform", "win32"),
              patch.object(build_gold.shutil, "which", return_value=sys.executable),
              patch.object(build_gold.subprocess, "run") as run,
              patch.object(build_gold, "extract_boot") as extract):
            out, disc = Path(tmp) / "game", Path(tmp) / "disc.chd"
            disc.touch()
            for target in ("i386-mingw32", "x86_64-pc-windows-msvc", "x86_64-linux-gnu"):
                run.return_value = subprocess.CompletedProcess([], 0, target)
                error = io.StringIO()
                with self.subTest(target=target), redirect_stderr(error), redirect_stdout(error):
                    self.assertEqual(build_gold.main([str(disc), "--out", str(out), "--gui"]), 2)
                    self.assertIn("x64 MinGW-w64 GCC", error.getvalue())
                    self.assertIn(target, error.getvalue())
            extract.assert_not_called()
            self.assertFalse(out.exists())

    def test_missing_or_broken_compiler(self):
        with patch.object(build_gold.shutil, "which", return_value=None):
            code, output = self.check_tools("--cc", "missing-compiler")
            self.assertEqual(code, 2)
            self.assertIn("missing-compiler", output)
        with (patch.object(sys, "platform", "linux"),
              patch.object(build_gold.shutil, "which", return_value=sys.executable),
              patch.object(build_gold.subprocess, "run") as run):
            run.side_effect = [subprocess.CompletedProcess([], 0, "x86_64-linux-gnu"),
                               subprocess.CompletedProcess([], 1, "compiler output", "missing cc1")]
            code, output = self.check_tools()
            self.assertEqual(code, 2)
            self.assertIn("compiler output", output)
            self.assertIn("missing cc1", output)
            for exc in (OSError("cannot start"), subprocess.TimeoutExpired("cc", 5)):
                run.side_effect = exc
                self.assertEqual(self.check_tools()[0], 2)

    def test_smaller_upgrade_uses_destination_runtime_for_katana(self):
        with tempfile.TemporaryDirectory() as tmp:
            old, new = Path(tmp) / "old", Path(tmp) / "new"
            for root in (old, new):
                (root / "python").mkdir(parents=True)
                (root / "python/python.exe").touch()
                (root / "katana-recomp/tools").mkdir(parents=True)
                (root / "katana-recomp/tools/headless.py").touch()
            with (patch.object(build_gold, "ROOT", new),
                  patch.object(sys, "platform", "win32"),
                  patch.object(sys, "executable", str(old / "python/python.exe")),
                  patch.object(sys, "flags", argparse.Namespace(isolated=1))):
                self.assertEqual(build_gold.tool_python(), str(new / "python/python.exe"))
                sys.flags.isolated = 0
                self.assertEqual(build_gold.tool_python(), sys.executable)

    def test_extractor_uses_current_python(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(build_gold.subprocess, "run") as run:
            run.side_effect = lambda cmd, **kw: (Path(tmp) / "1ST_READ.BIN").touch()
            build_gold.extract_boot(Path("test.chd"), Path(tmp))
            self.assertEqual(run.call_args.args[0][:2], [sys.executable, "-B"])

    def test_check_tools_does_not_relax_normal_build_requirements(self):
        with patch.object(build_gold, "check_compiler") as check:
            for argv in (["game.chd"], ["--out", "dist"]):
                with self.subTest(argv=argv), redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                    build_gold.main(argv)
            check.assert_not_called()

    def test_cross_compiler_defaults_and_source_build_with_clang(self):
        args = argparse.Namespace(windows=True, gui=False, headless=False, sdl=None, cc=None)
        with patch.object(sys, "platform", "linux"), patch.dict(os.environ, {"CC": "host-cc"}):
            self.assertEqual(build_gold.compiler_name(args), "x86_64-w64-mingw32-gcc")
            args.cc = "other-mingw"
            self.assertEqual(build_gold.compiler_name(args), "other-mingw")
        with (tempfile.TemporaryDirectory() as tmp, patch.object(sys, "platform", "win32"),
              patch.dict(os.environ, {"CC": ""})):
            args.windows, args.cc, args.sdl = False, None, Path(tmp)
            self.assertEqual(build_gold.compiler_name(args), "clang")

    def test_full_compiler_error_is_forwarded_in_order(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            boot = folder / "boot.bin"
            boot.write_bytes(b"synthetic boot")
            (folder / "tools").mkdir()
            (folder / "tools/play.py").write_text(
                "import sys\nprint('first diagnostic', file=sys.stderr, flush=True)\n"
                "print('x' * 4096, flush=True)\nsys.exit('build failed')\n", encoding="ascii")
            log = io.StringIO()
            with (patch.object(build_gold, "KATANA", folder),
                  patch.object(build_gold, "check_compiler", return_value="stub"),
                  patch.object(build_gold, "expected_us_v1006_sha256", return_value=build_gold.sha256_file(boot)),
                  redirect_stderr(log), redirect_stdout(log)):
                self.assertEqual(build_gold.main(["--out", str(folder / "out"), "--boot", str(boot)]), 1)
            self.assertIn("first diagnostic\n" + "x" * 4096 + "\nbuild failed\n", log.getvalue())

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

    def test_the_port_is_built_in_unless_left_out(self):
        from types import SimpleNamespace

        args = SimpleNamespace(headless=False, cc=None, gui=False, sdl=None,
                               discard_intermediates=False, jobs=1,
                               no_native_files=False, no_native_saves=False)
        cmd = build_gold.build_command(args, Path("boot"), Path("scratch"))
        sources = sorted(str(p) for p in (build_gold.ROOT / "port").glob("*.c"))
        self.assertGreater(len(sources), 4)
        self.assertIn(str(build_gold.PORT_CSV), cmd)
        self.assertEqual([c for c in cmd if c in sources], sources)
        self.assertNotIn("MKG_NO_PORT", cmd)
        args.no_port = True
        cmd = build_gold.build_command(args, Path("boot"), Path("scratch"))
        self.assertFalse([c for c in cmd if c in sources or c == str(build_gold.PORT_CSV)])
        self.assertIn("MKG_NO_PORT", cmd)                      # such a build must not meet one with the port online
        args.headless = True
        self.assertNotIn("--define", build_gold.build_command(args, Path("boot"), Path("scratch")))

    def test_setup_builds_only_the_requested_recomp_and_keeps_native(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp).resolve() / "Open MK Gold"
            game = root / "game"
            game.mkdir(parents=True)
            (root / "sdl3").mkdir()
            ext = ".exe" if os.name == "nt" else ""
            (root / ("OpenMKGold" + ext)).touch()
            (root / "VERSION.txt").write_text("v1.2.0")
            native = game / ("OpenMKGold-game" + ext)
            native.write_bytes(b"untouched player")
            (game / "options.txt").write_bytes(b"untouched preferences")
            disc = root / "user disc.chd"
            disc.touch()

            def compile_local(cmd, cwd, **kwargs):
                self.assertEqual(cwd.parent, game)
                self.assertEqual(cmd[cmd.index("-j") + 1], "1")
                self.assertIn("MKG_NO_PORT", cmd)
                self.assertNotIn(str(build_gold.PORT_CSV), cmd)
                self.assertEqual(str(build_gold.ENH_CSV) in cmd, mode == "enhanced")
                self.assertEqual(str(build_gold.ROSTER_C) in cmd, mode == "enhanced")
                exe = cwd / ("kr_play" + ext)
                exe.write_bytes(mode.encode())
                return subprocess.CompletedProcess(cmd, 0, stdout=f"Built: {exe}")

            with patch.object(build_gold, "ROOT", root), \
                    patch.object(build_gold, "extract_boot", return_value=disc), \
                    patch.object(build_gold, "check_compiler", return_value="cc"), \
                    patch.object(build_gold, "expected_us_v1006_sha256", return_value=build_gold.sha256_file(disc)), \
                    patch.object(build_gold.subprocess, "run", side_effect=compile_local), \
                    redirect_stdout(io.StringIO()):
                for mode in ("original", "enhanced"):
                    self.assertEqual(build_gold.main([str(disc), "--setup-recomp", mode]), 0)
            for mode in ("original", "enhanced"):
                target = game / f"OpenMKGold-{mode.title()}-Recomp{ext}"
                self.assertEqual(target.read_bytes(), mode.encode())
            self.assertEqual(native.read_bytes(), b"untouched player")
            self.assertEqual((game / "options.txt").read_bytes(), b"untouched preferences")
            self.assertFalse(list(game.glob(".recomp-*")))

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
            with patch.object(build_gold, "check_compiler", return_value="tested-compiler"), \
                    patch.object(build_gold, "expected_us_v1006_sha256", return_value=build_gold.sha256_file(boot)), \
                    patch.object(build_gold.subprocess, "run") as run:
                run.return_value.returncode = 0
                run.return_value.stdout = f"Built: {exe}\n"
                run.return_value.stderr = ""
                self.assertEqual(build_gold.main(["--out", tmp, "--boot", str(boot)]), 0)
                command = run.call_args.args[0]
                self.assertEqual(command[:2], [sys.executable, "-B"])
                self.assertEqual(command[command.index("--cc") + 1], "tested-compiler")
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
