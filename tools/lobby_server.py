#!/usr/bin/env python3
"""Clean-room UDP Lobby Directory & NAT-Friendly Rollback Relay Server for OpenMKGold.

Runs on a single UDP port (default 7847) with zero third-party dependencies and handles:
  1. Lobby Directory ("MKLB" packets):
     - ANNOUNCE (type 1): host registers/refreshes an open lobby room (code, name,
       direct UDP port, relay flag, input delay, rollback window, build identity).
     - LIST     (type 2): client requests active rooms -> server responds with
       ROOM_LIST (type 3) listing open rooms and their public host IP/port or relay code.
     - REMOVE   (type 4): host removes room immediately on cancel or match start.
     - Public lobby chat (types 5..8): poll for recent lines or post a message.
       Anyone using this server can read them. Names are chosen by clients.
       No chat is sent through the match relay or written to disk.
  2. Rollback UDP Relay ("KRRL" / "KRNP" packets):
     - KRRL (12 bytes): registers host (role=0) or guest (role=1) UDP endpoint for room_code.
     - KRNP (any size): forwarded verbatim between the paired host and guest endpoints.

Usage:
    python3 -B tools/lobby_server.py --bind 0.0.0.0 --port 7847

SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""

from __future__ import annotations

import argparse
from collections import deque, OrderedDict
from dataclasses import dataclass
import socket
import struct
import sys
import time

MKLB_MAGIC = b"MKLB"
KRRL_MAGIC = b"KRRL"
KRNP_MAGIC = b"KRNP"

MKLB_ANNOUNCE = 1
MKLB_LIST = 2
MKLB_ROOM_LIST = 3
MKLB_REMOVE = 4
CHAT_POLL, CHAT_POST, CHAT_HISTORY, CHAT_ACK = 5, 6, 7, 8
CHAT_HEADER = struct.Struct("<4sBBHI")  # MKLB, type, count/status, version 1, request ID
CHAT_LINE = struct.Struct("<12s60s")    # printable ASCII, NUL-padded
CHAT_LINES = 8
CHAT_TTL_SEC = 300
CHAT_RETRY_SEC = 10
CHAT_MAX_RECENT = 4096

ROOM_TTL_SEC = 18.0
RELAY_TTL_SEC = 45.0


@dataclass
class LobbyRoom:
    room_code: int
    room_name: str
    host_ip: str
    direct_port: int
    relay_mode: int
    delay: int
    rollback: int
    players: int
    identity: int
    owner: tuple[str, int]
    updated_at: float


@dataclass
class RelaySlot:
    host: tuple[str, int] | None = None
    guest: tuple[str, int] | None = None
    updated_at: float = 0.0


class LobbyRelayServer:
    def __init__(self, bind_addr: str = "0.0.0.0", port: int = 7847) -> None:
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.sock.bind((bind_addr, port))
        self.sock.setblocking(False)
        self.port = self.sock.getsockname()[1]
        self.rooms: dict[int, LobbyRoom] = {}
        self.relays: dict[int, RelaySlot] = {}
        self.endpoint_to_room: dict[tuple[str, int], tuple[int, int]] = {}
        self.relayed_packets = 0
        self.chat: deque[tuple[float, bytes]] = deque(maxlen=CHAT_LINES)
        self.recent: OrderedDict[tuple[str, int, int], float] = OrderedDict()
        self.last_post: dict[str, float] = {}

    def close(self) -> None:
        self.sock.close()

    def prune(self, now: float) -> None:
        self._prune_chat(now)
        stale_rooms = [k for k, r in self.rooms.items() if now - r.updated_at > ROOM_TTL_SEC]
        for k in stale_rooms:
            del self.rooms[k]
        stale_relays = [k for k, s in self.relays.items() if now - s.updated_at > RELAY_TTL_SEC]
        for k in stale_relays:
            slot = self.relays.pop(k)
            if slot.host:
                self.endpoint_to_room.pop(slot.host, None)
            if slot.guest:
                self.endpoint_to_room.pop(slot.guest, None)

    def _prune_chat(self, now: float) -> None:
        while self.chat and now - self.chat[0][0] >= CHAT_TTL_SEC:
            self.chat.popleft()
        while self.recent and now - next(iter(self.recent.values())) >= CHAT_RETRY_SEC:
            (ip, _, _), when = self.recent.popitem(last=False)
            if self.last_post[ip] == when:
                del self.last_post[ip]

    def _post(self, body: bytes, addr: tuple[str, int], request: int, now: float) -> int:
        name, text = (v.rstrip(b"\0").strip(b" ") for v in CHAT_LINE.unpack(body))
        if not text or any(c < 32 or c > 126 for c in name + text):
            return 1
        key = (*addr, request)
        if key in self.recent:  # Retry after a lost ACK. Don't duplicate the line.
            return 0
        if len(self.recent) >= CHAT_MAX_RECENT or now - self.last_post.get(addr[0], -1.0) < 1.0:
            return 2
        self.recent[key] = self.last_post[addr[0]] = now
        self.chat.append((now, CHAT_LINE.pack(name or b"PLAYER", text)))
        return 0

    def _chat_packet(self, data: bytes, addr: tuple[str, int], now: float) -> None:
        # A poll must be as large as the biggest possible history reply.
        count = CHAT_LINES if data[4] == CHAT_POLL else 1
        if len(data) != CHAT_HEADER.size + count * CHAT_LINE.size:
            return
        _, kind, param, version, request = CHAT_HEADER.unpack_from(data)
        if version != 1 or param:
            return
        self._prune_chat(now)
        body = data[CHAT_HEADER.size:]
        if kind == CHAT_POLL:
            if any(body):
                return
            reply = CHAT_HEADER.pack(MKLB_MAGIC, CHAT_HISTORY, len(self.chat), 1, request)
            reply += b"".join(line for _, line in self.chat)
        else:
            status = self._post(body, addr, request, now)
            reply = CHAT_HEADER.pack(MKLB_MAGIC, CHAT_ACK, status, 1, request)
        self.sock.sendto(reply, addr)

    def _encode_room_list(self, now: float) -> bytes:
        self.prune(now)
        active = sorted(self.rooms.values(), key=lambda r: r.updated_at, reverse=True)[:12]
        # Header: "MKLB" (4) + type=3 (1) + count (1) + reserved (2)
        # Each entry (64 bytes):
        #   room_code(u32), direct_port(u16), relay_mode(u8), delay(u8),
        #   rollback(u8), players(u8), pad(u16), identity(u64),
        #   host_ip(16 bytes NUL-padded), room_name(28 bytes NUL-padded)
        out = bytearray(struct.pack("<4sBBH", MKLB_MAGIC, MKLB_ROOM_LIST, len(active), 0))
        for r in active:
            ip_b = r.host_ip.encode("ascii", "ignore")[:15].ljust(16, b"\x00")
            name_b = r.room_name.encode("ascii", "ignore")[:27].ljust(28, b"\x00")
            out.extend(
                struct.pack(
                    "<IHBBBBHQ16s28s",
                    r.room_code & 0xFFFFFFFF,
                    r.direct_port & 0xFFFF,
                    r.relay_mode & 0xFF,
                    r.delay & 0xFF,
                    r.rollback & 0xFF,
                    r.players & 0xFF,
                    0,
                    r.identity & 0xFFFFFFFFFFFFFFFF,
                    ip_b,
                    name_b,
                )
            )
        return bytes(out)

    def handle_packet(self, data: bytes, addr: tuple[str, int], now: float | None = None) -> None:
        if now is None:
            now = time.monotonic()
        if len(data) < 4:
            return
        magic = data[:4]
        if magic == MKLB_MAGIC and len(data) >= 8:
            ptype = data[4]
            if ptype == MKLB_ANNOUNCE and len(data) >= 56:
                code, dport, rmode, delay, rb, players, _pad, ident, name_b = struct.unpack_from(
                    "<IHBBBBHQ28s", data, 8
                )
                name = name_b.split(b"\x00", 1)[0].decode("ascii", "replace").strip() or f"ROOM {code}"
                self.rooms[code] = LobbyRoom(
                    room_code=code,
                    room_name=name,
                    host_ip=addr[0],
                    direct_port=dport,
                    relay_mode=rmode,
                    delay=max(1, min(30, delay)),
                    rollback=min(30, rb),
                    players=max(1, min(2, players)),
                    identity=ident,
                    owner=addr,
                    updated_at=now,
                )
            elif ptype == MKLB_LIST:
                self.sock.sendto(self._encode_room_list(now), addr)
            elif ptype == MKLB_REMOVE and len(data) >= 12:
                (code,) = struct.unpack_from("<I", data, 8)
                room = self.rooms.get(code)
                if room and room.owner == addr:
                    del self.rooms[code]
            elif ptype in (CHAT_POLL, CHAT_POST):
                self._chat_packet(data, addr, now)
        elif magic == KRRL_MAGIC and len(data) >= 12:
            room_code, role = struct.unpack_from("<IB", data, 4)
            slot = self.relays.setdefault(room_code, RelaySlot())
            slot.updated_at = now
            if role == 0:
                if slot.host and slot.host != addr:
                    self.endpoint_to_room.pop(slot.host, None)
                slot.host = addr
                self.endpoint_to_room[addr] = (room_code, 0)
            else:
                if slot.guest and slot.guest != addr:
                    self.endpoint_to_room.pop(slot.guest, None)
                slot.guest = addr
                self.endpoint_to_room[addr] = (room_code, 1)
                # Mark lobby room full once guest pairs
                if room_code in self.rooms:
                    self.rooms[room_code].players = 2
                    self.rooms[room_code].updated_at = now
        elif magic == KRNP_MAGIC:
            mapping = self.endpoint_to_room.get(addr)
            if not mapping:
                return
            room_code, role = mapping
            slot = self.relays.get(room_code)
            if not slot:
                return
            slot.updated_at = now
            peer = slot.guest if role == 0 else slot.host
            if peer:
                self.sock.sendto(data, peer)
                self.relayed_packets += 1

    def poll_once(self, timeout: float = 0.05) -> int:
        import select

        r, _, _ = select.select([self.sock], [], [], timeout)
        count = 0
        now = time.monotonic()
        if r:
            while True:
                try:
                    data, addr = self.sock.recvfrom(2048)
                except (BlockingIOError, ConnectionResetError):
                    # Windows can report a departed UDP peer on the next
                    # receive. Keep the socket and the other rooms alive.
                    break
                self.handle_packet(data, addr, now)
                count += 1
        self.prune(now)
        return count

    def serve_forever(self) -> None:
        print(f"OpenMKGold Lobby & Relay Server listening on UDP port {self.port}", flush=True)
        try:
            while True:
                self.poll_once(0.1)
        except KeyboardInterrupt:
            pass
        finally:
            self.close()


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bind", default="0.0.0.0", help="bind IPv4 address (default: 0.0.0.0)")
    parser.add_argument("--port", type=int, default=7847, help="UDP port (default: 7847)")
    args = parser.parse_args(argv)
    LobbyRelayServer(args.bind, args.port).serve_forever()
    return 0


if __name__ == "__main__":
    sys.exit(main())
