# SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""Check the sound inspector using synthetic bytes only."""
from hashlib import sha256
from pathlib import Path
import struct
import tempfile
import unittest
import wave

from tools import check_sound_pack as pack


class SoundPackTests(unittest.TestCase):
    def test_key_is_compressed_bytes(self):
        raw = bytes(range(20))
        bank = struct.pack("<I11I", 1, 1, 48, len(raw), 22050, 0, 4, 0, 0, 0, 0, 0) + raw
        self.assertEqual(list(pack.samples("TEST.KAT", bank)),
                         [("TEST/0", sha256(raw).hexdigest(), 22050, 40)])
        for bad in (bank[:3], bank[:30], bank[:-1], bytes(48), bank[:8] + bytes(4) + bank[12:]):
            with self.assertRaises(ValueError):
                list(pack.samples("TEST.KAT", bad))

    def test_cue_keys_and_length_checks(self):
        cues = pack.with_cues({})
        self.assertEqual(len(cues), 14)
        for i, (key, (frames, names)) in enumerate(cues.items()):
            self.assertRegex(key, r"^[0-9a-f]{64}$")
            self.assertEqual(names, [f"ROBOT/{i}"])
            self.assertGreater(frames, 0)
            self.assertLessEqual(frames, round(34000 * 48000 / 11025))
        with self.assertRaises(ValueError):
            pack.with_cues(cues)
        with tempfile.TemporaryDirectory() as directory:
            filename = Path(directory) / (next(iter(cues)) + ".wav")
            with wave.open(str(filename), "wb") as out:
                out.setparams((1, 2, 48000, 0, "NONE", "not compressed"))
                out.writeframes(bytes(18))
            matched, extra, bad = pack.check(Path(directory), cues)
            self.assertEqual((matched, extra, len(bad)), (0, 0, 1))
            self.assertIn("91812 frames", bad[0][1])

    def test_whole_partial_and_mismatched_packs(self):
        with tempfile.TemporaryDirectory() as d:
            folder = Path(d)
            key = "a" * 64
            expected = {key: (3200, ["TEST/0"])}
            self.assertEqual(pack.check(folder, expected), (0, 0, []))
            path = folder / f"{key}.wav"
            with wave.open(str(path), "wb") as out:
                out.setparams((1, 2, 48000, 0, "NONE", "not compressed"))
                out.writeframes(bytes(6400))
            good = path.read_bytes()
            (folder / ("b" * 64 + ".wav")).write_bytes(good)
            (folder / "notes.txt").write_text("ignored")
            self.assertEqual(pack.check(folder, expected), (1, 1, []))
            count, extra, errors = pack.check(folder, {key: (3210, [])})
            self.assertEqual((count, extra), (0, 1))
            self.assertIn("3210 frames", errors[0][1])
            for data in (good[:42], good[:-2], good + bytes(2), good[:22] + b"\2" + good[23:],
                         good[:24] + b"\0" + good[25:]):
                path.write_bytes(data)
                count, extra, errors = pack.check(folder, expected)
                self.assertEqual((count, extra, len(errors)), (0, 1, 1))
