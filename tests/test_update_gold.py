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
import wave
import zipfile

from tools import check_native_update as probe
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
        self.disc = self.parent / "My Disc.chd"
        self.disc.write_bytes(b"fixture")
        (self.game / "disc.txt").write_text(str(self.disc), encoding="utf-8")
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
        files = {"VERSION.txt": "v1.10.0", u.EXE: "launcher", "sdl3/" + u.PLAYER: "native player",
                 "tools/update_gold.py": "updater", "SDL3.dll": "dll", "python/python.exe": "python"}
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

    def test_integrity_before_setup(self):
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

    def test_setup_failure(self):
        diagnostic = b"disc verification error\n" + b"x" * 4096 + b"\nfailed\n"

        def fail(argv, **kwargs):
            self.assertEqual(kwargs["stderr"], subprocess.STDOUT)
            kwargs["stdout"].write(diagnostic)
            raise subprocess.CalledProcessError(1, argv)

        with patch.object(u.subprocess, "run", side_effect=fail):
            with self.assertRaises(subprocess.CalledProcessError):
                u.install(self.old, "v1.10.0")
        self.assertFalse(self.dest.exists())
        self.assertEqual((self.game / "last-update-setup.log").read_bytes(), diagnostic)
        self.assertEqual((self.game / u.PLAYER).read_bytes(), b"previous player")

    def test_failed_gui_setup_retains_native_diagnostic(self):
        def fail(argv, **kwargs):
            game = self.dest / "game"
            game.mkdir()
            (game / "setup.log").write_bytes(b"wrong image")
            raise subprocess.CalledProcessError(1, argv)

        with patch.object(u.subprocess, "run", side_effect=fail):
            with self.assertRaises(subprocess.CalledProcessError):
                u.install(self.old, "v1.10.0")
        self.assertFalse(self.dest.exists())
        self.assertEqual((self.game / "last-update-setup.log").read_bytes(), b"wrong image")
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

    def test_incomplete_or_oversized_full_archive_never_installs(self):
        (self.old / "WINDOWS_FULL.txt").touch()
        with patch.object(u.subprocess, "run") as run:
            for missing in ("WINDOWS_FULL.txt", "sdl3/" + u.PLAYER, "tools/update_gold.py"):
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

    def test_full_update_preserves_variant(self):
        self.dest.mkdir()  # the adjacent small package may already exist
        small = self.asset
        (self.old / "WINDOWS_FULL.txt").touch()
        self.package(full=True)
        self.info["assets"].insert(0, small)
        self.assertEqual(u.check(self.old, force=True), "v1.10.0")
        self.assert_installs()
        self.assertEqual(u.target(self.dest), "windows-x64-full.zip")

    def test_native_update_needs_no_compiler(self):
        (self.old / "WINDOWS_FULL.txt").touch()
        self.package(full=True, omit="toolchain/bin/clang.exe")
        self.assert_installs()

    def test_install_configures_beside_old_game(self):
        self.info["assets"].insert(0, dict(self.asset, name=self.stem + "-full.zip"))
        self.assert_installs()

    def test_rebuild_disc_packs_then_restore_individual_choices(self):
        stale = self.game / "hd-v1/textures"
        stale.mkdir(parents=True)
        (stale / "old.png").write_bytes(b"old")
        self.assert_installs(disc_packs=True)
        self.assertTrue((self.dest / "game/hd-v2/complete.txt").is_file())
        self.assertFalse((self.dest / "game/hd-v2/textures/old.png").exists())
        self.assertEqual((stale / "old.png").read_bytes(), b"old")

    def test_preserve_movies_without_rebuilding_or_copying_tools(self):
        from tools import movie_store as movies
        item = movies.catalog()["MVINTRO.SFD"]
        file = movies.pack_path(self.game, "portable", item)
        movies.write_pack(io.BytesIO(b"\0\0\1\xb3\x3c\x02\xd0\xc5" + bytes(66)), file, "portable", item)
        (self.game / movies.MODE).write_bytes(b"portable\n")
        (file.parent / "unfinished.tmp").touch()
        cache = self.game / "movie-tools-v1"
        cache.mkdir()
        (cache / "test.whl").touch()
        self.assert_installs()
        new = self.dest / "game"
        dest = new / file.relative_to(self.game)
        self.assertEqual(dest.read_bytes(), file.read_bytes())
        self.assertEqual((new / movies.MODE).read_bytes(), b"portable\n")
        self.assertFalse((dest.parent / "unfinished.tmp").exists())
        self.assertFalse((new / "movie-tools-v1").exists())

    def test_upgrade_checker_verifies_recipe_in_both_directory_layouts(self):
        root = self.game / "hd-v1"
        (root / "textures").mkdir(parents=True)
        (root / "sounds").mkdir()
        for folder, ext, count in (("textures", "png", 165), ("sounds", "wav", 812)):
            for index in range(count):
                (root / folder / f"{index}.{ext}").touch()
        legacy = object()  # v1.3.x has no updated_options
        stamp = root / "complete.txt"
        stamp.write_bytes(b"OpenMKGold US V1.006 HD 1\n165 textures\n812 sounds\n")
        with self.assertRaisesRegex(ValueError, "outdated"):
            probe.check_upgraded_packs(legacy, self.game)
        stamp.write_bytes(b"OpenMKGold US V1.006 HD 2\n165 textures\n812 sounds\n")
        self.assertEqual(probe.check_upgraded_packs(legacy, self.game), b"hd-v1/")
        with self.assertRaisesRegex(ValueError, "hd-v2"):
            probe.check_upgraded_packs(u, self.game)
        new = root.rename(self.game / "hd-v2")
        self.assertEqual(probe.check_upgraded_packs(u, self.game), b"hd-v2/")
        (new / "sounds/811.wav").unlink()
        with self.assertRaisesRegex(ValueError, "Incomplete"):
            probe.check_upgraded_packs(u, self.game)

    def test_update_only_managed_pack_lines(self):
        before = (b"  --textures\thd-v1/textures  \r\n# --sound-pack hd-v1/sounds\r\n"
                  b"--sound-pack hd-v1/sounds-extra\n--textures user/hd-v1/textures\n"
                  b"--sound-pack hd-v1/sounds")
        expected = (b"  --textures\thd-v2/textures  \r\n# --sound-pack hd-v1/sounds\r\n"
                    b"--sound-pack hd-v1/sounds-extra\n--textures user/hd-v1/textures\n"
                    b"--sound-pack hd-v2/sounds")
        self.assertEqual(u.updated_options(before), expected)
        self.assertEqual(u.updated_options(expected), expected)

    def test_no_rebuild_for_disabled_or_custom_packs(self):
        options = self.game / "options.txt"
        for value, expected in (
            (b"  --textures\thd-v1/textures  \r\n", True),
            (b"--sound-pack hd-v1/sounds\n", True),
            (b"--sound-pack hd-v2/sounds\n", True),
            (b"--textures hd-v2/textures\n", True),
            (b"--textures hd-v2/textures\n--textures user\n", False),
            (b"--sound-pack hd-v2/sounds\n--filter-sound\n", False),
            (b"--sound-pack hd-v1/sounds\n--original-sound\n", False),
            (b"--textures hd-v1/textures\n--textures mine\n", False),
            (b"# --textures hd-v1/textures\n--sound-pack sounds-hd\n", False),
            (b"--filter-sound\n--textures hd-v1/textures-b\n", False),
        ):
            options.write_bytes(value)
            self.assertEqual(u.uses_disc_packs(self.game), expected)

    def test_missing_disc_aborts_before_configure(self):
        self.disc.unlink()
        with patch.object(u.subprocess, "run") as run, self.assertRaises(ValueError):
            u.install(self.old, "v1.10.0")
        run.assert_not_called()
        self.assertFalse(self.dest.exists())

    def test_success_exit_without_setup_is_rejected(self):
        with patch.object(u.subprocess, "run"), self.assertRaises(ValueError):
            u.install(self.old, "v1.10.0")
        self.assertFalse(self.dest.exists())
        self.assertEqual((self.game / "saves/A1.bin").read_bytes(), b"my VMU")

    def test_preview_only_moves_forward_to_same_or_later_stable(self):
        (self.old / "VERSION.txt").write_text("v1.10.0-preview\n")
        self.assertEqual(u.check(self.old, force=True), "v1.10.0")
        (self.old / "VERSION.txt").write_text("v1.10.1-preview\n")
        self.assertIsNone(u.latest(self.old))
        with self.assertRaises(ValueError):
            u.version("v1.10.0-preview")

    def test_offline_attempt_is_throttled_and_manual_still_works(self):
        (self.old / "auto-update.txt").touch()
        with patch.object(u, "latest", side_effect=OSError("offline")):
            with self.assertRaises(OSError):
                u.check(self.old)
            self.assertEqual(u.check(self.old), "")
        self.assertEqual(u.check(self.old, force=True), "v1.10.0")

    def test_carry_only_private_mono_sound_files(self):
        source = self.game / "sounds-hd"
        source.mkdir()
        sample = io.BytesIO()
        with wave.open(sample, "wb") as w:
            w.setparams((1, 2, 48000, 0, "NONE", "not compressed"))
            w.writeframes(b"\x02\x01" * 22)
        audio = sample.getvalue()
        filename = "a" * 64 + ".wav"
        (source / filename).write_bytes(audio)
        (source / ("b" * 64 + ".wav")).write_bytes(audio[:-2])
        (source / ("c" * 64 + ".wav")).write_bytes(b"bad" * 16)
        (source / ("d" * 64 + ".wav")).mkdir()
        (source / "unlisted.wav").write_bytes(audio)
        (source / "manifest.json").write_bytes(b"private working file")
        (source / "play.exe").write_bytes(b"never run")
        self.assert_installs()
        target = self.dest / "game/sounds-hd"
        self.assertEqual(list(target.iterdir()), [target / filename])
        self.assertEqual((target / filename).read_bytes(), audio)
        self.assertEqual((source / filename).read_bytes(), audio)

    def test_sound_pack_has_no_link_traversal(self):
        other = self.parent / "unrelated"
        other.mkdir()
        try:
            (self.game / "sounds-hd").symlink_to(other, target_is_directory=True)
        except OSError:
            self.skipTest("Directory links unavailable")
        with patch.object(Path, "iterdir", side_effect=AssertionError("followed link")):
            u.carry_sound_pack(self.game, self.dest / "game")

    def test_enhanced_install_and_quick_states(self):
        (self.game / "setup_complete.txt").write_bytes(b"version=v1.9.0\nenhanced=1\n")
        (self.game / "states").mkdir()
        (self.game / "states/quick-native.state").write_bytes(b"only compatible with the old build")
        self.assert_installs(classic=False)
        self.assertFalse((self.dest / "game/states/quick-native.state").exists())
        self.assertTrue((self.game / "states/quick-native.state").is_file())

    def test_choosing_original_recomp_rebuilds_only_original(self):
        self.assert_recomp_install("original", "Original")

    def test_choosing_enhanced_recomp_rebuilds_only_enhanced(self):
        self.assert_recomp_install("enhanced", "Enhanced")

    def assert_recomp_install(self, mode, label):
        (self.game / "setup_complete.txt").write_text(
            f"enhanced={int(mode == 'enhanced')}\nmode=recomp-{mode}\n", encoding="ascii")
        for old in ("Original", "Enhanced"):
            (self.game / f"OpenMKGold-{old}-Recomp{Path(u.PLAYER).suffix}").write_bytes(b"old binary")
        self.assert_installs(recomp=mode)
        updated = list((self.dest / "game").glob("*-Recomp" + Path(u.PLAYER).suffix))
        self.assertEqual([f.name for f in updated], [f"OpenMKGold-{label}-Recomp{Path(u.PLAYER).suffix}"])
        self.assertEqual(updated[0].read_bytes(), b"new recomp")

    def test_missing_rebuilt_recomp_keeps_current_install(self):
        (self.game / "setup_complete.txt").write_text("mode=recomp-original\n")
        with self.assertRaisesRegex(ValueError, "not rebuilt"):
            self.assert_installs(recomp="original", omit_recomp=True)
        self.assertFalse(self.dest.exists())
        self.assertEqual((self.game / u.PLAYER).read_bytes(), b"previous player")

    def assert_installs(self, classic=True, recomp=None, omit_recomp=False, disc_packs=False):
        (self.old / "auto-update.txt").touch()
        options = b"--wide\n--bindings controls-2pads.txt\n"
        if disc_packs:
            options += b"--refined\n--textures hd-v1/textures\n--filter-sound\n"
        (self.game / "options.txt").write_bytes(options)
        (self.game / "controls-2p.txt").write_bytes(b"2p")
        (self.game / "controls-2pads.txt").write_bytes(b"two controllers")

        def configure(argv, **kwargs):
            expected = [str(self.dest / u.EXE), "--configure", str(self.disc)]
            if recomp:
                expected.append("--recomp-" + recomp)
            elif classic:
                expected.append("--classic")
            if disc_packs:
                expected.append("--hd-packs-v2")
                self.assertGreater(kwargs["timeout"], 600)
            self.assertEqual(argv, expected)
            self.assertEqual(kwargs["cwd"], self.dest)
            self.assertTrue(kwargs["check"])
            game = self.dest / "game"
            (game / "saves").mkdir(parents=True)
            if disc_packs:
                (game / "hd-v2").mkdir()
                (game / "hd-v2/complete.txt").write_bytes(b"OpenMKGold US V1.006 HD 2\n165 textures\n812 sounds\n")
            (game / u.PLAYER).write_bytes(b"new player")
            (game / "disc.txt").write_text(str(self.disc), encoding="utf-8")
            marker = b"version=v1.10.0\nnative=1\n"
            if recomp and not omit_recomp:
                marker += f"mode=recomp-{recomp}\n".encode()
                (game / f"OpenMKGold-{recomp.title()}-Recomp{Path(u.PLAYER).suffix}").write_bytes(b"new recomp")
            (game / "setup_complete.txt").write_bytes(marker)

        with patch.object(u.subprocess, "run", side_effect=configure):
            self.assertEqual(u.install(self.old, "v1.10.0"), self.dest)
        self.assertTrue((self.dest / "auto-update.txt").is_file())
        new = self.dest / "game"
        self.assertTrue((new / "last-update-check").is_file())
        self.assertEqual((new / u.PLAYER).read_bytes(), b"new player")
        self.assertEqual((self.game / u.PLAYER).read_bytes(), b"previous player")
        for item in ("saves/A1.bin", "controls.txt", "controls-2p.txt", "controls-2pads.txt",
                     "options.txt", "skull.bin"):
            expected = (self.game / item).read_bytes()
            if item == "options.txt" and disc_packs:
                expected = expected.replace(b"hd-v1/", b"hd-v2/")
            self.assertEqual((new / item).read_bytes(), expected)
