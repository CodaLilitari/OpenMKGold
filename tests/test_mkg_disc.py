"""Exercise the mkg_disc wrapper without any disc inputs.

The katana-recomp `dcdisc` module is replaced by an in-test stub, so no
disc image, no submodule checkout and no game data are needed.
"""

from contextlib import redirect_stderr, redirect_stdout
import hashlib
import io
import json
from pathlib import Path
import sys
import tempfile
import types
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import mkg_disc  # noqa: E402


def _stub_dcdisc(calls, result=0):
    stub = types.ModuleType("dcdisc")

    def main(argv=None, default_known=None):
        calls.append((list(argv) if argv is not None else None, default_known))
        return result

    stub.main = main
    return stub


def _fake_identify_dcdisc(calls, boot_bytes):
    """A stub whose identify mimics dcdisc: match the boot SHA-256 in --known."""
    stub = types.ModuleType("dcdisc")
    digest = hashlib.sha256(boot_bytes).hexdigest()

    def main(argv=None, default_known=None):
        calls.append((list(argv) if argv is not None else None, default_known))
        known = json.loads(Path(default_known).read_text(encoding="utf-8"))
        for build in known.get("builds", []):
            if build["boot_file"]["sha256"] == digest:
                print(f"Known build: {build['name']}")
                return 0
        print("Unknown build: its addresses will not match the project's symbol map.")
        return 1

    stub.main = main
    return stub


class MkgDiscTests(unittest.TestCase):
    def _run_with_stub(self, stub, argv, **patches):
        with tempfile.TemporaryDirectory() as tmp:
            toolkit = Path(tmp)
            (toolkit / "dcdisc.py").write_text("# stub; the module is injected below\n", encoding="utf-8")
            out, err = io.StringIO(), io.StringIO()
            with patch.object(mkg_disc, "TOOLKIT", str(toolkit)), \
                    patch.dict(sys.modules, {"dcdisc": stub}), \
                    redirect_stdout(out), redirect_stderr(err):
                for name, value in patches.items():
                    patcher = patch.object(mkg_disc, name, value)
                    patcher.start()
                    self.addCleanup(patcher.stop)
                rc = mkg_disc.main(argv)
            return rc, out.getvalue(), err.getvalue()

    def test_default_known_and_rc_pass_through(self):
        calls = []
        rc, _, _ = self._run_with_stub(_stub_dcdisc(calls, result=7), ["identify", "fake.chd"])
        self.assertEqual(rc, 7)
        self.assertEqual(calls, [(["identify", "fake.chd"], mkg_disc.DEFAULT_KNOWN)])
        self.assertTrue(mkg_disc.DEFAULT_KNOWN.endswith(str(Path("data") / "known-files.json")))

    def test_identify_against_synthetic_known_files(self):
        boot = b"fake-boot-bytes"
        digest = hashlib.sha256(boot).hexdigest()
        with tempfile.TemporaryDirectory() as tmp:
            known_path = Path(tmp) / "known-files.json"
            known_path.write_text(json.dumps({"builds": [{
                "name": "Synthetic build",
                "boot_file": {"path": "/1ST_READ.BIN", "lba": 0, "size": len(boot),
                              "sha256": digest, "load_address": "0x8C010000"},
            }]}), encoding="utf-8")
            calls = []
            stub = _fake_identify_dcdisc(calls, boot)
            rc, out, _ = self._run_with_stub(stub, ["identify", "fake.chd"],
                                             DEFAULT_KNOWN=str(known_path))
            self.assertEqual(rc, 0)
            self.assertIn("Known build: Synthetic build", out)
            calls.clear()
            rc, out, _ = self._run_with_stub(_fake_identify_dcdisc(calls, b"other-boot"),
                                             ["identify", "fake.chd"],
                                             DEFAULT_KNOWN=str(known_path))
            self.assertEqual(rc, 1)
            self.assertIn("Unknown build", out)

    def test_write_subcommands_refused_before_delegate(self):
        for cmd in ("extract", "tracks", "audio"):
            calls = []
            rc, _, err = self._run_with_stub(_stub_dcdisc(calls), [cmd, "fake.chd", "out"])
            self.assertEqual(rc, 2)
            self.assertIn("read-only", err)
            self.assertEqual(calls, [])

    def test_missing_submodule_is_clean_error(self):
        out, err = io.StringIO(), io.StringIO()
        with tempfile.TemporaryDirectory() as tmp, \
                patch.object(mkg_disc, "TOOLKIT", tmp), \
                redirect_stdout(out), redirect_stderr(err):
            rc = mkg_disc.main(["identify", "fake.chd"])
        self.assertEqual(rc, 1)
        self.assertIn("git submodule update --init", err.getvalue())

    def test_help_needs_no_disc_or_submodule(self):
        out, err = io.StringIO(), io.StringIO()
        with redirect_stdout(out), redirect_stderr(err):
            self.assertEqual(mkg_disc.main(["--help"]), 0)
        self.assertIn("identify", out.getvalue())
        with redirect_stdout(out), redirect_stderr(err):
            self.assertEqual(mkg_disc.main([]), 2)

    def test_committed_known_files_shape(self):
        data = json.loads((ROOT / "data" / "known-files.json").read_text(encoding="utf-8"))
        self.assertEqual(len(data["builds"]), 1)
        build = data["builds"][0]
        boot = build["boot_file"]
        self.assertEqual(len(boot["sha256"]), 64)
        self.assertEqual(boot["path"], "/1ST_READ.BIN")
        self.assertEqual(boot["load_address"], "0x8C010000")
        table = ROOT / "data" / build["file_table"]
        lines = table.read_text(encoding="utf-8").splitlines()
        self.assertEqual(lines[0], "lba\tsize\tsha256\tpath")
        rows = [line.split("\t") for line in lines[1:]]
        self.assertTrue(all(len(r) == 4 for r in rows))
        boot_rows = [r for r in rows if r[3] == "/1ST_READ.BIN"]
        self.assertEqual(len(boot_rows), 1)
        self.assertEqual(int(boot_rows[0][0]), boot["lba"])
        self.assertEqual(int(boot_rows[0][1]), boot["size"])
        self.assertEqual(boot_rows[0][2], boot["sha256"])


if __name__ == "__main__":
    unittest.main()
