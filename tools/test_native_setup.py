#!/usr/bin/env python3
"""Run the launcher test from an isolated package. No game, network or real settings.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def exercise(executable, library=None):
    suffix = ".exe" if os.name == "nt" else ""
    with tempfile.TemporaryDirectory(prefix="MKG setup ") as tmp:
        stage = Path(tmp).resolve()
        if any((p / ".git").exists() for p in (stage, *stage.parents)):
            raise ValueError("Select a temporary directory outside Git")
        test = stage / ("test_setup" + suffix)
        shutil.copyfile(executable, test)
        test.chmod(0o755)
        (stage / "sdl3").mkdir()
        (stage / "play").mkdir()
        for profile in ("controls.txt", "controls-2p.txt", "controls-2pads.txt"):
            shutil.copyfile(ROOT / "play" / profile, stage / "play" / profile)
        (stage / "Good Disc.GDI").write_bytes(b"no game")
        (stage / "Wrong.chd").write_bytes(b"no game")
        (stage / ".fixture").touch()
        if library:
            shutil.copyfile(library, stage / "SDL3.dll")
        shutil.copyfile(test, stage / "sdl3" / ("OpenMKGold-game" + suffix))
        subprocess.run([test, "--test-root", "fixture"], cwd=stage, timeout=45, check=True)
        leftovers = [path.name for path in (stage / "game").iterdir()
                     if path.suffix in (".previous", ".new") or path.name.startswith("OpenMKGold-0")]
        if leftovers:
            raise ValueError(f"uncommitted setup files: {leftovers}")
        print("Passed disc check, four saved modes, rollback, preferences and update opt-in")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("test", type=Path, help="compiled tests/test_setup_tools.c")
    parser.add_argument("--dll", type=Path, help="path to SDL3.dll on Windows")
    args = parser.parse_args()
    exercise(args.test, args.dll)
