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
        (self.game / "saves/A1.bin").write_bytes(b"my VMU")
        (self.game / "setup_complete.txt").write_bytes(b"version=v1.9.0\nenhanced=0\n")
        self.stem = "openmkgold-v1.10.0-windows-x64"
        self.dest = self.parent / self.stem
        data = io.BytesIO()
        with zipfile.ZipFile(data, "w") as z:
            for key, value in (("VERSION.txt", "v1.10.0"), (u.EXE, "launcher"), ("sdl3/sdk", "sdl")):
                z.writestr(self.stem + "/" + key, value)
        self.blob = data.getvalue()
        self.asset = {"state": "uploaded", "name": self.stem + ".zip", "size": len(self.blob),
                      "digest": "sha256:" + hashlib.sha256(self.blob).hexdigest()}
        self.info = {"draft": False, "prerelease": False, "tag_name": "v1.10.0", "assets": [self.asset]}
        fetch = patch.object(u, "fetch", side_effect=self.fetch)
        self.fetcher = fetch.start()
        self.addCleanup(fetch.stop)
        target = patch.object(u, "target", return_value="windows-x64.zip")
        target.start()
        self.addCleanup(target.stop)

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

    def test_install_rebuilds_beside_old_game(self):
        (self.old / "auto-update.txt").touch()

        def build(argv, **kwargs):
            self.assertEqual(argv[:3], [sys.executable, "-B", str(self.dest / "tools/build_gold.py")])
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
        for item in ("saves/A1.bin", "controls.txt"):
            self.assertEqual((new / item).read_bytes(), (self.game / item).read_bytes())
