"""Disc-free checks for the public lobby chat. All sockets bind to loopback only.

SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
import select
import socket
import struct
import unittest
from unittest.mock import patch

from tools import lobby_server as lobby


def header(kind, request, param=0, version=1):
    return struct.pack("<4sBBHI", b"MKLB", kind, param, version, request)


def line(name, text):
    return struct.pack("<12s60s", name, text)


class LobbyChat(unittest.TestCase):
    def setUp(self):
        self.server = lobby.LobbyRelayServer("127.0.0.1", 0)
        self.addCleanup(self.server.close)
        self.a, self.b = (socket.socket(socket.AF_INET, socket.SOCK_DGRAM) for _ in range(2))
        for client in (self.a, self.b):
            self.addCleanup(client.close)
            client.bind(("127.0.0.1", 0))
            client.settimeout(0.5)

    def send(self, client, packet, now=None):
        if now is None:
            client.sendto(packet, self.server.sock.getsockname())
            self.assertEqual(self.server.poll_once(0.5), 1)
        else:  # Inject monotonic times for rate and expiry checks without sleeping.
            self.server.handle_packet(packet, client.getsockname(), now)

    def post(self, client, request, entry, now=None, status=0):
        self.send(client, header(6, request) + entry, now)
        self.assertEqual(client.recv(2048), header(8, request, status))

    def history(self, client, expected, now=None):
        self.send(client, header(5, 0xFEDCBA98) + bytes(576), now)
        self.assertEqual(client.recv(2048), header(7, 0xFEDCBA98, len(expected)) + b"".join(expected))

    def test_two_clients_and_legacy_peers(self):
        self.history(self.b, [])
        entry = line(b"ABCDEFGHIJKL", b"x" * 60)
        self.post(self.a, 0xFFFFFFFF, entry)
        self.assertFalse(select.select([self.b], [], [], 0)[0])  # No push.
        self.history(self.b, [entry])
        self.send(self.a, b"MKLB\x01\0\0\0" + struct.pack("<IHBBBBHQ28s", 1234, 7845, 1, 2, 0, 1, 0, 42, b"ROOM"))
        self.send(self.b, b"MKLB\x02\0\0\0")
        self.assertEqual(self.b.recv(2048), b"MKLB\x03\x01\0\0" + struct.pack(
            "<IHBBBBHQ16s28s", 1234, 7845, 1, 2, 0, 1, 0, 42, b"127.0.0.1", b"ROOM"))
        self.send(self.a, b"MKLB\x04\0\0\0" + struct.pack("<I", 1234))
        self.assertFalse(self.server.rooms)
        for role, client in enumerate((self.a, self.b)):
            self.send(client, struct.pack("<4sIB3x", b"KRRL", 1234, role))
        self.send(self.b, b"KRNPmatch")
        self.assertEqual(self.a.recv(2048), b"KRNPmatch")
        self.history(self.a, [entry])
        self.assertEqual(self.server.relayed_packets, 1)

    def test_throttle_by_ip_retry_by_endpoint(self):
        msg = line(b"  ", b"Hello")
        self.post(self.a, 1, msg, 0)
        self.post(self.a, 1, msg, 0.1)
        self.post(self.b, 1, msg, 0.9, 2)
        self.post(self.b, 1, msg, 1)
        self.post(self.a, 1, msg, 2)
        self.history(self.b, [line(b"PLAYER", b"Hello")] * 2, 2)
        self.post(self.a, 1, msg, 10)
        self.history(self.b, [line(b"PLAYER", b"Hello")] * 3, 10)

    def test_count_age_and_state_limits(self):
        lines = [line(b"A", str(i).encode()) for i in range(10)]
        for i, entry in enumerate(lines):
            self.post(self.a, i, entry, i)
        self.history(self.b, lines[-8:], 9)
        self.history(self.b, lines[3:], 302)
        self.history(self.b, [], 309)
        self.assertFalse(self.server.last_post or self.server.recent)
        with patch.object(lobby, "CHAT_MAX_RECENT", 1):
            self.post(self.a, 1, lines[0], 310)
            self.post(self.b, 2, lines[1], 311, 2)
            self.post(self.b, 2, lines[1], 320)
        self.history(self.a, lines[:2], 320)

    def test_format_and_content_validation(self):
        entry = line(b"A", b"Hello")
        for kind, body in ((5, bytes(576)), (6, entry)):
            for packet in (header(kind, 1) + body[:-1], header(kind, 1) + body + b"\0",
                           header(kind, 1, version=2) + body, header(kind, 1, param=1) + body):
                self.send(self.a, packet, 0)
        self.send(self.a, header(5, 1) + bytes(575) + b"x", 0)
        self.assertFalse(select.select([self.a], [], [], 0)[0])
        for i, bad in enumerate((b"", b"    ", b"\t", b"\x7f", b"\xff", b"x\0y")):
            self.post(self.a, i, line(b"A", bad), 0, 1)
        self.post(self.a, 10, line(b"A\n", b"Hi"), 0, 1)
        self.history(self.b, [], 0)
        self.post(self.a, 11, entry, 0)
        self.history(self.b, [entry], 0)
