# 2-Player Online Rollback Netplay

OpenMKGold supports deterministic 2-player online Versus over UDP using Katana's rollback netplay engine (`katana-recomp/runtime/play/kr_net.c`). Both machines run the full recompiled game and exchange only 6-byte controller readings per frame, verified every 30 frames with 64-bit full-machine GAME state fingerprints (`kr_state_hash`).

## In-game `ONLINE` menu & lobbies

On Mortal Kombat Gold's Main Menu, select **`ONLINE`** (directly underneath **`TOURNAMENT`**) to open the in-window **Online Kombat Lobbies** GUI (`native/mkg_menu_online.c`):

- **Lobbies tab:** Automatically discovers hosts on your local network via UDP broadcast (`7846`) and queries the configured Lobby/Relay Server (`default 127.0.0.1:7847`). Highlight any open room and press `Enter`/`A` (or click) to join as Player 2 with matching delay and rollback settings.
- **Create Lobby tab:** Name your room, pick **Direct / LAN P2P** or **Relay Server (NAT-friendly)** with a 4-digit room code, set input delay (`1–12`) and rollback window (`0–16`), and host a 2-player match.
- **Direct Join tab:** Connect directly to any `HOST:PORT` or join a Relay room code.
- **Live ping badge:** While playing online, a subtle top-right pill displays your player slot and measured RTT (`ONLINE P1 18MS`).

### Running your own Lobby & NAT-friendly UDP Relay Server

```sh
python3 -B tools/lobby_server.py --bind 0.0.0.0 --port 7847
```

Both Lobby Directory (`MKLB`) and NAT-friendly UDP Rollback Relay (`KRRL`/`KRNP`) run on the same UDP port with zero third-party dependencies. You can also connect from the command line:

```sh
# Host (P1) via relay room 1999:
OpenMKGold "Mortal Kombat Gold (USA).chd" --relay SERVER_IP:7847 --room 1999 --relay-host --input-delay 2 --rollback 8
# Guest (P2) via relay room 1999:
OpenMKGold "Mortal Kombat Gold (USA).chd" --relay SERVER_IP:7847 --room 1999 --rollback 8
```

## Direct CLI host & join (P2P)

Player 1 (Host, Port A) opens a UDP port (forward it on your router for internet play; no forwarding needed on LAN):

```sh
OpenMKGold "Mortal Kombat Gold (USA).chd" \
    --bindings play/controls.txt \
    --host 7845 --input-delay 2 --rollback 8
```

Player 2 (Guest, Port B) joins with the host's IP and port:

```sh
OpenMKGold "Mortal Kombat Gold (USA).chd" \
    --bindings play/controls.txt \
    --join HOST_IP:7845 --rollback 8
```

- Both players must use the exact same US V1.006 disc and build (checked automatically on handshake via dispatch-table digest).
- Memory units (`--memory`) and `--load-state` are disabled online so both machines start from identical state.
- Presentation options (`--scale`, `--msaa`, `--wide`, `--textures`) do **not** affect deterministic game state, so a 16:9 MSAA 4× player and a 4:3 player stay 100% synchronized.
- You can also configure Host / Join matches visually from the desktop GUI launcher (`python3 -B tools/gold_launcher.py`).
- On the Character Select screen, Player 2 presses **Start** (`Enter` or gamepad Start) to join the Versus match.

## Measured verification on Mortal Kombat Gold

Tested live between two independent `OpenMKGold` processes over `127.0.0.1` UDP with simulated internet latency (`KR_NET_LAG=40:10`, ~105 ms RTT), `--input-delay 2`, `--rollback 8`, driving a full 6,900-frame 2-player Versus match (Cyrax on Port A vs Baraka on Port B in The Church, exchanging hits):

| Metric | Measured Result |
| --- | --- |
| Frames played | 6,900 (6,025/6,025 renders drawn) |
| Simulated round-trip latency | 105 ms (`KR_NET_LAG=40:10` on both peers) |
| Rollbacks executed | 12 rollbacks, 20 replayed frames (max 2 frames at once) |
| Stall frames waiting on peer | **0 frames** |
| Time-sync adjustments | 22 frames held back 3 ms |
| Average checkpoint cost | **0.11 ms** |
| Average rewind cost | **0.29 ms** |
| Safe-point fingerprint parity | **6,900 / 6,900 bit-identical** (`diff -q` clean, 0 desyncs) |
| Final Versus frame parity | **Byte-for-byte identical** (`cmp -s` clean) |
| UDP Relay Lobby verification (`tools/lobby_server.py`) | **2,700 / 2,700 bit-identical safe points, 0 desyncs** |

Reproduce anytime with:

```sh
KR_LIBFLAC=/usr/lib/x86_64-linux-gnu/libFLAC.so.14 \
python3 -B tools/check_play.py PATH/kr_play PATH/1ST_READ.BIN "/path/to/Mortal Kombat Gold (USA).chd" --online
```
