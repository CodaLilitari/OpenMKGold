"""Offline tests of the HD movie catalog, resumable store and build decisions.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from contextlib import nullcontext
from hashlib import sha256
import io
import json
from pathlib import Path
import re
import tempfile
import unittest
import zipfile
from unittest.mock import Mock, patch

from tools import movie_pack as pack

store = pack.store
tools = pack.tools
INTRO = store.catalog()[pack.INTRO]


def sample(n=67000):
    # Only the sequence header and synthetic padding, never retail frames.
    return io.BytesIO(b"\0\0\1\xb3\x3c\x02\xd0\xc5" + bytes(n))


class TestCinema(unittest.TestCase):
    def setUp(self):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        self.root = Path(td.name)

    def test_catalog_agrees_with_both_players_and_disc_inventory(self):
        table = (store.ROOT / "native/mkg_cinema_index.h").read_text(encoding="ascii")
        rows = re.findall(r'\{"([^"]+)", (\d+), (\d+), "([0-9a-f]{64})"\}', table)
        self.assertEqual(len(rows), 46)
        src = (store.ROOT / "data/disc-files-us.tsv").read_text(encoding="utf-8")
        files = {name.lstrip("/"): (int(size), digest)
                 for _, size, digest, name in (ln.split("\t") for ln in src.splitlines()
                                              if ln.endswith(".SFD"))}
        self.assertEqual(set(files), set(store.catalog()))
        for name, size, count, digest in rows:
            self.assertEqual((int(size), digest), files[name])
            self.assertEqual(store.catalog()[name], dict(movie=name, bytes=int(size),
                                                       frames=int(count), sha256=digest))
        self.assertEqual({r[0] for r in rows}, set(files))

    def test_no_paths_or_duplicates_in_recipe(self):
        doc = json.loads(store.RECIPE.read_text(encoding="ascii"))
        bad = self.root / "bad.json"
        for name in ("../MVINTRO.SFD", "MVEURO.SFD", "mvintro.sfd"):
            doc["movies"][0]["movie"] = name
            bad.write_text(json.dumps(doc), encoding="ascii")
            with self.assertRaises(ValueError):
                store.catalog(bad)

    def test_both_original_length_and_hash_are_required(self):
        image = Mock()
        image.find.return_value.size = 42
        image.read_file.return_value = bytes(42)
        expected = sha256(bytes(42)).hexdigest()
        self.assertEqual(pack.original(image, "A", 42, expected), bytes(42))
        for length, digest in ((41, expected), (42, "f" * 64)):
            with self.assertRaises(pack.WrongDisc):
                pack.original(image, "A", length, digest)

    def test_video_only(self):
        def sector(kind, header, content):
            size = len(header) + len(content)
            return (b"\0\0\1\xba" + bytes(8) + b"\0\0\1" + bytes([kind]) +
                    size.to_bytes(2, "big") + header + content).ljust(2048, b"\xff")
        data = (sector(224, b"\x0f", b"first") + sector(192, b"\x0f", b"audio")
                + sector(224, b"\xff\x40\0\x21\0\1\0\1", b"second"))
        self.assertEqual(list(pack.video_packets(data)), [b"first", b"second"])
        with self.assertRaises(pack.WrongDisc):
            list(pack.video_packets(sector(224, b"\0", b"invalid")))

    def test_corruption_and_wrong_profile_or_film(self):
        dest = self.root / "movie"
        store.write_pack(sample(), dest, "portable", INTRO)
        other = store.catalog()["MVEURO.SFD"]
        self.assertTrue(store.valid(dest, "portable", INTRO))
        self.assertFalse(store.valid(dest, "hybrid", INTRO))
        self.assertFalse(store.valid(dest, "portable", other))
        data = dest.read_bytes()
        for index in (0, 6, 8, 40, 44, 48, 80, 131, 641, len(data) - 22, len(data) - 1):
            dest.write_bytes(data[:index] + bytes([data[index] ^ 1]) + data[index+1:])
            self.assertFalse(store.valid(dest, "portable", INTRO), index)
        for bad in (data[:20], data[:-1], data + b"x"):
            dest.write_bytes(bad)
            self.assertFalse(store.valid(dest, "portable", INTRO))
        with self.assertRaises(ValueError):
            store.write_pack(io.BytesIO(b"unrecognized stream"), self.root / "bad", "hybrid", INTRO)

    def test_stop_or_failed_decoder_cannot_publish(self):
        dest = self.root / "previous"
        dest.write_bytes(b"previous")
        def encode(cmd, source, stream, *args):
            stream.write(sample().read())
        for error in (pack.Stopped(), RuntimeError("decoder rejected output")):
            with patch.object(pack, "run", side_effect=encode), patch.object(pack, "verify", side_effect=error):
                with self.assertRaises(type(error)):
                    pack.build_one([], "", "portable", INTRO, b"", dest, None, Mock(), Mock())
                self.assertEqual(list(self.root.iterdir()), [dest])
                self.assertEqual(dest.read_bytes(), b"previous")

    def test_update_keeps_partial_set_and_excludes_junk(self):
        dst = self.root / "new"
        dst.mkdir()
        film = store.pack_path(self.root, "hybrid", INTRO)
        store.write_pack(sample(), film, "hybrid", INTRO)
        (film.parent / "scratch.tmp").write_bytes(b"partial")
        (film.parent / "MVENDSZ.SFD.mkgv").write_bytes(b"invalid")
        (self.root / store.MODE).write_bytes(b"hybrid\n")
        store.migrate(self.root, dst)
        copied = dst / film.relative_to(self.root)
        self.assertEqual(copied.read_bytes(), film.read_bytes())
        self.assertEqual(list(copied.parent.iterdir()), [copied])
        self.assertEqual((dst / store.MODE).read_bytes(), b"hybrid\n")

    def test_cached_intro_rechecks_disc_without_loading_an_encoder_or_gpu(self):
        image = Mock()
        image.open_image.return_value = nullcontext(Mock())
        with (patch.dict(pack.sys.modules, {"gdrom": image}),
              patch.dict(pack.os.environ, {"MKG_MOVIE_PYTHON": "unavailable"}),
              patch.object(pack, "original", return_value=b"verified") as read,
              patch.object(tools, "encoder") as encoder):
            for profile in store.PROFILES:
                film = store.pack_path(self.root, profile, INTRO)
                store.write_pack(sample(), film, profile, INTRO)
                args = ["--game", str(self.root), "--disc", "example.chd",
                        "--intro", "--profile", profile, "--player", pack.sys.executable]
                self.assertEqual(pack.main(args), 0)
                self.assertEqual([c.args[1] for c in read.call_args_list],
                                 ["1ST_READ.BIN", "MVINTRO.SFD"])
                read.reset_mock()
            encoder.assert_not_called()

    def test_encoder_order_and_cleanup(self):
        archive = tools.subdir(self.root, "movie-tools-v1") / "tool.whl"
        with zipfile.ZipFile(archive, "x", compression=zipfile.ZIP_DEFLATED) as out:
            out.writestr("imageio_ffmpeg/binaries/ffmpeg-test", bytes(1024**2 + 1))
        spec = archive.stat().st_size, sha256(archive.read_bytes()).hexdigest(), "pkg/tool.whl"
        with (patch.dict(pack.os.environ, {"MKG_FFMPEG": ""}),
              patch.object(tools, "wheel", return_value=spec),
              patch.object(tools, "installed", return_value=Path("from-path")) as local):
            with tools.encoder(self.root) as extracted:
                self.assertTrue(extracted.is_file())
                self.assertTrue(extracted.is_relative_to(archive.parent))
            self.assertFalse(extracted.exists())
            local.assert_not_called()
            with patch.dict(pack.os.environ, {"MKG_FFMPEG": pack.sys.executable}), \
                    patch.object(tools, "installed", return_value=Path(pack.sys.executable)):
                with tools.encoder(self.root) as override:
                    self.assertEqual(override, Path(pack.sys.executable))
            archive.unlink()
            with tools.encoder(self.root) as fallback:
                self.assertEqual(fallback, Path("from-path"))

    def test_corrupt_wheel_never_used(self):
        with (patch.dict(pack.os.environ, {"MKG_FFMPEG": ""}),
              patch.object(tools, "wheel", return_value=(4, "f"*64, "abc/tool.whl"))):
            folder = tools.subdir(self.root, "movie-tools-v1")
            (folder / "tool.whl").write_bytes(b"oops")
            with patch.object(tools, "installed", return_value=None):
                with self.assertRaises(FileNotFoundError), tools.encoder(self.root):
                    self.fail("bad cached tool")
            with patch("urllib.request.urlopen") as network, self.assertRaises(ValueError):
                tools.fetch(self.root, Mock())
            network.assert_not_called()

    def test_no_network_for_ordinary_jobs(self):
        (self.root / ".movies-stop-123").touch()
        with patch.object(tools, "fetch") as download, patch.object(pack, "build") as build:
            args = ["--game", str(self.root), "--disc", "absent.chd", "--intro"]
            self.assertEqual(pack.main(args + ["--cancel-id", "123"]), 7)
            build.assert_not_called()
            build.return_value = 5
            self.assertEqual(pack.main(args), 5)
            download.assert_not_called()
