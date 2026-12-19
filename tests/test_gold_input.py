"""Compile and run the keyboard and gamepad routing probe without SDL or game files."""

import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "katana-recomp/runtime"
CC = shutil.which(os.environ.get("CC", "clang" if os.name == "nt" else "cc"))


@unittest.skipUnless(CC and (RUNTIME / "play/kr_input.c").is_file(), "needs a C compiler and Katana")
class GoldInput(unittest.TestCase):
    def test_controls_reach_the_correct_peripheral_slots(self):
        env = {k: v for k, v in os.environ.items() if not k.upper().startswith("KR_")}
        with tempfile.TemporaryDirectory() as temp:
            exe = Path(temp) / ("input-probe.exe" if os.name == "nt" else "input-probe")
            files = [ROOT / "tests/input_probe.c", RUNTIME / "play/kr_input.c",
                     RUNTIME / "src/kr_maple.c", ROOT / "native/mkg_pad.c"]
            flags = ["-std=c11", "-I", RUNTIME / "include", "-I", RUNTIME / "play"]
            libs = ["-D_CRT_SECURE_NO_WARNINGS"] if os.name == "nt" else ["-lm"]
            subprocess.run([CC, *flags, *files, *libs, "-o", exe], cwd=temp, env=env, check=True, timeout=60)
            controls = [ROOT / "play" / file for file in ("controls.txt", "controls-2p.txt", "controls-2pads.txt")]
            subprocess.run([exe, *controls], cwd=temp, env=env, check=True, timeout=10)
