"""Exercise packaged updates with synthetic installs and in-memory release archives."""
import hashlib
import io
import json
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile
import unittest
from unittest.mock import patch
import zipfile

from tools import update_gold as u


class Updates(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.parent = Path(temp.name).resolve()
        self.old = self.parent / "my game"
        self.game = self.old / "game"
        (self.game / "saves").mkdir(parents=True)
        (self.old / "VERSION.txt").write_text("v1.9.0\n")
        (self.game / u.PLAYER).write_bytes(b"previous player")
        (self.game / "disc.txt").write_text(str(self.old), encoding="utf-8")
        (self.game / "controls.txt").write_text("personal")
        (self.game / "skull.bin").write_bytes(b"local import")
        (self.game / "saves/A1.bin").write_bytes(b"my VMU")
        (self.game / "setup_complete.txt").write_bytes(b"version=v1.9.0\nenhanced=0\n")
        self.package()
        fetch = patch.object(u, "fetch", side_effect=self.fetch)
        self.fetcher = fetch.start()
        self.addCleanup(fetch.stop)
        for mock in (patch.object(u.sys, "platform", "win32"), patch.object(u.platform, "machine", return_value="AMD64")):
            mock.start()
            self.addCleanup(mock.stop)

    def package(self, full=False, omit=None):
        self.stem = "openmkgold-v1.10.0-windows-x64" + ("-full" if full else "")
        self.dest = self.parent / self.stem
        files = {"VERSION.txt": "v1.10.0", u.EXE: "launcher", "sdl3/sdk": "sdl", "python/python.exe": "python"}
        if full:
            files.update({"WINDOWS_FULL.txt": "full", "toolchain/bin/clang.exe": "compiler"})
        if omit:
            del files[omit]
        data = io.BytesIO()
        with zipfile.ZipFile(data, "w") as z:
            for key, value in files.items():
                z.writestr(self.stem + "/" + key, value)
        self.blob = data.getvalue()
        self.asset = {"state": "uploaded", "name": self.stem + ".zip", "size": len(self.blob),
                      "digest": "sha256:" + hashlib.sha256(self.blob).hexdigest()}
        self.info = {"draft": False, "prerelease": False, "tag_name": "v1.10.0", "assets": [self.asset]}

    def fetch(self, url, timeout):
        self.assertGreater(timeout, 0)
        if url == u.API:
            return io.BytesIO(json.dumps(self.info).encode())
        self.assertEqual(url, f"{u.DOWNLOAD}/v1.10.0/{self.stem}.zip")
        return io.BytesIO(self.blob)

    def test_offline_default_and_one_time_check(self):
        self.assertEqual(u.check(self.old), "")
        self.fetcher.assert_not_called()
        self.assertEqual(u.check(self.old, force=True), "v1.10.0")
        self.assertFalse((self.old / "auto-update.txt").exists())
        (self.old / "auto-update.txt").touch()
        self.assertEqual(u.check(self.old), "v1.10.0")
        self.assertEqual(u.check(self.old), "")
        self.assertEqual(self.fetcher.call_count, 2)

    def test_stable_upgrades_only(self):
        for tag in ("v1.9.0", "v1.0.0"):
            self.info["tag_name"] = tag
            self.assertIsNone(u.latest(self.old))
        self.info.update(tag_name="v2.0.0-rc.1", prerelease=True)
        self.assertIsNone(u.latest(self.old))
        with self.assertRaises(ValueError):
            u.version("v1.10.0/other")

    def test_new_release_requires_new_approval(self):
        with self.assertRaises(ValueError):
            u.install(self.old, "v1.9.1")
        self.info["assets"].append(self.asset)
        with self.assertRaises(ValueError):
            u.latest(self.old)
        self.assertFalse(self.dest.exists())

    def test_integrity_before_build(self):
        original = self.blob
        for broken in (original[:-1], original + b"x", b"x" + original[1:]):
            self.blob = broken
            with self.assertRaises(ValueError):
                u.install(self.old, "v1.10.0")
            self.assertFalse(self.dest.exists())

    def test_skip_existing_install_on_repeated_launch(self):
        self.dest.mkdir()
        (self.old / "auto-update.txt").touch()
        self.assertEqual(u.check(self.old), "")
        self.assertEqual(u.check(self.old, force=True), "exists:v1.10.0")
        self.assertEqual(self.fetcher.call_count, 2)

    def test_existing_install_untouched(self):
        self.dest.mkdir()
        with self.assertRaises(FileExistsError):
            u.install(self.old, "v1.10.0")
        self.assertTrue(self.dest.is_dir())
        self.assertEqual(self.fetcher.call_count, 1)

    def test_tar_and_zip_layout(self):
        self.dest.mkdir()
        for bad in ("../outside", "game/options.txt", r"..\outside"):
            path = self.parent / "sample.zip"
            with zipfile.ZipFile(path, "w") as z:
                z.writestr(self.stem + "/" + bad, "bad")
            with self.assertRaises(ValueError):
                u.unpack(path, self.dest)
        self.assertFalse((self.parent / "outside").exists())
        path = self.parent / "sample.tar.gz"
        with tarfile.open(path, "w:gz") as tar:
            f = tarfile.TarInfo(self.stem + "/OpenMKGold")
            f.size, f.mode = 4, 0o755
            tar.addfile(f, io.BytesIO(b"test"))
            link = tarfile.TarInfo(self.stem + "/link")
            link.type = tarfile.SYMTYPE
            link.linkname = "OpenMKGold"
            tar.addfile(link)
        with self.assertRaises(ValueError):
            u.unpack(path, self.dest)
        self.assertEqual((self.dest / "OpenMKGold").read_bytes(), b"test")

    def test_rebuild_failure(self):
        diagnostic = b"compiler error\n" + b"x" * 4096 + b"\nfailed\n"

        def fail(argv, **kwargs):
            self.assertEqual(kwargs["stderr"], subprocess.STDOUT)
            kwargs["stdout"].write(diagnostic)
            raise subprocess.CalledProcessError(1, argv)

        with patch.object(u.subprocess, "run", side_effect=fail):
            with self.assertRaises(subprocess.CalledProcessError):
                u.install(self.old, "v1.10.0")
        self.assertFalse(self.dest.exists())
        self.assertEqual((self.game / "last-update-build.log").read_bytes(), diagnostic)
        self.assertEqual((self.game / u.PLAYER).read_bytes(), b"previous player")

    def test_full_marker_only_affects_windows(self):
        (self.old / "WINDOWS_FULL.txt").touch()
        self.assertEqual(u.destination(self.old, "v1.1.4").name, "openmkgold-v1.1.4-windows-x64-full")
        with patch.object(u.sys, "platform", "linux"):
            self.assertEqual(u.target(self.old), "linux-x64.tar.gz")
        with patch.object(u.sys, "platform", "darwin"), patch.object(u.platform, "machine", return_value="arm64"):
            self.assertEqual(u.target(self.old), "macos-arm64.tar.gz")
        with self.assertRaises(ValueError):
            u.latest(self.old)  # never silently downgrade to the small package

    def test_full_size_limits_do_not_apply_to_the_small_package(self):
        self.asset["size"] = 300 * 1024 * 1024
        with self.assertRaises(ValueError):
            u.latest(self.old)
        (self.old / "WINDOWS_FULL.txt").touch()
        self.asset["name"] = self.stem + "-full.zip"
        self.assertEqual(u.latest(self.old)[1], self.asset)
        self.asset["size"] += 1
        with self.assertRaises(ValueError):
            u.latest(self.old)

    def test_incomplete_or_oversized_full_archive_never_builds(self):
        (self.old / "WINDOWS_FULL.txt").touch()
        with patch.object(u.subprocess, "run") as run:
            for missing in ("WINDOWS_FULL.txt", "toolchain/bin/clang.exe"):
                self.package(full=True, omit=missing)
                with self.subTest(missing=missing), self.assertRaises(ValueError):
                    u.install(self.old, "v1.10.0")
                self.assertFalse(self.dest.exists())
            self.package(full=True)
            for bound in ("FULL_UNPACKED", "FULL_ENTRIES"):
                with self.subTest(bound=bound), patch.object(u, bound, 1), self.assertRaises(ValueError):
                    u.install(self.old, "v1.10.0")
                self.assertFalse(self.dest.exists())
            run.assert_not_called()
        self.assertEqual((self.game / "saves/A1.bin").read_bytes(), b"my VMU")

    def test_full_update_uses_new_python_and_preserves_variant(self):
        self.dest.mkdir()  # the adjacent small package may already exist
        small = self.asset
        (self.old / "WINDOWS_FULL.txt").touch()
        self.package(full=True)
        self.info["assets"].insert(0, small)
        self.assertEqual(u.check(self.old, force=True), "v1.10.0")
        self.assert_installs_with(str(self.dest / "python/python.exe"))
        self.assertEqual(u.target(self.dest), "windows-x64-full.zip")

    def test_full_update_without_bundled_python_uses_running_interpreter(self):
        (self.old / "WINDOWS_FULL.txt").touch()
        self.package(full=True, omit="python/python.exe")
        self.assert_installs_with(sys.executable)

    def test_install_rebuilds_beside_old_game(self):
        self.info["assets"].insert(0, dict(self.asset, name=self.stem + "-full.zip"))
        self.assert_installs_with(str(self.dest / "python/python.exe"))

    def test_smaller_update_without_bundled_python_uses_running_interpreter(self):
        self.package(omit="python/python.exe")
        self.assert_installs_with(sys.executable)

    def assert_installs_with(self, python):
        (self.old / "auto-update.txt").touch()

        def build(argv, **kwargs):
            self.assertEqual(argv[:3], [python, "-B", str(self.dest / "tools/build_gold.py")])
            self.assertIn("--no-enhancements", argv)
            self.assertEqual(kwargs["cwd"], self.dest)
            game = self.dest / "game"
            (game / "saves").mkdir(parents=True)
            (game / u.EXE).write_bytes(b"new player")

        with patch.object(u.subprocess, "run", side_effect=build):
            self.assertEqual(u.install(self.old, "v1.10.0"), self.dest)
        self.assertTrue((self.dest / "auto-update.txt").is_file())
        new = self.dest / "game"
        self.assertEqual((new / "setup_complete.txt").read_bytes(), b"version=v1.10.0\nenhanced=0\n")
        self.assertEqual((new / u.PLAYER).read_bytes(), b"new player")
        self.assertEqual((self.game / u.PLAYER).read_bytes(), b"previous player")
        for item in ("saves/A1.bin", "controls.txt", "skull.bin"):
            self.assertEqual((new / item).read_bytes(), (self.game / item).read_bytes())
