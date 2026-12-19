import tempfile
from pathlib import Path
import unittest

import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import gold_launcher  # noqa: E402


class TestGoldLauncher(unittest.TestCase):
    def test_build_options_text_defaults_and_flags(self):
        cfg = gold_launcher.LaunchConfig(
            install_dir=Path("/tmp/mkg-test"),
            scale=3,
            msaa=4,
            wide=True,
            fullscreen=True,
            vsync=False,
            mute=True,
            controls_2p=True,
            textures_dir=Path("/tmp/pack"),
            dump_textures_dir=Path("/tmp/dump"),
        )
        text = gold_launcher.build_options_text(cfg)
        self.assertIn("--bindings controls-2p.txt", text)
        self.assertIn("--scale 3", text)
        self.assertIn("--msaa 4", text)
        self.assertIn("--wide", text)
        self.assertIn("--fullscreen", text)
        self.assertIn("--no-vsync", text)
        self.assertIn("--mute", text)
        self.assertIn(f"--textures {cfg.textures_dir}", text)
        self.assertIn(f"--dump-textures {cfg.dump_textures_dir}", text)

    def test_control_profiles_preserve_gold_bindings_and_route_local_players(self):
        for mode in ("offline", "host", "join"):
            for local, pads in ((False, False), (True, False), (True, True)):
                with self.subTest(mode=mode, local=local, pads=pads):
                    cfg = gold_launcher.LaunchConfig(install_dir=ROOT, net_mode=mode,
                                                     controls_2p=local, two_gamepads=pads)
                    text = gold_launcher.build_options_text(cfg)
                    bindings = [line for line in text.splitlines() if line.startswith("--bindings ")]
                    expected = ["--bindings controls.txt"]
                    if mode == "offline" and local:
                        expected.append("--bindings controls-2pads.txt" if pads else "--bindings controls-2p.txt")
                    self.assertEqual(bindings, expected)

    def test_build_launch_command_offline_host_join(self):
        with tempfile.TemporaryDirectory() as td:
            d = Path(td)
            exe = d / "OpenMKGold"
            exe.write_bytes(b"")
            disc = d / "mkg.chd"
            disc.write_bytes(b"")

            off = gold_launcher.LaunchConfig(install_dir=d, disc_path=disc, net_mode="offline")
            self.assertEqual(gold_launcher.build_launch_command(off), [str(exe), str(disc)])

            host = gold_launcher.LaunchConfig(
                install_dir=d, disc_path=disc, net_mode="host", net_host_port=7845, net_delay=2, net_rollback=8
            )
            self.assertEqual(
                gold_launcher.build_launch_command(host),
                [str(exe), str(disc), "--host", "7845", "--input-delay", "2", "--rollback", "8"],
            )

            join = gold_launcher.LaunchConfig(
                install_dir=d, disc_path=disc, net_mode="join", net_join_addr="10.0.0.5:7845", net_rollback=8
            )
            self.assertEqual(
                gold_launcher.build_launch_command(join),
                [str(exe), str(disc), "--join", "10.0.0.5:7845", "--rollback", "8"],
            )

    def test_save_launcher_files(self):
        with tempfile.TemporaryDirectory() as td:
            d = Path(td)
            disc = d / "mkg.chd"
            disc.write_bytes(b"")
            cfg = gold_launcher.LaunchConfig(install_dir=d / "out", disc_path=disc, scale=2, msaa=4, wide=True)
            gold_launcher.save_launcher_files(cfg)
            opts = (d / "out" / "options.txt").read_text(encoding="utf-8")
            self.assertIn("--msaa 4", opts)
            self.assertIn("--wide", opts)
            self.assertEqual((d / "out" / "disc.txt").read_text(encoding="utf-8").strip(), str(disc.resolve()))


if __name__ == "__main__":
    unittest.main()
