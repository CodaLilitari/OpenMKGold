"""Check the offline Windows compiler packaging contract without a network."""
from pathlib import Path
import tempfile
import unittest

from tools import stage_windows_compiler as compiler


class TestCompilerPackage(unittest.TestCase):
    def test_staging_rejects_wrong_archive_before_writing(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            archive = root / "invalid.zip"
            archive.write_bytes(b"not the pinned toolchain")
            with self.assertRaisesRegex(ValueError, "SHA-256"):
                compiler.stage_compiler(archive, root)
            self.assertFalse((root / "toolchain").exists())
            self.assertFalse((root / "WINDOWS_FULL.txt").exists())

    def test_target_files_only(self):
        names = compiler.members()
        self.assertIn("bin/clang.exe", names)
        self.assertIn("bin/ld.lld.exe", names)
        self.assertIn("bin/mingw32-common.cfg", names)
        self.assertIn("lib/clang/23/include/stdarg.h", names)
        self.assertIn("include/psdk_inc/_xmitfile.h", names)
        self.assertIn("LICENSE.TXT", names)
        self.assertIn("x86_64-w64-mingw32/share/mingw32/COPYING", names)
        self.assertNotIn("include/stdarg.h", names)
        for name in names:
            self.assertNotIn("..", name)
            self.assertFalse(name.startswith(("busybox/", "python/", "i686-", "aarch64-")))
