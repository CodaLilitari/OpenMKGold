"""Unit tests for tools/check_saves.py VMU parsing and log checks (no disc needed)."""

import struct
import unittest

from tools import check_saves


def make_formatted_vmu(with_file=False):
    img = bytearray(256 * 512)
    # Root block 255
    root = 255 * 512
    img[root : root + 16] = b"\x55" * 16
    struct.pack_into("<HHHH", img, root + 0x46, 254, 1, 253, 13)
    # FAT block 254: 200 user blocks free, 200..255 reserved/end
    fat = 254 * 512
    for b in range(200):
        struct.pack_into("<H", img, fat + 2 * b, 0xFFFC)
    for b in range(200, 256):
        struct.pack_into("<H", img, fat + 2 * b, 0xFFFA)
    if with_file:
        # Allocate blocks 199 -> 198 -> END
        struct.pack_into("<H", img, fat + 2 * 199, 198)
        struct.pack_into("<H", img, fat + 2 * 198, 0xFFFA)
        # Directory entry 0 in block 253
        e = 253 * 512
        img[e] = 0x33
        img[e + 1] = 0
        struct.pack_into("<H", img, e + 2, 199)
        img[e + 4 : e + 16] = b"MKGOLD___SYS"
        img[e + 16 : e + 24] = bytes.fromhex("2000010100005805")
        struct.pack_into("<HH", img, e + 24, 2, 0)
        # VMS header in block 199
        blk = 199 * 512
        img[blk : blk + 16] = b"MK GOLD         "
        img[blk + 16 : blk + 48] = b"MORTAL KOMBAT GOLD              "
        img[blk + 48 : blk + 64] = b"MK GOLD".ljust(16, b"\0")
    return bytes(img)


class TestSaves(unittest.TestCase):
    def test_read_unit_and_empty_unit(self):
        saved = make_formatted_vmu(with_file=True)
        info = check_saves.read_unit(saved)
        self.assertEqual(info["name"], "MKGOLD___SYS")
        self.assertEqual(info["blocks"], [199, 198])
        self.assertEqual(info["vms_desc"], "MK GOLD")
        self.assertEqual(info["dc_desc"], "MORTAL KOMBAT GOLD")
        self.assertEqual(info["app_name"], "MK GOLD")
        with self.assertRaises(ValueError):
            check_saves.check_empty_unit(saved)

        empty = make_formatted_vmu(with_file=False)
        check_saves.check_empty_unit(empty)
        with self.assertRaises(ValueError):
            check_saves.read_unit(empty)

    def test_log_parsers(self):
        log = (
            "maple: frame 10 to 01 command 0B words 2 02000000 000000c7 -> 08\n"
            "maple: frame 11 to 20 command 09 words 1 01000000 -> 08\n"
            "backup: drive 0 mount -> 00000000\n"
            "backup: drive 0 save MKGOLD___SYS 5 blocks -> 00000000\n"
        )
        self.assertEqual(check_saves.storage_frames(log), ["10"])
        self.assertEqual(check_saves.unit_requests(log), [(10, "0B", 199, 0, "08")])
        self.assertEqual(
            check_saves.backup_ops(log),
            [(0, "mount", None, None, 0), (0, "save", "MKGOLD___SYS", 5, 0)],
        )


if __name__ == "__main__":
    unittest.main()
