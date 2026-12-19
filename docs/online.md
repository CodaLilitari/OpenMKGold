# 2-Player Online Rollback Netplay

OpenMKGold supports deterministic 2-player online Versus over UDP using Katana's rollback netplay engine (`katana-recomp/runtime/play/kr_net.c`). Both machines run the full recompiled game and exchange only 6-byte controller readings per frame, verified every 30 frames with 64-bit full-machine GAME state fingerprints (`kr_state_hash`).

## In-game `ONLINE` menu & lobbies

Select **Online** below **Tournament** on the main menu. The choices follow the game's Options layout. Use Up and Down to move, Left and Right to change a value, A or Enter to select, and B or Escape to go back. Type on a highlighted text field to edit it. Backspace removes one character and Delete clears the field.

- **Find Lobby** searches the LAN over UDP port 7846 and queries the selected server. The table shows six rooms per page, up to twelve. Compare connection mode, room code, delay and rollback in frames, and occupied slots. Zero rollback means lockstep.
- **Create Lobby** lets you name a room, choose a direct port or relay code, and set input delay (1–12 frames) and rollback (0–16 frames). Select Host Match to start.
- **Direct Join** accepts a host and port or a relay code. Check the rollback setting before selecting Join Match.
- **Lobby Chat** opens the public conversation on the selected lobby server. The chat is shared by all visitors to that server.
- **Server** sets the lobby and relay address. The default is `127.0.0.1:7847`. Set `KR_LOBBY_SERVER` to choose an address when the menu opens.

Tab cycles through the four pages. F5 opens or refreshes Find Lobby while this menu is open. During online play, the upper right shows the player number and round-trip time or SYNC. See [the menu code](../native/mkg_menu_online.c) and [offline navigation tests](../tests/test_online.c).

### Browsing rooms

| Online Kombat | Find Lobby |
| --- | --- |
| ![Online Kombat menu with Find Lobby highlighted](screenshots/enhanced/online.png) | ![A selected room and its full name beneath the room table](screenshots/enhanced/lobbies.png) |

These [captures](screenshots/enhanced/README.md) use a loopback test server with twelve sample rooms. Enter your own lobby server address under **Server**.

Use Up and Down to browse every room, or Left and Right to jump between pages. The line below the list shows the full highlighted name. Press Enter or the south button to join as Player 2. With a mouse, click a different row to highlight it, then click **Join Match** or the highlighted row. A room showing **2/2** is full.

F5 keeps your place while the list updates. If the highlighted room disappears, the cursor moves to **Refresh**. From the first room, or from **Refresh** when the list is empty, press Up to reach the tabs. Use Left and Right to choose a tab, then confirm. To change the lobby server, go back to **Online Kombat** and edit **Server**.

### Lobby chat

![A local test conversation with the Say field selected](screenshots/enhanced/chat.png)

The example uses two test names. Everyone connected to the same lobby server can read messages.

The cursor starts on **Say**. Type a message and press Enter. On a gamepad, press Left or Right on an empty Say field to choose a greeting, challenge or reply. Use the south button to send. To change your display name, move up to **Name**. The default is PLAYER. Use the **Recent Messages** row to switch between the two pages of history.

Chat uses up to 12 printable ASCII characters for names and 60 for messages. Names are self-selected and messages are public and unencrypted. The [server](../tools/lobby_server.py) retains the last eight messages in memory for up to five minutes. It accepts one post per second per IP address. Players behind the same router can share that limit.

Run the updated lobby server to enable chat. A server without chat support leaves the normal room list available. If a send goes unconfirmed, check the history before retrying. The draft remains in the text field. Changing servers clears the draft.

The [client](../native/mkg_lobby_chat.h) polls only while this page is open, using a separate UDP socket to the configured server. Packets use MKLB types 5 through 8. Chat does not go to LAN broadcast, the relay peers, or rollback state. [Protocol tests](../tests/test_lobby_chat.py) exercise two clients alongside the original lobby and relay packets.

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
