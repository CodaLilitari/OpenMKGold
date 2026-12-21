"""Unit tests for OpenMKGold lobby/relay server, enhanced menu/roster CSV, and setup GUI."""

import csv
from pathlib import Path
import socket
import struct
import sys
import unittest
from unittest.mock import Mock, patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import lobby_server  # noqa: E402


class LobbyRelayServerTests(unittest.TestCase):
    def test_departed_peer_does_not_stop_relay(self):
        server = lobby_server.LobbyRelayServer("127.0.0.1", 0)
        try:
            sock = Mock()
            packet = (b"KRNP", ("127.0.0.1", 7890))
            sock.recvfrom.side_effect = [ConnectionResetError(), packet, BlockingIOError()]
            with patch.object(server, "sock", sock), patch("select.select", return_value=([sock], [], [])):
                self.assertEqual(server.poll_once(), 0)
                self.assertEqual(server.poll_once(), 1)
        finally:
            server.sock.close()

    def test_announce_list_and_remove_room(self):
        srv = lobby_server.LobbyRelayServer("127.0.0.1", 0)
        try:
            host = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            guest = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            host.settimeout(2.0)
            guest.settimeout(2.0)
            try:
                # Host announces a room
                pkt = struct.pack(
                    "<4sBBHIHBBBBHQ28s",
                    b"MKLB", 1, 0, 0,
                    1999, 7845, 1, 2, 8, 1, 0, 0xCAFEBABE12345678,
                    b"OUTWORLD ARENA".ljust(28, b"\x00"),
                )
                host.sendto(pkt, ("127.0.0.1", srv.port))
                srv.poll_once(0.2)
                self.assertIn(1999, srv.rooms)
                self.assertEqual(srv.rooms[1999].room_name, "OUTWORLD ARENA")

                # Guest requests room list
                guest.sendto(struct.pack("<4sBBH", b"MKLB", 2, 0, 0), ("127.0.0.1", srv.port))
                srv.poll_once(0.2)
                reply, _ = guest.recvfrom(2048)
                self.assertEqual(reply[:4], b"MKLB")
                self.assertEqual(reply[4], 3)
                self.assertEqual(reply[5], 1)
                code, dport, rmode, delay, rb, players, _pad, ident, ip_b, name_b = struct.unpack_from(
                    "<IHBBBBHQ16s28s", reply, 8
                )
                self.assertEqual(code, 1999)
                self.assertEqual(dport, 7845)
                self.assertEqual(rmode, 1)
                self.assertEqual((delay, rb, players), (2, 8, 1))
                self.assertEqual(ident, 0xCAFEBABE12345678)
                self.assertEqual(ip_b.split(b"\x00", 1)[0], b"127.0.0.1")
                self.assertEqual(name_b.split(b"\x00", 1)[0], b"OUTWORLD ARENA")

                # Host removes room
                host.sendto(struct.pack("<4sBBHI", b"MKLB", 4, 0, 0, 1999), ("127.0.0.1", srv.port))
                srv.poll_once(0.2)
                self.assertNotIn(1999, srv.rooms)
            finally:
                host.close()
                guest.close()
        finally:
            srv.close()

    def test_udp_relay_forwards_krnp_between_host_and_guest(self):
        srv = lobby_server.LobbyRelayServer("127.0.0.1", 0)
        try:
            host = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            guest = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            host.settimeout(2.0)
            guest.settimeout(2.0)
            try:
                # Both register under room 4242 (host role=0, guest role=1)
                host.sendto(struct.pack("<4sIB3x", b"KRRL", 4242, 0), ("127.0.0.1", srv.port))
                guest.sendto(struct.pack("<4sIB3x", b"KRRL", 4242, 1), ("127.0.0.1", srv.port))
                srv.poll_once(0.2)
                srv.poll_once(0.2)

                # Guest sends KRNP HELLO -> host receives it verbatim via relay
                hello = b"KRNP\x01\x01\x00\x00ABCDEFGH"
                guest.sendto(hello, ("127.0.0.1", srv.port))
                srv.poll_once(0.2)
                got_at_host, _ = host.recvfrom(2048)
                self.assertEqual(got_at_host, hello)

                # Host sends KRNP WELCOME -> guest receives it verbatim via relay
                welcome = b"KRNP\x01\x02\x00\x00\x01\x02\x02\x00ABCDEFGH"
                host.sendto(welcome, ("127.0.0.1", srv.port))
                srv.poll_once(0.2)
                got_at_guest, _ = guest.recvfrom(2048)
                self.assertEqual(got_at_guest, welcome)
                self.assertEqual(srv.relayed_packets, 2)
            finally:
                host.close()
                guest.close()
        finally:
            srv.close()


class EnhancementsMetadataTests(unittest.TestCase):
    def test_enhancements_csv_entries_are_valid_and_unique(self):
        csv_path = ROOT / "native" / "enhancements-us-v1.006.csv"
        self.assertTrue(csv_path.is_file())
        with csv_path.open(encoding="utf-8") as fh:
            rows = list(csv.DictReader(fh))
        addrs = [int(r["address"], 16) for r in rows]
        funcs = [r["function"] for r in rows]
        self.assertEqual(len(addrs), len(set(addrs)))
        self.assertEqual(len(funcs), len(set(funcs)))
        # Main menu hooks + P1/P2 roster hooks
        self.assertIn("mkg_menu_init", funcs)
        self.assertIn("mkg_menu_nav", funcs)
        self.assertIn("mkg_roster_p1_confirm", funcs)
        self.assertIn("mkg_roster_p2_confirm", funcs)
        for a in addrs:
            self.assertGreaterEqual(a, 0x8C010000)
            self.assertLess(a, 0x8C400000)


if __name__ == "__main__":
    unittest.main()
