# Online play

**[Play with a friend](../README.md#play-online)** · [Español](README.es.md) · [Português do Brasil](README.pt-BR.md) · [Français](README.fr.md)

Install [OpenMKGold v1.4.1](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.4.1) on both computers. Each player needs their own US V1.006 disc image. [Update both copies](updates.md) and choose the same Enhanced mode. You can use different textures, sound options and [movie settings](cinematics.md). Neither player needs to build HD packs to join a match.

**Choose the same engine on both computers** in [Setup](play.md#choose-how-to-play). For the native C port, both choose **Play Native Enhanced Port**. For the separate statically recompiled version, both choose **Play Enhanced Recomp**. Native and Recomp cannot join each other. The Windows ZIP size, picture and sound settings can differ.

Choose **Online** below **Tournament**. Leave **Rollback** at `8` and start with **Input Delay** at `2`. Both Windows packages support the [mirror costume rules](costumes.md#mirror-matches).

| Where are you playing? | Player 1 | Player 2 |
| --- | --- | --- |
| Same home network | **Create Lobby → Direct**, port `7845` | **Direct Join → Direct**, host's local IPv4 and port, e.g. `192.168.1.23:7845` |
| Different networks with incoming UDP available | **Create Lobby → Direct**, port `7845` | **Direct Join → Direct**, host's public IPv4 and port |
| Both can reach a shared relay | **Create Lobby → Relay**, agree on a code | **Direct Join → Relay**, same server and code |

Choose **Host Match** first, then **Join Match** on the second computer. See the [host and guest screenshots](../README.md#play-directly-with-a-friend).

## Rollback in v1.1.2

The v1.1.1 enhanced player could close near the main menu with `no rollback checkpoint`. [Update both players](updates.md) before starting a match. Keep old quick states with their original build. Early quick states can lack menu and roster data the updated player expects. VMU saves are unchanged.

The [menu](../native/mkg_menu_online.c), [roster and robot audio](../native/mkg_roster.c) register their state before the game creates rollback history. Registering a new block after that discarded the checkpoint history on the first menu visit. The [menu](../tests/test_online.c) and [roster](../tests/test_roster.c) tests exercise this with the shared runtime.

Two Linux players reached a fight using two frames of input delay, rollback 8 and `KR_NET_LAG=40:10`. Both direct and relayed sessions matched at all 6,730 recorded state checks per run. The direct guest rewound 12 times and the relay guest 14 times. A separate Windows direct check matched at all 5,390 state checks. All were loopback tests.

## After connecting

The game restarts on both PCs. Watch the top right for **SYNC**, then your player number and round-trip time. Player 1 presses Start, optionally changes [cyborg blood](#meat-and-cyborg-blood) in Options and selects **Arcade → 1 on 1 Kombat**. At **Select Your Fighter**, Player 2 presses **Start** (`Enter`). Pick your fighters with the bottom gamepad button, `J` or Space.

| Player 1 chooses 1 on 1 Kombat | Player 2 joins with Start |
| --- | --- |
| ![Player 1 ready with 1 on 1 Kombat highlighted](screenshots/enhanced/online-mode.png) | ![Player 2's screen with red 1 and green 2 cursors on the roster](screenshots/enhanced/online-select.png) |

## Choose the arena

Use **Start + Left/Right** (keyboard **Enter + Left/Right**) on the grid after P2 joins. Both players see the same [Kombat Zone](arenas.md). The Ladder and the Wind weather options work in direct and relay sessions. Release Start before choosing a fighter.

If you both [import The Skull from MK4 PC](arenas.md#import-the-skull-from-mk4-pc), the bar says **Auto - Skull Ready**. Hold Start and tap Left twice from Auto. With **Skull Off**, either player can still choose every Gold stage. No stage files are transferred.

With **two copies of v1.4.1**, hold Start and tap Left twice from Auto to choose [Drowned Line](arenas.md#from-drowned-line-to-cinder-row) or three times to start on **Cinder Row**. Add one tap if the bar says **Skull Ready**. Both rooms work with just Gold. The rooftop transition and oil setting are shared. Texture and sound packs stay local to each player.

## Extra fighters

**Both Enhanced modes** support [prototype costumes](prototype-costumes.md). Both players need the same build and Enhanced mode. Hold Start, tap Low Punch and release both. Wait for the turn, then repeat once on Cyrax or Kitana. Press Low Punch alone to confirm. No prototype disc or asset sharing is required.

**Smoke** and **Cyber Sub-Zero** are in the two outer cells of row five. Both are included with the Gold setup and work without an MK4 import. From the starting positions, tap Up twice to reach Smoke, then Left to wrap to Cyber Sub-Zero.

| Both outer cells selected | Direct match on The Skull |
| --- | --- |
| ![Online roster with Smoke and Cyber Sub-Zero selected](screenshots/enhanced/net-row-five.png) | ![Smoke fighting Cyber Sub-Zero on The Skull](screenshots/enhanced/net-skull-fight.png) |

- **Purple Smoke** takes one flip. Hold Start, tap Low Punch, release both and wait for the flip. Press Low Punch alone to confirm. Either player can flip twice for silver or three times for violet. If both players choose the same shade, P2 swaps between charcoal and silver or between dark purple and violet.
- For **Human Smoke**, select Hidden, release Select, then tap Up, Right, Right. On Smoke, press Block + Run together before the timer expires (`Q` + `E` on keyboard). See the [fighter guide](local-robots.md#human-smoke).

| Human Smoke vs purple Smoke | Relay match on The Ladder |
| --- | --- |
| ![Online versus art for both forms of Smoke](screenshots/enhanced/net-smoke-vs.png) | ![Human Smoke and purple Smoke on The Ladder](screenshots/enhanced/net-smoke-fight.png) |

The [special moves](local-robots.md#special-moves) work in direct and relay matches. Both players need the same enhanced build with the new move rules. The game checks the rules before play, even if neither player has The Skull. See the [two-client capture notes](screenshots/enhanced/README.md#smoke-and-cyber-sub-zero-special-moves).

External fighter modules stay local and require a matching module build for online sessions.

## Meat and cyborg blood

1. **Connect first.** Creating or joining a match restarts the game. Wait for P1 and P2 to appear on the respective screens, then have Player 1 press Start at the title screen.
2. **Choose the blood setting together.** Before starting Arcade, Player 1 can open **Options → Blood** and press Left or Right. **Cyborg Oil** is the default. **Cyborg Red** restores red blood. **Blood Disabled** turns blood off for everyone. The choice applies to both players for this online session.
3. Return to the main menu and start **Arcade → 1 on 1 Kombat**. Player 2 presses Start when the roster appears.
4. **Either player can choose [Meat](meat.md).** Highlight a fighter, hold Start and tap Low Punch. Release both, wait for the flip to finish and repeat until the red skull appears. Confirm with Low Punch alone. Use `Enter` + `J`, then `J` on the keyboard. On a pad, use Start/Menu and the bottom face button, then the bottom button alone. Both players can flip the same portrait at once.

The shortcut works on all 25 online portraits. Both players keep their chosen fighter's moves. With Cyborg Oil on, Cyrax, Sektor, Cyber Sub-Zero and every cyborg Smoke color bleed oil. Human Smoke and Meat bleed red when blood is enabled.

| Player 2 sees the shared setting | Both players have picked Meat |
| --- | --- |
| ![Cyborg Red in the connected Options menu](screenshots/enhanced/net-blood-options.png) | ![Both players on the online roster with Meat selected](screenshots/enhanced/net-meat-select.png) |

## Connection tests by version

### Native v1.4.1 on Windows x64

With revision `88ab4565b4e3205a`, the [station uppercut](handoff.md#v141-uppercut-sound) kept all 6,000 confirmed frames in sync in each of two matches on one PC. The [test](../tools/check_native_play.py) used input delay 1, rollback 8 and `KR_NET_LAG=40:10`. Both hosts had sound muted. The direct guest used original sound and the relay guest used HD sound and textures. Both matches logged the six new effects and Cyrax’s oil mark, with zero unmarked writes. All four confirmed traces had SHA-256 `dab0ba8341893fe68b1455c92ad0f92e3c6b54572525a7119af8a6d70ca21812` with lines joined by LF and no trailing newline.

Joining a v1.4.0 host stopped before frame 1 with **the host plays another build**. Update both installations even if you play with the sound off. The game tracks which audio channel to use next as part of the shared match state.

### Native v1.4.0 on Windows x64

The locally packaged Windows x64 build at revision `7e3eb344b792f5a6` ran [Drowned Line to Cinder Row](arenas.md#implementation-and-verification) on 30 December 2026. Baraka uppercut Cyrax through the ceiling. Both players confirmed the same 6,000 states over a direct connection and again over a local relay. In the first two runs, only the relay guest had HD textures enabled. It loaded 33 replacements with zero unreadable files.

| Local match | Host rollbacks | Guest rollbacks | Unmarked writes |
| --- | ---: | ---: | ---: |
| Direct | 10 | 18 | 0 |
| Relay with HD guest | 10 | 19 | 0 |
| Windows x64 HD host and Linux ARM64 guest | 10 | 0 | 0 |

[The script](../tools/check_native_play.py) used delay 1, rollback 8 and `KR_NET_LAG=40:10`. A third run used the Windows player with the HD texture pack and a Linux ARM64 headless guest under QEMU. A local pipe forwarded UDP between Windows and WSL. The host replayed 80 ticks and the guest never had to rewind. Both recorded the oil mark. All six confirmed traces had SHA-256 `bd95ffe3ecf8c0dc92346ed4d1f8c83095eac6dd8a90dc5070532a9ac4fe5dd6` with lines joined by LF without a trailing newline. Rollback counts vary with timing. The test checks agreement on one PC under simulated lag.

Joining the new host with the [public v1.3.1 Windows player](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.3.1) stopped at the handshake. The guest reported **the host plays another build**. Neither side recorded a gameplay state. If you see this message, update both installations and choose the same Enhanced mode.

### Native v1.3.0 on Windows and Linux

**Windows x64 and Linux x64 agreed on all 6,000 confirmed frames** in a direct match. We repeated the match on each system separately. All six histories matched, including after predicted input had to be corrected.

| Host and guest | Host rollbacks | Guest rollbacks | Unmarked writes |
| --- | ---: | ---: | ---: |
| Windows and Linux | 9 | 5 | 0 |
| Windows and Windows | 9 | 18 | 0 |
| Linux and Linux | 9 | 17 | 0 |

These were the [v1.3.0 downloads](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.3.0), verified against the published SHA-256 values. Both Windows ZIPs contain the same Native game and SDL binaries. The Windows player used the NVIDIA driver. The Linux player used Mesa software rendering under WSL2. A local pipe forwarded UDP packets between the two loopback interfaces for the mixed pair. This tests deterministic play on one computer. Internet latency and matchmaking are separate questions.

The [same inputs](../tools/check_native_play.py) ran with input delay 1, rollback 8 and `KR_NET_LAG=40:10` on both ends. Each outgoing packet was delayed by 40 ms plus up to 10 ms of jitter. The SHA-256 of each trace, joining the lines with LF and no trailing newline, was `e460ff2fb19db78a0c4b33bef299509816dee77e356116040f20035f4ca83a35`. The number of rollbacks can vary.

A fourth run paired the **Windows x64 download** with the **ARM64 Linux headless player** built from the same v1.3.0 tag. At `40:10` the host rolled back 9 times. The guest never needed to rewind. At `160:10`, the host rolled back 9 times and the guest 5 times. Both runs matched the same 6,000 confirmed states with zero unmarked writes. The guest ran under QEMU. The [processor comparison](native.md#compare-x86-64-and-arm64) covers ARM64 Linux, and the Mac package still needs a test on Apple hardware.

**The longer red rain match agreed on all 15,277 confirmed frames.** Purple Smoke fought Cyber Sub-Zero in Wind World. We used the Windows download as host with three different guests, one at a time. The Linux ARM64 player was built with Clang 21.1.8 and ran under QEMU. All six histories had SHA-256 `5cc8b53700295f94ce247e82df714e72fb9e1b313d3becc36452b8c072f8f869`, with the same line endings as above.

| Red rain guest | Windows host rollbacks | Guest rollbacks | Unmarked writes |
| --- | ---: | ---: | ---: |
| Windows x64 | 486 | 457 | 0 |
| Linux x64 | 554 | 13 | 0 |
| Linux ARM64 | 554 | 0 | 0 |

Run `python3 -B tools/check_native_play.py PLAYER DISC --case red-rain --lag 40:10` for the long match between two copies of one player. These reference hashes are for v1.3.0. Builds with newer game rules can have a different hash, so compare the two sides of the **same** build.

Separately, the [offline processor tests](handoff.md#native-netplay-on-x86-64-and-arm64-29-december-2026) agreed on 261,460 frame pairs across 17 scripted fights and another 310,360 across all 40 Classic finishers. The latter exercise the camera and debris effects with different compilers on each processor.

To repeat the same-platform test from this checkout, run `python3 -B tools/check_native_play.py PLAYER DISC --case direct --lag 40:10`. Use the path to the Native game executable for `PLAYER`. If the guest reports **the host plays another build**, update both players and select the same engine and rules. A Windows v1.2.1 guest connecting to a v1.3.0 host reported this before recording any game frames.

### Prototype costume check, 29 December 2026

**Match the build and engine before you connect.** In the development builds tested here, the [Enhanced rules identifier](../native/mkg_roster.c) ends in `08`. It ends in `06` in v1.3.0.

The [optional art](prototype-costumes.md#optional-versus-art-experiment) is local. In a match between lime Cyrax and MK4 Kitana, both players see Gold’s original masked Cyrax in lime. The player with the HD preview sees a different rendering of Kitana. Each player can choose the art independently.

We ran the [costume connection test](../tools/check_native_play.py) on Windows x64 with two Native Enhanced players on one PC. We tested direct play and a local relay with the built-in art, then repeated the two matches with the pack on just the host for direct play and just the guest for the relay. In all four matches the two players agreed on all **6,000 confirmed game states**. These four matches used loopback.

We also paired the Windows Native development player with the ARM64 Linux player under QEMU, using `KR_NET_LAG=40:10` and rollback 8. The guest confirmed that both costumes had loaded. The host replayed 128 frames in 16 rollbacks. The same 6,000 confirmed states matched the Windows-only runs. The v1.3.0 host separately refused an ARM64 guest with the new rules before the match began.

Run `python3 -B tools/check_native_play.py PLAYER DISC --case costumes` with a network-enabled Native player for the built-in checks. The confirmed-state trace for this build had SHA-256 `a50fc175a66714e5f1c5d816888c3b7bfe8ff7e1204ba50e66abf169573f7e5b`.

### Native finisher checks in v1.2.1

The native port uses the [same sine and cosine code](../engine/rotation.c) on each computer. Small differences in these values can change camera positions and the paths of flying debris, which are part of the state the two players compare.

We checked all 65,536 angles produced by [the camera](../port/camera_work.c) on Windows x64 and Linux x64. With the operating systems’ own math functions, at least one result differed at 1,647 angles when rounding to nearest and 1,623 when rounding toward zero. With the new functions, every result matched bit for bit in both modes.

We also ran [both finishers for each of the 20 original fighters](../tools/check_native_fighters.py) in the native Classic test player on each system. All 310,360 recorded state hashes matched at revision `74d00946ce868dfb`. These scripted offline runs check that the two systems agree. They do not measure network performance.

### Native connection check, 27 December 2026

Your picture and sound preferences can differ from your opponent's. The Windows x64 host ran Native Enhanced with [HD Pack picture and Disc Pack sound](hd-packs.md). The Linux x64 guest ran Native Enhanced with original picture and sound. They used the same native revision `735d932a5cf0352d` and the [two-player inputs](../tools/check_native_play.py) with input delay 1 and rollback 8. The host loaded 33 replacement textures and 36 local recordings. All loaded successfully, and the sound mixer needed no live reconstructions.

The players agreed on all 6,000 confirmed ticks. Both reported zero unmarked writes. The SHA-256 of the confirmed lines joined by LF was `e460ff2fb19db78a0c4b33bef299509816dee77e356116040f20035f4ca83a35`. The same-platform Windows and Linux tests returned this hash for direct and relay play too. The cross-platform test connected local endpoints through a pipe between Windows and WSL. It does not measure latency over the internet.

### Native connection check, 26 December 2026

A Windows x64 host and Linux x64 guest ran the same Native Enhanced revision (`e5f3d4756de9f299`). Both used the [two-player test inputs](../tools/check_native_play.py), input delay 1 and rollback 8. Both desktop players rendered the match. Local loopback endpoints exchanged packets through a pipe between Windows and WSL on one machine.

Both players confirmed all 6,000 gameplay states. Windows rolled back nine times and replayed 68 ticks. Linux rolled back once and replayed three ticks. Those counts depend on timing. The SHA-256 of the confirmed lines joined by LF was `e460ff2fb19db78a0c4b33bef299509816dee77e356116040f20035f4ca83a35` for both players. This measures simulation agreement on a local connection. Latency across two homes still needs a separate test.

### Development build connection checks

Two copies of the same Windows build played on one computer. Both used **Input Delay** 2 and **Rollback** 8. The tests used a local connection with simulated lag (`KR_NET_LAG=40:10`). In each match the two players agreed on all 5,645 state records after rollback and all 32 captures outside the latency display. [Compare the two Smoke mirrors](screenshots/enhanced/README.md#online-mirror-matches). Internet play across two homes remains untested for this build.

| Route | P1 and P2 picked | P1 and P2 in the fight | Rollbacks P1 / P2 |
| --- | --- | --- | ---: |
| Direct | Charcoal Smoke twice | Charcoal and silver | 11 / 20 |
| Relay | Dark purple Smoke twice | Dark purple and violet | 24 / 19 |
| Direct | Silver and violet Smoke | Silver and violet | 24 / 30 |
| Direct | Ice-blue Cyber Sub-Zero twice | Ice blue and blue | 15 / 26 |
| Relay | Human Smoke twice | Black and silver gloves and leggings | 18 / 20 |
| Direct | Silver Human Smoke and default Human Smoke | Silver and black gloves and leggings | 18 / 38 |

### Connection checks for v1.1.6

Two Windows players on one computer used rollback 8, two frames of input delay and simulated network lag. The direct test paired Smoke and Cyber Sub-Zero on The Skull. The relay test paired Human Smoke and purple Smoke on The Ladder with only one Skull import. Both sessions matched all 5,700 finalized game states and 32 sampled images per pair, excluding the ping display and local audio in the relay test. See the [capture notes](screenshots/enhanced/README.md#chest-launcher-fatalities).

### Connection checks for v1.1.5

We ran two Windows x64 players on one computer, with **Input Delay** 2, **Rollback** 8 and simulated network lag (`KR_NET_LAG=40:10`). Each row compares the complete `KR_STATE_HASHES` logs from both players after rollback. The [roster state](../native/mkg_roster.c) includes the two costume choices, blood option and particle marks. The [roster tests](../tests/test_roster.c) check that a rewind restores them.

| Connection | Scenario | Matching checks | Rollbacks P1 / P2 |
| --- | --- | ---: | ---: |
| Direct | Cyrax vs. Baraka, default oil | 5,740 / 5,740 | 26 / 20 |
| Direct | Meat on Scorpion vs. Cyrax, oil | 5,600 / 5,600 | 12 / 48 |
| Direct | Both players choose Meat on Cyrax and Sektor | 5,050 / 5,050 | 20 / 15 |
| Relay | Cyrax vs. Meat on Baraka, red | 6,830 / 6,830 | 36 / 31 |
| Relay | Meat on Scorpion vs. Cyrax, red | 6,490 / 6,490 | 12 / 63 |

[Compare oil and red on the same hit](screenshots/enhanced/README.md#online-meat-and-cyborg-blood). These tests used loopback connections. Performance over the internet also depends on the route and the players' computers.

## Arcade effects

The [arcade effects](arcade-effects.md) work online since v1.1.7. They are on by default when both players have them. Player 1 can turn them off for both in **Options → Arcade Effects**, after connecting and before starting Arcade.

The table below documents older versions. For v1.4.1, match the release and Enhanced mode on both machines. Picture, sound and movie settings can differ.

### Connection checks for v1.1.7

Each row is one match on The Prison with Explosive Kombat, through the first knockout and into the second round. Both players ran on one computer with **Input Delay** 2, **Rollback** 8 and simulated network lag (`KR_NET_LAG=40:10`). We compared the complete `KR_STATE_HASHES` logs of both players after rollback.

| Connection | Player 1 | Player 2 | Effects | Matching checks | Rollbacks P1 / P2 |
| --- | --- | --- | --- | ---: | ---: |
| Direct | Windows | Windows | On | 6,066 / 6,066 | 21 / 68 |
| Relay | Windows | Windows | On | 6,066 / 6,066 | 9 / 50 |
| Direct | Windows | Linux | On | 6,066 / 6,066 | 21 / 74 |
| Direct | Windows | Windows, v1.1.6 | Off | 6,066 / 6,066 | 10 / 59 |
| Direct | Windows, v1.1.6 | Windows | Off | 6,066 / 6,066 | 15 / 47 |

The Windows players ran under Wine 9 on Linux. Each was set up from the Full ZIP with its bundled Python and compiler: the published v1.1.6, and v1.1.7 as it was just before its release. These were loopback tests. The effects have not been tried between two homes yet.

v1.1.8 only changed the Linux package. Its game on Ubuntu 22.04 played the same match against v1.1.7 on Windows, each hosting once: 6,066 of 6,066 checks matched both times, with the effects on. [What else was checked](arcade-effects.md#what-was-checked)

## Connection help

- **Can't see Online?** Reopen [setup](play.md#one-time-setup) and select **Play Native Enhanced Port** on both machines.
- **Game closes near the main menu?** If `game/last-run.log` reports `no rollback checkpoint`, verify that both players launched the new installation. Unpacking over an existing folder can leave an old player in place. If both are still on v1.1.1, use **Rollback** `0` on both PCs until you can [update](updates.md).
- **Still waiting for your friend?** Check the address, port and **Connection** setting. In **Direct** mode, enter the address in **Host**. `127.0.0.1` only reaches your own PC. On a shared network, check the host's active connection in network settings or run `ipconfig` on Windows. Some guest Wi-Fi networks keep devices apart.
- **Connecting from different networks?** Direct play needs a route to UDP `7845` on the host PC. The host may need to allow the game through their firewall and forward that UDP port on their router. If forwarding is unavailable, use a [relay](#run-a-lobby-server). Share addresses privately.
- **No rooms listed?** Direct Join works without a listing. For LAN discovery, open **Find Lobby** on Player 2 before Player 1 chooses **Host Match**. The host sends an announcement on UDP `7846` when starting the room. **F5** refreshes the list, but it can miss that announcement.
- **Wrong player or no second cursor?** Player 2 presses **Start** in the game after connecting. Leave the normal single-player bindings in place on both PCs. Each person controls their own port. VMU saves and state loading are disabled online.

## In-game `ONLINE` menu & lobbies

Use Up and Down to move, Left and Right to change a value, A or Enter to select, and B or Escape to go back. Type on a highlighted text field to edit it. Backspace removes one character and Delete clears the field. Tab cycles through the four pages. F5 opens or refreshes Find Lobby while this menu is open.

- **Find Lobby** searches the LAN and queries the selected server. Each listing includes its connection mode, room code, delay, rollback and occupied slots. Joining a listing uses its advertised rollback setting.
- **Create Lobby** lets the host name a room and set a direct port or relay code, input delay (1–12 frames) and rollback (0–16 frames).
- **Direct Join** accepts a host address and port or a relay code.
- **Lobby Chat** opens the public conversation on the selected lobby server.
- **Server** sets the lobby and relay address. The default is `127.0.0.1:7847`. You can also set `KR_LOBBY_SERVER` before launching the game.

See the [menu code](../native/mkg_menu_online.c) and [navigation tests](../tests/test_online.c).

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

## Run a lobby server

If a friend already runs a server, ask for its IPv4 address and port and [join their relay](../README.md#use-a-relay). Only the person providing the server needs to run these commands.

On a computer both players can reach, open a terminal in the extracted package folder containing `tools`. Run the [included server](../tools/lobby_server.py) with Python and leave it running.

| System | Command |
| --- | --- |
| Windows PowerShell | `.\python\python.exe -B tools/lobby_server.py --bind 0.0.0.0 --port 7847` |
| Linux or macOS | `python3 -B tools/lobby_server.py --bind 0.0.0.0 --port 7847` |

The directory, chat and relay share UDP `7847`. The server operator must make this port reachable from both PCs. `0.0.0.0` tells the server to listen on all local interfaces. Players enter the server's reachable IPv4 address followed by `:7847` in **Online → Server**. Choose the same four-digit **Room Code** on both machines, for example `5632`. Room codes can appear in the directory. They are public.

## Direct CLI host & join (P2P)

After graphical setup, open a terminal in the package's `game` folder. Use the installed player. Each person runs one command. For direct play, replace `192.168.1.23` with the host's address. For relay play, replace `SERVER_IP` with the server's address. The commands use the same eight frames of rollback as the in-game default. The native player defaults to eight frames of rollback. For lockstep play, pass `--rollback 0` on both machines.

| System | Role | Direct command |
| --- | --- | --- |
| Windows | Host | `.\OpenMKGold-game.exe --host 7845 --input-delay 2 --rollback 8` |
| Windows | Guest | `.\OpenMKGold-game.exe --join 192.168.1.23:7845 --rollback 8` |
| Linux or macOS | Host | `./OpenMKGold-game --host 7845 --input-delay 2 --rollback 8` |
| Linux or macOS | Guest | `./OpenMKGold-game --join 192.168.1.23:7845 --rollback 8` |

| System | Role | Relay command |
| --- | --- | --- |
| Windows | Host | `.\OpenMKGold-game.exe --relay SERVER_IP:7847 --room 5632 --relay-host --input-delay 2 --rollback 8` |
| Windows | Guest | `.\OpenMKGold-game.exe --relay SERVER_IP:7847 --room 5632 --rollback 8` |
| Linux or macOS | Host | `./OpenMKGold-game --relay SERVER_IP:7847 --room 5632 --relay-host --input-delay 2 --rollback 8` |
| Linux or macOS | Guest | `./OpenMKGold-game --relay SERVER_IP:7847 --room 5632 --rollback 8` |

## Measured verification on Mortal Kombat Gold

**v1.1.1 enhanced player.** Two Linux processes on one computer reached a two-player fight over direct UDP and again through the bundled relay. Each run used two frames of input delay and rollback off. Both processes completed 6,730 frames and matched at all 6,619 recorded state checks in each run. The [captures](screenshots/enhanced/README.md#online-play-in-v111) show separate player numbers and ping times. These tests used loopback. They do not establish performance between two PCs over the internet.

On v1.1.1 with `--rollback 8`, both direct players stopped at frame 2,247 with `no rollback checkpoint` in both normal-speed and unthrottled tests. Use `0` in the menu or omit `--rollback` at the command line for v1.1.1 only.

### Earlier rollback benchmark

The earlier test below used a different build. It records a previous result with simulated latency.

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

The shorter automated rollback check uses the following command. It covers the setting that failed on the enhanced v1.1.1 player.

```sh
KR_LIBFLAC=/usr/lib/x86_64-linux-gnu/libFLAC.so.14 \
python3 -B tools/check_play.py PATH/kr_play PATH/1ST_READ.BIN "/path/to/Mortal Kombat Gold (USA).chd" --online
```
