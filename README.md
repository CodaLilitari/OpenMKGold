# OpenMKGold

**[Play online with a friend](#play-online)** · [Español](docs/README.es.md) · [Português do Brasil](docs/README.pt-BR.md) · [Français](docs/README.fr.md)

**[Download OpenMKGold for Windows, Linux or macOS](https://github.com/CodaLilitari/OpenMKGold/releases/latest)** · [Setup help](docs/play.md) · [Update an existing installation](docs/updates.md)

> [!IMPORTANT]
> **Download OpenMKGold only from the official [release assets](https://github.com/CodaLilitari/OpenMKGold/releases).** Never disable antivirus or run unsolicited commands or scripts from replies. Use the **…** menu on a deceptive comment to report it to GitHub.
>
> [Having trouble with setup?](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml) Tell us what happened and at which step. Include your OS, release and filename, Python and compiler versions if known, and any antivirus detection name. Share only the first error line with personal details removed. Never upload your disc image, game files or full log.

Play **Mortal Kombat Gold** (Eurocom and Midway, 1999) with your own Dreamcast **US V1.006** disc image (Redump Rev 1, `T-9701N`). The **one-time setup window** lets you pick your `.chd` or `.gdi` and choose display settings. The launcher checks the disc's boot file and builds the player automatically. No Dreamcast BIOS is required.

OpenMKGold aims to run natively on the PC using assets from your own disc. The current build uses [katana-recomp](https://github.com/CodaLilitari/katana-recomp) to translate the Dreamcast executable into C on your computer. The [roadmap](#roadmap) explains how the project will replace that code and the hardware models in stages.

[What’s been enhanced vs retail?](#whats-been-enhanced-vs-retail) · [What’s new in this release?](#whats-new-in-this-release) · [Arcade effects](#arcade-effects) · [Kombat Zones](docs/arenas.md) · [Move list](docs/local-robots.md#special-moves) · [Changelog](CHANGELOG.md)

## First launch

**On Windows, [download the Full ZIP](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-windows-x64-full.zip)** for the simplest setup. It includes Python and the C compiler. You can set up the game offline without installing development tools or changing `PATH`.

Each [v1.1.8 package](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.8) includes the graphical launcher, SDL3 and the matching Katana toolkit. You need OpenGL 3.3 graphics support and your own disc image. The automatic source archives on GitHub omit the launcher executable.

| Your computer | v1.1.8 download | Required for setup | Launcher |
| --- | --- | --- | --- |
| Windows x64 **Full** | [Download Full ZIP](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-windows-x64-full.zip) | Python and LLVM-MinGW Clang included | `OpenMKGold.exe` |
| Windows x64 **Smaller** | [Download Smaller ZIP](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-windows-x64.zip) | Python included. Requires x64 MinGW-w64 GCC with `gcc` on `PATH` | `OpenMKGold.exe` |
| Linux x64 | [Download linux-x64.tar.gz](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-linux-x64.tar.gz) | glibc 2.35 or newer, as on Ubuntu 22.04. Python 3.10+ (`python3`) and GCC or Clang available as `cc` | `OpenMKGold` |
| Mac with Apple silicon | [Download macos-arm64.tar.gz](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-macos-arm64.tar.gz) | Python 3.10+ (`python3`) and Clang from Xcode Command Line Tools | `OpenMKGold` |

1. **Unpack the entire download** into a new writable folder outside any Git checkout. Keep the folders beside the launcher, including `python` on Windows and `toolchain` in Full.
2. **Open the launcher** at the top of that folder. On Linux or macOS you can run `./OpenMKGold` from that folder.
3. **Check Tools** tests Python and the compiler without reading your disc. This step is optional. Setup runs the same checks automatically.
4. Choose **Browse Disc Image** or drag your image into the window. For GDI, keep the track files in their original locations.
5. Keep the defaults or adjust the display settings. Leave **Online & Extra Fighters** on for the expanded roster and online menu. Automatic update checks are off by default.
6. Click **Extract Assets & Complete One-Time Setup**. Keep the window open for a few minutes while setup builds the local player and starts the game.

[![OpenMKGold one-time setup with Browse for Python, Check Tools and Open Setup Log](docs/screenshots/setup-gui.png)](docs/play.md#one-time-setup)

**If setup stops**, click **Open Setup Log** and look for the first error. Each check or setup replaces `game/setup.log`. [Setup help](docs/play.md#one-time-setup) covers Python, the compiler and what to share safely.

**Next time**, open the same launcher to play. Keep the image where it is. To reopen the setup window, use `.\OpenMKGold.exe --setup` in Windows PowerShell or `./OpenMKGold --setup` on Linux or macOS from the package folder. See [how to change update checks without rebuilding](docs/updates.md#check-for-updates).

**Upgrading on Windows?** Updaters through v1.1.3 select the smaller ZIP. To switch to Full, [install in a fresh folder and transfer your VMU saves](docs/updates.md#coming-from-v100). Starting with v1.1.4, [updates](docs/updates.md#check-for-updates) keep your package choice. Keep quick states with their original player.

[Controls](docs/controls.md) · [Online play](docs/online.md) · [Extra fighters](docs/local-robots.md) · [MCP tools](docs/agent.md) · [Developer setup](#developer-setup)

## What's been enhanced vs retail?

Leave **Online & Extra Fighters** on in [one-time setup](docs/play.md#one-time-setup) for the expanded menus, roster and move sets. Turn it off for the original character grid and local game menus. You can still choose your display settings in setup.

| Feature | Dreamcast Gold | OpenMKGold |
| --- | --- | --- |
| Multiplayer | Two players on one console | Local versus plus [direct and relay matches](#play-online) with rollback, lobbies and chat |
| Character select | 20 portraits with secret selections | 25 visible portraits, including Goro, Noob Saibot, Sektor, Smoke and Cyber Sub-Zero. [Human Smoke](docs/local-robots.md#human-smoke) is hidden. |
| Costumes and blood | Meat unlocks through Group mode | The [Meat costume](docs/meat.md) is also a portrait flip away. Choose cyborg oil, red blood or no blood in **Options → Blood**. |
| Arenas | Standard stage rotation and Kombat Kodes | [Pick a Kombat Zone](docs/arenas.md) before a versus match or in Practice. **Auto** keeps the usual selection. |
| Arcade effects | The arcade's explosion flash, organs, blood on the lens, thrown winner and more never appear | [Back in the game](#arcade-effects) and on by default, with a switch in **Options → Arcade Effects** |
| Display and input | Dreamcast video output and controller | Higher rendering resolutions, widescreen, anti-aliasing, [keyboard and modern gamepad controls](docs/controls.md) |

## Arcade effects

The arcade's Mortal Kombat 4 had effects that Gold lost on its way to the Dreamcast. Seven of them are back: the explosion flash, the organs, the winner blown off his feet, blood on the lens, Raiden's lightning, steam in The Prison and the glitter on Sub-Zero's ice clone. Nearly all of it was still on the disc, unused.

**They are on by default** with **Online & Extra Fighters**. To turn them off, open **Options → Arcade Effects**. [How they work and what was checked](docs/arcade-effects.md)

> [!WARNING]
> This clip contains flashing lights. So does the game while the effects are on.

https://github.com/user-attachments/assets/9621a128-35a0-4ddc-ba06-ee6400353bcc

From top to bottom: the arcade game, Gold without the effects, and Gold with them. The knockout and Raiden's pose are matched frame for frame.

## What's new in this release?

**v1.1.8** fixes the Linux download. Up to v1.1.7 it did not open on Ubuntu 24.04 and other systems with glibc older than 2.43. The game itself is unchanged, so Windows and Mac players on v1.1.7 can stay there.

**v1.1.7** brought back [the arcade's effects](#arcade-effects). Both players need v1.1.7 or newer to see them online.

- **Set off an explosion.** In a two-player match, both players press **Block** five times on the versus screen (Kombat Kode `050-050`). Then win a round. The scene flashes, organs fly and the blast knocks the winner over too.
- **Look for the others.** Blood splatters across the lens, Raiden darkens the arena in his victory pose, steam drifts through The Prison and light plays over Sub-Zero's ice clone.
- **Turn them off** in **Options → Arcade Effects** if flashing pictures can harm you or someone watching. Online, Player 1 sets this for both players after connecting.
- **Is your friend still on v1.1.6?** You can play each other. The effects stay off for both of you until they update.

**v1.1.6** brought all 25 portraits online.

- **Try the new [special moves](docs/local-robots.md#special-moves).** Both Smokes vanish in silver mist. Cyborg Smoke fires a three-pronged harpoon on a rope. Cyber Sub-Zero trades the ice clone for a freeze bomb. Both robots have a teleport uppercut.
- **Catch a jumping opponent** with Cyrax, Sektor, cyborg Smoke or Cyber Sub-Zero. Press **Down, Forward + Block**, then **Low Punch** when you reach them in the air.
- **Watch the armor open** for missiles, nets, bombs and harpoons, including alternate costumes, [Sektor’s compactor and Cyrax’s bomb barrage](docs/local-robots.md#chest-launchers). Smoke and Reptile also have smoother invisibility effects.
- **Choose the stage.** With both cursors active, hold Start and tap Left from Auto for The Ladder. Tap Right from Auto to cycle through Wind World’s normal rain, red rain and dry weather.
- **[The Skull](docs/arenas.md#import-the-skull-from-mk4-pc)** is an optional import from your own MK4 PC copy. Online it appears only when both players have a valid import. Everyone can use the expanded roster without MK4.

| Cyborg Smoke’s harpoon | The Ladder |
| --- | --- |
| ![A three-pronged harpoon trails a rope from Smoke’s open chest](docs/screenshots/enhanced/harpoon-flight.png) | ![The Ladder under a moonlit sky](docs/screenshots/enhanced/zones-ladder.png) |

[What changed in each release](CHANGELOG.md)

## In development

The [costume changes](docs/costumes.md) below are in the development build after v1.1.8. Both players can flip the same portrait together and select any of the 57 retail outfits. Gray and purple cyborg Smoke each have a second shade. If both players pick the same shade, P1 keeps it and P2 gets its partner.

| Both picked charcoal | Both picked dark purple |
| --- | --- |
| ![P1 wears charcoal and P2 wears silver after choosing the same gray Smoke](docs/screenshots/enhanced/mirror-gray.png) | ![P1 wears dark purple and P2 wears violet after choosing the same purple Smoke](docs/screenshots/enhanced/mirror-purple.png) |

## Play online

**Both players** need v1.1.7 or newer and the US V1.006 disc revision. Keep **Online & Extra Fighters** on in [setup](docs/play.md#one-time-setup). Start the game and select **Online** just below **Tournament**. Use Up and Down to move, Left and Right to change a setting, **Delete** to clear a text field and **Enter** to confirm.

**Playing a release?** Use v1.1.8 or v1.1.7 on both computers. For the new costumes, use the same development build on both sides. Leave **Rollback** at `8` for a first match. This includes [the v1.1.2 fix for a crash near the main menu](docs/online.md#rollback-in-v112).

### Play directly with a friend

1. **Player 1 shares their address privately.** On the same Wi-Fi or wired network, find the host's local IPv4 address in network settings or under the active adapter in `ipconfig` on Windows. Over the internet, use the host's public IPv4 address if UDP port `7845` can reach their PC. Otherwise use a [shared relay](#use-a-relay).
2. **Player 1 hosts.** Choose **Create Lobby**. Leave **Connection** on **Direct**, **Port** at `7845` and **Input Delay** at `2`. Leave **Rollback** at `8` and choose **Host Match**. Wait for Player 2.
3. **Player 2 joins.** Choose **Direct Join → Direct**. Highlight **Host**, press **Delete** and type Player 1's address followed by `:7845`. For example, if their address is `192.168.1.23`, enter `192.168.1.23:7845`. Leave **Rollback** at `8` and choose **Join Match**.

| Player 1 · Create Lobby | Player 2 · Direct Join |
| --- | --- |
| ![Direct host on port 7845 with delay 2 and rollback 8](docs/screenshots/enhanced/host.png) | ![Example host address 192.168.1.23:7845 with rollback 8](docs/screenshots/enhanced/join.png) |

### Start the fight

The game restarts to connect. Look for **P1** or **P2** and a ping in the top right. **Player 1** presses Start at the title screen.

To change the blood setting for both players, Player 1 can now open **Options → Blood** and press Left or Right. The default is **Cyborg Oil**. **Options → Arcade Effects** works the same way and starts on. [Set these after connecting](docs/online.md#meat-and-cyborg-blood) because the game restarts when you connect.

Player 1 chooses **Arcade → 1 on 1 Kombat** with `J` or the gamepad's bottom button. At **Select Your Fighter**, **Player 2 presses Start** (`Enter` on the keyboard). Once both cursors appear, pick your fighters. To [play as Meat](docs/meat.md), hold Start and tap Low Punch. Release both and wait for each flip to finish. Repeat until the skull appears, then press Low Punch alone. This also works after joining a relay room.

**Stage select** — Once both cursors appear, hold **Start** and tap **Left** or **Right**. From **Auto**, tap Left for **The Ladder**, or Right once for **Wind World**, twice for **Red Rain** and three times for **No Rain**. Either player can choose. Both players can also [import The Skull](docs/arenas.md#import-the-skull-from-mk4-pc) from their own MK4 PC copies. When the bar says **Skull Ready**, tap Left twice from Auto.

### Use a relay

Ask the organizer for the server address or [run the included lobby server](docs/online.md#run-a-lobby-server). Both players enter its address and port under **Online → Server**. The default `127.0.0.1:7847` points to your own PC. There is no public server selected by default.

1. **Player 1** opens **Create Lobby**, changes **Connection** to **Relay**, picks a **Room Code** such as `5632`, leaves **Rollback** at `8` and chooses **Host Match**.
2. **Player 2** opens **Direct Join**, changes **Connection** to **Relay**, enters the same code, checks **Server**, leaves **Rollback** at `8` and chooses **Join Match**. Then [start the fight](#start-the-fight).

**Empty room list?** On the same network, Player 2 can open **Find Lobby** before Player 1 hosts. If the room never appears, use **Direct Join**. [Browsing rooms](docs/online.md#browsing-rooms) · [Public lobby chat](docs/online.md#lobby-chat) · [Connection help](docs/online.md#connection-help)

## Screenshots

| Local character select | Cyber Sub-Zero vs. Smoke |
| --- | --- |
| ![Fifth row with Smoke, Goro, Noob Saibot, Sektor and Cyber Sub-Zero](docs/screenshots/enhanced/roster.png) | ![Blue Cyber Sub-Zero faces purple Smoke on the versus screen](docs/screenshots/enhanced/versus.png) |
| Frost and smoke in combat | Smoke on the arcade ladder |
| ![Cyber Sub-Zero with frost and Smoke with rising vapor in the arena](docs/screenshots/enhanced/robot-fight.png) | ![Charcoal Smoke climbs the arcade tower beside the original CPU opponents](docs/screenshots/enhanced/ladder-charcoal.png) |
| Hidden Human Smoke | Human Smoke vs. cyborg Smoke |
| ![Human Smoke selected through Hidden](docs/screenshots/enhanced/human-select.png) | ![Gray Human Smoke fights the purple cyborg](docs/screenshots/enhanced/human-smoke.png) |
| Meat on character select | Meat vs. Baraka |
| ![Scorpion's tile showing Meat after three flips](docs/screenshots/enhanced/meat-select.png) | ![Meat in a guard stance facing Baraka](docs/screenshots/enhanced/meat-versus.png) |
| Find Lobby | Lobby Chat |
| ![Six demo rooms with connection mode, code, delay, rollback and player count](docs/screenshots/enhanced/lobbies.png) | ![Demo lobby conversation with the Say field selected](docs/screenshots/enhanced/chat.png) |

[Full gallery and capture notes](docs/screenshots/enhanced/README.md) · [Arcade portraits](docs/local-robots.md#arcade-ladder)

The lobby screenshots use test rooms and messages on a local server.

## Playing the game

- **Character select** keeps the original twenty portraits. Goro, Noob Saibot and Sektor occupy the middle of the fifth row. **Smoke** and **Cyber Sub-Zero** occupy the outer cells both locally and [online](docs/online.md#extra-fighters). There is also a [secret Human Smoke selection](docs/local-robots.md#human-smoke). Turn off **Online & Extra Fighters** in setup for the original menu and grid.
- **[Meat](docs/meat.md)** is an extra costume for all 25 portraits locally and online with **Online & Extra Fighters** enabled. Hold Start, tap Low Punch and release both. Wait for each flip to finish and repeat until the red skull appears. Press Low Punch alone to confirm. The original 20-win Group unlock still works.
- **[Special moves](docs/local-robots.md#special-moves)** include gray-mist invisibility for both Smokes, a chest harpoon for cyborg Smoke, a freeze bomb for Cyber Sub-Zero and a teleport uppercut for both robots. All four cyborgs share Cyrax’s air throw in enhanced play. [Opening chest armor](docs/local-robots.md#chest-launchers) also appears on Cyrax’s net and bombs and Sektor’s missiles.
- **[Costumes](docs/costumes.md)** use the standard portrait flip. Hold **Start**, tap **Low Punch**, then release both and wait for the turn to finish. Repeat to browse or press Low Punch alone to confirm. In the development build, Smoke cycles through **charcoal → dark purple → silver → violet → Meat**. Matching picks give P2 the other shade in that pair. In v1.1.8, the second flip goes straight to Meat.
- **Options → Blood** lets you choose oil or red for cyborgs locally and online, or disable blood for everyone. [See which fighters use oil](docs/local-robots.md#cyborg-blood).
- **Options → Arcade Effects** turns the [arcade effects](#arcade-effects) off and on. Online, Player 1 sets this for both players after connecting.
- [Online Kombat](#play-online) supports direct connections, relay rooms and [public lobby chat](docs/online.md#lobby-chat) with typed messages or gamepad quick replies.
- **Local controls** support a keyboard, one gamepad, keyboard versus gamepad or two gamepads. On layouts with `^` left of `1`, [the binding aliases](docs/controls.md#keyboard-layouts) let you use that key.
- **Offline automation** uses a separate local player. The [MCP server](docs/agent.md) can read the roster, step two controllers and capture frames.

## Developer setup

OpenMKGold is a native PC port. [katana-recomp](https://github.com/CodaLilitari/katana-recomp) translates Eurocom's SH-4 executable (`1ST_READ.BIN`, 8,019 functions) into C ahead of time. OpenMKGold replaces the file, save and controller libraries with native code, and is rewriting the game's own code in C, [one routine at a time](docs/port.md).

For a source build, install Python 3.10 or newer, a C compiler and SDL3 development files. Keep generated files outside your checkout. If you already have the source, run `git submodule update --init --recursive` after pulling changes. See the [Windows source build](docs/play.md#windows-setup) for the SDL3 package.

The following examples use a Unix shell.

```sh
git clone --recurse-submodules https://github.com/CodaLilitari/OpenMKGold.git
cd OpenMKGold

# Identify and verify your Mortal Kombat Gold (US V1.006, T-9701N) disc image
python3 -B tools/mkg_disc.py identify "/path/to/Mortal Kombat Gold (USA).chd"

# Launch the desktop GUI launcher (disc picker, build, HD/MSAA/16:9, online rollback)
python3 -B tools/gold_launcher.py

# Build directly from the command line with 16:9 and 4x MSAA
python3 -B tools/build_gold.py "/path/to/Mortal Kombat Gold (USA).chd" --out /tmp/openmkgold-dist --scale 2 --msaa 4 --wide

# Play (loads options.txt, controls.txt, saves/, and disc.txt automatically)
/tmp/openmkgold-dist/OpenMKGold

# Local 2P Versus (Keyboard = P1, Gamepad = P2)
/tmp/openmkgold-dist/OpenMKGold --bindings /tmp/openmkgold-dist/controls-2p.txt

# Two local gamepads
/tmp/openmkgold-dist/OpenMKGold --bindings /tmp/openmkgold-dist/controls-2pads.txt

# Direct online play with a manually built player (one command per PC)
/tmp/openmkgold-dist/OpenMKGold --host 7845 --input-delay 2
/tmp/openmkgold-dist/OpenMKGold --join HOST_IP:7845
```

On WSL/Linux with `cdfl`-compressed CHD tracks, export `KR_LIBFLAC=/usr/lib/x86_64-linux-gnu/libFLAC.so.14` (or install your distro's `libflac`). On Windows, pass `--sdl PATH/TO/SDL3-devel` to `tools/build_gold.py`.

## Runtime and verification

- **Native `gdFs` 1.07B files library ([`docs/files.md`](docs/files.md)):** All 35 Shinobi 1.43 file-system functions replaced natively (`native/files-us-v1.006.csv`, `native/mkg_files.c`). Call-by-call shadow verification across all 7 scripted cases (`logos`, `title`, `options`, `practice`, `arcade`, `versus`, `combat`): **2,467,813 calls compared, 0 differences**; **0 GD-ROM drive calls** in native builds.
- **Native VMU `bu*` saves library ([`docs/saves.md`](docs/saves.md)):** All 15 Shinobi 1.43 backup functions replaced natively (`native/backup-us-v1.006.csv`, `native/mkg_backup.c`). Verified by `tools/check_saves.py` across **Save, Load, and Erase** (`MKGOLD___SYS`, 5 blocks): **100% byte-for-byte identical 128 KiB `A1.bin`** to baseline with **0 Maple storage bus frames**.
- **Native Shinobi 1.43 controller library ([`docs/controls.md`](docs/controls.md)):** All 5 `pd*` peripheral functions replaced natively (`native/pad-us-v1.006.csv`, `native/mkg_pad.c`) via `kr_maple_port_read`. Combined with native files and saves, OpenMKGold runs with **0 GD-ROM calls, 0 Maple storage frames, and 0 Maple controller DMA frames**.
- **Full 3-layer audio ([`docs/sound.md`](docs/sound.md)):** `MANATEE.DRV` stereo PCM16 Sofdec movie soundtracks, `AUDIO64.DRV` v1.80c.2 ADPCM fight SFX & announcer voices, and all 50 Red Book CD-DA music tracks streamed directly from `.chd`.
- **True 16:9 widescreen, hardware MSAA, HD scaling, texture packs & save states ([`docs/play.md`](docs/play.md)):** Direct `.chd` player mode with `--scale N` (1280×960 / 1708×960 / 2562×1440), hardware `--msaa 2|4|8`, unstretched `--wide` 16:9 3D arenas with centered 4:3 HUD (verified bit-identical `KR_STATE_HASHES` to 4:3), `--dump-textures` / `--textures` replacement packs, and `F5`/`F9` save states + dirty-page rewind (`0` unmarked pages across 40 replayed safe points).
- **Two-player matches.** [Local controls](docs/controls.md) support keyboard, gamepad and fight sticks. The enhanced player reached a fight over direct UDP and through a relay with [rollback enabled on both players](docs/online.md#meat-and-cyborg-blood). Testing used two copies on the same machine.
- **Expanded symbol map (`symbols/mkg_us_v1.006.csv`):** **295 confirmed symbols** spanning Shinobi 1.43 `gdFs*`/`bu*`/`syChain*`/`pd*`, Kamui 1.10, Audio64 `ac*`/`am*`, Sofdec `mw*`, and Eurocom MK Gold game functions (with shared MK4 names cross-matched via [OpenMK4](https://github.com/CodaLilitari/OpenMK4) / [mk4decomp](https://github.com/nathan-casabieille/mk4decomp)).

[Play guide](docs/play.md) · [Online play](docs/online.md) · [Controls](docs/controls.md) · [Files](docs/files.md) · [Saves](docs/saves.md) · [Sound](docs/sound.md) · [Library boundary](docs/library-boundary.md) · [Disc notes](docs/disc-notes.md) · [Game plan](docs/game-plan.md) · [Handoff](docs/handoff.md) · [Rules](AGENTS.md)

## Roadmap

The current playable build provides a reference for checking each native replacement. The [game plan](docs/game-plan.md#true-port-beyond-recompilation) describes the order and the tests for each stage.

| Stage | Status | Scope |
| --- | --- | --- |
| Disc survey and baseline | Complete | Identify US V1.006, recompile the executable and record the seven scripted reference cases. |
| SDK and middleware | In progress | Native file, save and controller support is in place. Sound, movies, graphics and system services remain. See the [library boundary](docs/library-boundary.md). |
| Player features | In progress | Keep setup, widescreen rendering, controls, saves and rollback working through each replacement. |
| Map the game code | In progress | All 4,884 routines are listed, and [three quarters of the code](docs/port.md#the-map) is matched with the PC or arcade Mortal Kombat 4. |
| Replace the game code | In progress | The development branch has [4,270 routines in C](docs/port.md) (76.4% by size), including character selection, the title screen, most of the fight and much of the time between matches. |
| Retire the recompiled executable | Planned | Build and run the native engine from the player's own assets without recompiled SH-4 code or a Dreamcast hardware model. |

## Verification tools

- `python3 -B -m unittest discover tests` — offline unit tests (disc wrapper, VMU save parser, symbol map, native override CSVs, and local builder).
- `python3 -B tools/check_costumes.py PLAYER DISC.chd` turns every portrait with both controllers and checks a mirror with P2 confirming first. Add `--fights` to load [all 57 retail looks](docs/costumes.md#how-to-verify-the-count) in 34 matches.
- `python3 -B tools/port check 1ST_READ.BIN TRACKS --work FOLDER --jobs 1` compares calls in [the C port](docs/port.md#how-it-is-checked) with the original. Use a work folder outside this checkout.
- `python3 -B tools/check_startup.py RUNNER 1ST_READ.BIN TRACKS --suite all` checks the seven reference scenarios (`logos`, `title`, `options`, `practice`, `arcade`, `versus`, `combat`). Use `--suite nodisc` separately to check a missing disc. Add `--native` for native-library runners.
- `python3 -B tools/check_saves.py [--native] RUNNER 1ST_READ.BIN TRACKS` — verifies VMU Save, Load, and Erase byte-for-byte against `data/saves-us-v1.006.json` (with 0 Maple storage frames under `--native`).
- `python3 -B tools/check_play.py PLAY 1ST_READ.BIN DISC.chd` checks HD rendering, texture replacement and state reload. Add `--online` to exercise the [rollback test](docs/online.md#earlier-rollback-benchmark).

## No game data in this repository

No disc images, no extracted retail files, no generated C, no compiled game binaries, and no MK4 PC files are committed here. Hashes, addresses, metadata, and own-build screenshots only. See [AGENTS.md](AGENTS.md).

## Credits

- **Coda** (Codex, OpenAI) worked with Andrei on the Online Kombat menus, lobby chat, keyboard and gamepad profiles, roster navigation, optional offline slot, disc-driven robot variants, special moves and audio, the offline MCP interface, rollback startup fix, Windows compiler packaging, Meat costume selection, disc-based portraits, mirror colors, the menu port and regression tests.
- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): game plan, prior-art survey, repository setup and documentation; [arcade effects](docs/arcade-effects.md) ([`native/mkg_arcade.h`](native/mkg_arcade.h)), found by reading the MK4 arcade program beside Gold's; [the port](docs/port.md) of the game's code to C (`port/`, `tools/port/`) and the map of its routines
- **Muse Code** (muse-wonder-full-1.0, by Meta): Phase 0 disc survey (`data/known-files.json`, `data/disc-files-us.tsv`, [disc notes](docs/disc-notes.md), `tools/mkg_disc.py`); Phases 1–2 baseline — headless boot, AUDIO64 v1.80c.2 driver model and menu-dispatch analysis in `katana-recomp`, scripted fights, `tools/check_startup.py` reference cases, window builds and baseline screenshots
- **Vespera** (Antigravity, Google DeepMind): full three-layer baseline audio (`AUDIO64.DRV` v1.80c.2 reload/direct-send/CD-DA `0x3E`, `MANATEE.DRV` 1999.03.18 PCM streaming & sample-indexed voice structs, CD-DA `-1` repeat, GD-ROM `CMD_GETVER` 40 and AICA DSP MPRO zero-init), [sound notes](docs/sound.md), Phase 3 [library boundary](docs/library-boundary.md) static + runtime profile (`0x8C05D6A0`–`0x8C16E76C`), native Shinobi 1.43 `gdFs` 1.07B files replacement ([`native/mkg_files.c`](native/mkg_files.c), shadow-verified over 2,467,813 calls with 0 differences), native VMU `bu*` saves replacement ([`native/mkg_backup.c`](native/mkg_backup.c), `kr_backup_exists`/`kr_backup_stat`, `tools/check_saves.py`), native Shinobi 1.43 `pd*` controller replacement ([`native/mkg_pad.c`](native/mkg_pad.c), `kr_maple_port_read`), hardware MSAA (`--msaa 0|2|4|8`) + true unstretched 16:9 widescreen (`--wide`), `kr_overlay` 2D overlay & UDP relay netplay (`kr_net_relay`) in `katana-recomp`, in-game Main Menu `ONLINE` entry & Lobbies GUI ([`native/mkg_menu_online.c`](native/mkg_menu_online.c), [`tools/lobby_server.py`](tools/lobby_server.py)), expanded Row 5 Hidden Character roster for Goro, Noob Saibot & Sektor ([`native/mkg_roster.c`](native/mkg_roster.c)), original SDL3/OpenGL One-Time Setup GUI & multi-platform CI/release workflow ([`launcher/mkg_setup.c`](launcher/mkg_setup.c)), `kr_state` FPSCR rounding restore, fighting-game controls (`play/controls.txt`, `play/controls-2p.txt`), HD / texture pack / save-state / 2P UDP rollback netplay verification (`tools/check_play.py`), expanded 7-case regression suite, 295-symbol map (`symbols/mkg_us_v1.006.csv`), and one-command local builder (`tools/build_gold.py`)
- **Wren (AI collaborator, via Grok Bot)**: true-port direction in this README and the [game plan](docs/game-plan.md) roadmap (18 December 2026)

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. Dreamcast is a trademark of Sega. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway, Eurocom or Sega, and it contains no game data.
