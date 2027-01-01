# OpenMKGold

OpenMKGold offers two versions of **Mortal Kombat Gold** (Dreamcast, 1999) for Windows, Linux and macOS. The **true native C port** comes ready to play. Setup builds the **separate statically recompiled version (Recomp)** from your disc the first time you select it.

**[Play online with a friend](#play-online)** · [Español](docs/README.es.md) · [Português do Brasil](docs/README.pt-BR.md) · [Français](docs/README.fr.md)

**[Download OpenMKGold for Windows, Linux or macOS](https://github.com/CodaLilitari/OpenMKGold/releases/latest)** · [Setup help](docs/play.md) · [Update an existing installation](docs/updates.md)

> [!IMPORTANT]
> **Download OpenMKGold only from the official [release assets](https://github.com/CodaLilitari/OpenMKGold/releases).** Never disable antivirus or run unsolicited commands or scripts from replies. Use the **…** menu on a deceptive comment to report it to GitHub.
>
> [Having trouble with setup?](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml) Tell us what happened and at which step. Include your OS, release, filename and any antivirus detection name. Share only the first error line with personal details removed. Never upload your disc image, game files or full log.

You need your own **US V1.006** Dreamcast disc image (Rev 1, `T-9701N`) of Eurocom and Midway’s game. Keep the image available as you play. No game data is included.

## Which version should I play?

The four buttons in [One-Time Disc Setup](docs/play.md#choose-how-to-play) are arranged like this.

| Rules | Native C port | Recomp |
| --- | --- | --- |
| Expanded roster and online play | **Play Native Enhanced Port** (default) | **Play Enhanced Recomp** |
| Original roster and menus | **Play Native Classic Port** | **Play Original Recomp** |

- **Native** runs OpenMKGold’s C code directly. The game reads your disc for data. It never executes or recompiles the Dreamcast program. Both modes are ready to play without installing Python, a compiler or a BIOS.
- **Recomp** translates the SH-4 program on your disc into C and compiles the selected mode on your computer the first time you play it. Windows Full includes the compiler. See [Recomp requirements](docs/play.md#choose-how-to-play) for the smaller ZIP, Linux and macOS.

**Upgrading from v1.1.8?** [Keep your saves and switch to v1.4.1](docs/updates.md#moving-from-a-v11x-installation). If your launcher says **Check Tools** or **Extract Assets**, you are using the [earlier setup](https://github.com/CodaLilitari/OpenMKGold/blob/v1.1.8/docs/play.md).

[What’s been enhanced vs retail?](#whats-been-enhanced-vs-retail) · [What’s new in this release?](#whats-new-in-this-release) · [Arcade effects](#arcade-effects) · [Kombat Zones](docs/arenas.md) · [Move list](docs/local-robots.md#special-moves) · [Changelog](CHANGELOG.md)

## First launch

1. Choose a [v1.4.1 download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.4.1) below. The smaller Windows ZIP includes everything you need for native play. Choose Windows Full if you also want the bundled Recomp compiler.
2. Extract the **whole archive** to a new folder you can write to. Open **OpenMKGold.exe** on Windows or **OpenMKGold** on Linux and macOS.
3. In **One-Time Disc Setup**, click **Browse Disc Image** or drop your `.chd` or `.gdi` on the window. For a GDI, keep every referenced track beside the descriptor. **Verify Disc** checks the image without changing your settings.
4. **Optional HD packs.** Open **Build HD Packs**. Choose **Build Art and Sound** for [textures and 48 kHz sound](docs/hd-packs.md) (350 MB) or **HD Cinematics** to [preview the intro](docs/cinematics.md#try-one-movie). You can do either later.
5. Choose your display settings and click **Play Native Enhanced Port**. That button verifies the image, saves your choices and starts the game. The four [Play buttons](docs/play.md#choose-how-to-play) let you choose the engine and rules together.

| 64-bit system | v1.4.1 download |
| --- | --- |
| Windows x64 | [Windows ZIP](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.4.1/openmkgold-v1.4.1-windows-x64.zip) · Native is ready to play. For Recomp, install x64 MinGW-w64 GCC. |
| Windows x64 Full | [Windows Full ZIP](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.4.1/openmkgold-v1.4.1-windows-x64-full.zip) · Also includes the compiler for Recomp and the native C source |
| Linux x64 | [Linux archive](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.4.1/openmkgold-v1.4.1-linux-x64.tar.gz) · Ubuntu 22.04 or newer |
| Apple silicon Mac | [macOS arm64 archive](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.4.1/openmkgold-v1.4.1-macos-arm64.tar.gz) |

[![One-time setup with four Play buttons](docs/screenshots/setup-gui.png)](docs/play.md#one-time-setup)

**Next time**, open **OpenMKGold** to go straight into the last mode you chose. Open **OpenMKGold-Setup** to switch modes, change settings, choose a moved image or **Check for Updates**. [Automatic update checks](docs/updates.md#check-for-updates) start off. You approve each installation.

**If setup stops**, use **Setup Log**. Read the first relevant error in `game/setup.log`. Each new verification replaces it. [Setup help](docs/play.md#one-time-setup) covers the supported image and how to keep personal details private.

[Controls](docs/controls.md) · [Online play](docs/online.md) · [Extra fighters](docs/local-robots.md) · [MCP tools](docs/agent.md) · [Developer setup](#developer-setup)

## What's been enhanced vs retail?

Both **Enhanced** modes add online play, fighters, moves and options. To keep the original roster and local menus, choose **Play Native Classic Port** or **Play Original Recomp**.

All four modes support [HD textures and sound](docs/hd-packs.md) and [HD Cinematics](docs/cinematics.md). You can enable each separately or leave the original picture and sound in place.

| Feature | Dreamcast Gold | OpenMKGold Enhanced |
| --- | --- | --- |
| Multiplayer | Two players on one console | Local versus plus [direct and relay matches](#play-online) with rollback, lobbies and chat |
| Character select | 20 portraits with secret selections | 25 visible portraits, including Goro, Noob Saibot, Sektor, Smoke and Cyber Sub-Zero. [Human Smoke](docs/local-robots.md#human-smoke) is hidden. |
| Costumes and blood | Meat unlocks through Group mode | The [Meat costume](docs/meat.md) is also a portrait flip away. Choose cyborg oil, red blood or no blood in **Options → Blood**. |
| Arenas | Standard stage rotation and Kombat Kodes | [Pick a Kombat Zone](docs/arenas.md) before a versus match or in Practice. **Auto** keeps the usual selection. |
| Arcade effects | The arcade's explosion flash, organs, blood on the lens, thrown winner and more never appear | [Back in the game](#arcade-effects) and on by default, with a switch in **Options → Arcade Effects** |
| Picture and sound | Original console output | [Build HD Packs](docs/hd-packs.md) for higher resolution textures and 812 sound recordings, or use [Refined picture and HD Sound](docs/play.md#picture-and-sound) during play. |
| Movies | 320×240 at 30 fps | [Optional 3× movies](docs/cinematics.md) at 960×720 with the original sound and timing, available in all four modes |
| Display and input | Dreamcast video output and controller | Higher rendering resolutions, widescreen, anti-aliasing, [keyboard and modern gamepad controls](docs/controls.md) |

### Classic and Enhanced side by side

| Native Classic | Native Enhanced |
| --- | --- |
| ![The original four rows of fighters](docs/screenshots/comparison/roster-classic.png) | ![The fifth row and Kombat Zone selector](docs/screenshots/comparison/roster-enhanced.png) |
| ![Scorpion’s spear draws red blood from Cyrax](docs/screenshots/comparison/oil-classic.png) | ![The same hit sprays black cyborg oil](docs/screenshots/comparison/oil-enhanced.png) |

[Compare all six scenes](docs/screenshots/comparison/README.md), including Cyrax’s chest launcher, steam in The Prison, the main menu and Options. Each pair uses the same disc, inputs, render number and display settings. Only the game mode changes.

Compare [Original and Refined picture](docs/screenshots/comparison/README.md#original-vs-refined-picture) or [Original and HD Pack](docs/screenshots/comparison/README.md#original-vs-hd-pack) at the same resolution in Native Enhanced. Look at the portrait edges, Cyrax’s net, the steam above the grate in The Prison and the menu lettering.

## Arcade effects

The arcade's Mortal Kombat 4 had effects that Gold lost on its way to the Dreamcast. Seven of them are back: the explosion flash, the organs, the winner blown off his feet, blood on the lens, Raiden's lightning, steam in The Prison and the glitter on Sub-Zero's ice clone. Nearly all of it was still on the disc, unused.

**They are on by default in both Enhanced modes.** To turn them off, open **Options → Arcade Effects**. [How they work and what was checked](docs/arcade-effects.md)

> [!WARNING]
> This clip contains flashing lights. So does the game while the effects are on.

https://github.com/user-attachments/assets/9621a128-35a0-4ddc-ba06-ee6400353bcc

From top to bottom: the arcade game, Gold without the effects, and Gold with them. The knockout and Raiden's pose are matched frame for frame.

## What's new in this release?

### [OpenMKGold v1.4.1](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.4.1) · Breaking through the ceiling

**Listen for two impacts.** At [Drowned Line](docs/arenas.md#from-drowned-line-to-cinder-row), the station music fades as your uppercut connects. A second, heavier crash marks the moment your opponent breaks through the ceiling. Rubble clatters onto the roof before they land. Then your fighter jumps through the hatch as the **Cinder Row** theme comes in. Both Enhanced modes use sounds from your Gold disc, with or without the HD pack.

**Try it in Practice.** From Church, move to **Kombat Zone** and tap Right four times to select **Drowned Line**. Get close, hold **Down** and press **High Punch**. If the hit connects and your opponent survives, the fight moves upstairs automatically. A block, miss or knockout keeps you downstairs.

**Playing online?** [Update both copies](docs/updates.md) to v1.4.1 and pick the same Enhanced button. Native plays with Native and Recomp plays with Recomp. Each player can choose their own picture, sound and movie settings. [Host or join a match](#play-online).

| Start at the station | Finish on the roof |
| --- | --- |
| ![Drowned Line beneath the broken station clock](docs/screenshots/enhanced/drowned-line.png) | ![Cinder Row under the eclipse](docs/screenshots/enhanced/cinder-row.png) |

### Also included from v1.4.0

**30 costumes for 18 fighters.** Hold **Start**, tap **Low Punch**, then release both and wait for the portrait to turn. Do it twice on Cyrax for lime armor or Kitana for her unmasked MK4 look. Press **Low Punch** alone to confirm. [See all the new looks](docs/prototype-costumes.md#flip-counts) and their updated roster, ladder and versus portraits.

**Oil on impact.** [Cyborg Oil](docs/local-robots.md#cyborg-blood) colors the pool on the floor as well as the spray. Human fighters still bleed red.

**Sharper arenas and portraits.** Choose **Build HD Packs → Build Art and Sound** in Setup. The [updated recipe](docs/hd-packs.md) builds 52 texture sheets at 4×, 113 at 2× and 812 recordings at 48 kHz. The new stages, outfits and packs need only your Gold disc. No prototype or arcade files are required.

| Choose which packs to build | Pick the settings you want, then press Play |
| --- | --- |
| [![Build Art and Sound and HD Cinematics in Setup](docs/screenshots/setup-hd-v2.png)](docs/hd-packs.md) | [![Setup after extraction with HD Pack picture and Disc Pack sound](docs/screenshots/setup-ready-v2.png)](docs/play.md#picture-and-sound) |

### Team matches and cinematics

Native Enhanced and Native Classic include [the v1.3.1 two-on-two fix](docs/port.md#team-partner-entry). Your partner can enter after the first knockout.

You can also build **all 46 movies at 960×720** from your own disc. The game keeps the original 4:3 framing, 30 fps timing and stereo soundtrack. **Disc** is still the default. The same local movies work in both Native modes and both Recomp modes.

![The same intro shot from the original disc, Portable and RTX Hybrid at 31.85 seconds](docs/screenshots/comparison/cinematics.png)

**Try the intro first.** Open **OpenMKGold-Setup → Build HD Packs → HD Cinematics**. Choose **Portable** and **Preview Intro**. Hold **Space** or the bottom gamepad button to see the original picture. Release to see HD again. Look at the edge of Raiden’s hat and the rain behind him around 32 seconds in.

- **Portable** uses the CPU and FFmpeg. **Get FFmpeg** asks for permission before downloading a verified copy. Both Windows packages include Python. Linux and macOS need Python 3.10 or newer for movie builds.
- **RTX Hybrid** uses [optional local GPU tools](docs/cinematics.md#optional-rtx-hybrid). You only need them when building a movie. A finished movie plays on either engine without the upscalers.
- **Build All 46** needs about 2 GB of free space per recipe. You can stop and resume. To keep just the intro, choose the matching **Playback** setting and return to Setup. Choose **Play** to save. Missing or damaged movies play from the disc.

[![HD Cinematics in One-Time Disc Setup](docs/screenshots/setup-movies.png)](docs/cinematics.md)

### Coming from v1.1.8?

- **Returning players** can [bring their VMU saves and settings forward](docs/updates.md#moving-from-a-v11x-installation). Keep quick states with the original build. OpenMKGold remembers the last mode you launched successfully.
- **Picture and sound** work independently in all four modes. **Refined** also smooths movies as they play.
- **Costumes** let both players turn the same portrait together. Choose any of the [57 original outfits](docs/costumes.md#retail-fighters) and try Smoke’s extra shades. If you choose different outfits, both choices stick.

### Fighters and stages in Enhanced

- [**Special moves**](docs/local-robots.md#special-moves) include the Smoke variants’ silver mist, Cyborg Smoke’s three-pronged chest harpoon and Cyber Sub-Zero’s freeze bomb. All four cyborgs can use the air throw.
- [**Chest launchers**](docs/local-robots.md#chest-launchers) open for missiles, nets, bombs and harpoons, including alternate outfits and the cyborg finishers.
- [**The Skull**](docs/arenas.md#import-the-skull-from-mk4-pc) is an optional import from your own MK4 PC copy. It appears online when both players have a valid import. The expanded roster works with the Gold disc alone.

| Cyborg Smoke’s harpoon | The Ladder |
| --- | --- |
| ![A three-pronged harpoon trails a rope from Smoke’s open chest](docs/screenshots/enhanced/harpoon-flight.png) | ![The Ladder under a moonlit sky](docs/screenshots/enhanced/zones-ladder.png) |

[What changed in each release](CHANGELOG.md)

## Costumes

Hold **Start**, tap **Low Punch**, then release both and wait for the portrait to turn. Repeat to browse [all costumes](docs/costumes.md). Press Low Punch by itself to confirm. Gray and purple cyborg Smoke each have a second shade. If both players pick the same shade, P1 keeps it and P2 gets its partner.

Both Enhanced modes add [30 prototype costumes for 18 fighters](docs/prototype-costumes.md) using your retail Gold disc. Flip twice on Cyrax for the lime armor or twice on Kitana for the unmasked MK4 look. Press Low Punch alone to confirm.

The [portraits](docs/prototype-costumes.md#how-the-portraits-work) follow your outfit from the grid to the ladder and versus screen. A palette swap keeps the original pose. [Red Quan Chi](docs/screenshots/enhanced/retail-quan.png) and [yellow Kung Lao](docs/screenshots/enhanced/retail-kunglao.png) show how that looks in a mirror match.

| Both picked charcoal | Both picked dark purple |
| --- | --- |
| ![P1 wears charcoal and P2 wears silver after choosing the same gray Smoke](docs/screenshots/enhanced/mirror-gray.png) | ![P1 wears dark purple and P2 wears violet after choosing the same purple Smoke](docs/screenshots/enhanced/mirror-purple.png) |

## Play online

**Both players should pick Play Native Enhanced Port** in [setup](docs/play.md#choose-how-to-play) and use the same release. Each needs a US V1.006 image. If you prefer Enhanced Recomp, both players must pick it. The two engines cannot play each other. Start the game and select **Online** just below **Tournament**. Use Up and Down to move, Left and Right to change a setting, **Delete** to clear a text field and **Enter** to confirm. Leave **Rollback** at `8` for a first match.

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
| ![Scorpion’s tile showing Meat in an earlier release](docs/screenshots/enhanced/meat-select.png) | ![Meat in a guard stance facing Baraka](docs/screenshots/enhanced/meat-versus.png) |
| Find Lobby | Lobby Chat |
| ![Six demo rooms with connection mode, code, delay, rollback and player count](docs/screenshots/enhanced/lobbies.png) | ![Demo lobby conversation with the Say field selected](docs/screenshots/enhanced/chat.png) |

[Full gallery and capture notes](docs/screenshots/enhanced/README.md) · [Arcade portraits](docs/local-robots.md#arcade-ladder)

The lobby screenshots use test rooms and messages on a local server.

## Playing the game

- **Character select** keeps the original twenty portraits. Goro, Noob Saibot and Sektor occupy the middle of the fifth row. **Smoke** and **Cyber Sub-Zero** occupy the outer cells both locally and [online](docs/online.md#extra-fighters). There is also a [secret Human Smoke selection](docs/local-robots.md#human-smoke). Choose **Play Native Classic Port** in setup for the original menu and grid.
- **[Meat](docs/meat.md)** is an extra costume for all 25 portraits locally and online in either Enhanced mode. Hold Start, tap Low Punch and release both. Wait for each flip to finish and repeat until the red skull appears. Press Low Punch alone to confirm. The original 20-win Group unlock still works.
- **[Special moves](docs/local-robots.md#special-moves)** include gray-mist invisibility for both Smokes, a chest harpoon for cyborg Smoke, a freeze bomb for Cyber Sub-Zero and a teleport uppercut for both robots. All four cyborgs share Cyrax’s air throw in enhanced play. [Opening chest armor](docs/local-robots.md#chest-launchers) also appears on Cyrax’s net and bombs and Sektor’s missiles.
- **[Costumes](docs/costumes.md)** use the standard portrait flip. Hold **Start**, tap **Low Punch**, then release both and wait for the turn to finish. Repeat to browse or press Low Punch alone to confirm. Smoke cycles through **charcoal → dark purple → silver → violet → Meat**. Matching picks give P2 the other shade in that pair. In v1.1.8, the second flip goes straight to Meat.
- **Options → Blood** lets you choose oil or red for cyborgs locally and online, or disable blood for everyone. [See which fighters use oil](docs/local-robots.md#cyborg-blood).
- **Options → Arcade Effects** turns the [arcade effects](#arcade-effects) off and on. Online, Player 1 sets this for both players after connecting.
- [Online Kombat](#play-online) supports direct connections, relay rooms and [public lobby chat](docs/online.md#lobby-chat) with typed messages or gamepad quick replies.
- **Local controls** support a keyboard, one gamepad, keyboard versus gamepad or two gamepads. On layouts with `^` left of `1`, [the binding aliases](docs/controls.md#keyboard-layouts) let you use that key.
- **Offline automation** uses a separate local player. The [MCP server](docs/agent.md) can read the roster, step two controllers and capture frames.

## Developer setup

The [native build guide](docs/native.md) covers all three platforms, packaging, and reproducible checks. A source build needs a C11 compiler, Python 3.10 or newer and SDL3 development files. The build itself takes **no disc or boot executable**.

```sh
git clone --recurse-submodules https://github.com/CodaLilitari/OpenMKGold.git
cd OpenMKGold
python3 -B tools/native_game.py --out ../mkg-player
../mkg-player/OpenMKGold-native "/path/to/Mortal Kombat Gold (USA).chd"
```

Use a checkout that includes `tools/native_game.py`. Pass `--sdl3 PREFIX` if the development files are outside the pkg-config search path. All build directories belong outside Git. To build a headless test player without SDL3 add `--headless` and choose a separate output directory.

## Runtime and verification

The [native build](tools/native_game.py) compiles the [engine](engine) and [game routines](port) directly from C. The [disc loader](engine/game.c) reads the data section of `1ST_READ.BIN`. Every game call resolves to a C routine, with no SH-4 interpreter or fallback to generated game code. See [how the native player works](docs/native.md#what-the-player-runs).

The [Recomp builder](tools/build_gold.py) translates the original program locally. The two versions share libraries for disc access, rendering, audio and networking. Developers can use the recompiled game for [call-by-call comparisons](docs/port.md#how-it-is-checked).

[Play guide](docs/play.md) · [Online play](docs/online.md) · [Controls](docs/controls.md) · [Files](docs/files.md) · [Saves](docs/saves.md) · [Sound](docs/sound.md) · [Library boundary](docs/library-boundary.md) · [Disc notes](docs/disc-notes.md) · [Game plan](docs/game-plan.md) · [Handoff](docs/handoff.md) · [Rules](AGENTS.md)

## Roadmap

| Area | Status in v1.4.1 |
| --- | --- |
| Game and platform code | The release builder links the [standalone C player](docs/native.md). The native runtime can run with the verified game data and no generated SH-4 routines. |
| Original program map | [4,884 entries](docs/port.md#the-map). The [inventory](tools/port/native_report.py) distinguishes 4,723 dispatchable C entries from table initializers, fragments and original platform internals. |
| One-time setup and updates | The graphical launcher verifies the disc. [Updates](docs/updates.md) prepare the next release alongside the current one. |
| Fidelity and testing | Continue comparing game behavior, timing, rendering, audio and rollback against the known reference. The address map alone cannot demonstrate parity. |

## Verification tools

- `python3 -B tools/port native` checks the standalone inventory. Add `--boot PATH` to verify the initialized tables on your own disc.
- `python3 -B tools/verify_native_package.py --run ARCHIVE` tests a trusted local archive with no real disc or release server.
- `python3 -B tools/check_native_fighters.py DISC --work FOLDER` runs the native finisher tests. See [the test guide](docs/native.md).

- `python3 -B -m unittest discover tests` — offline unit tests (disc wrapper, VMU save parser, symbol map, native override CSVs, and local builder).
- `python3 -B tools/check_costumes.py PLAYER DISC.chd` turns every portrait with both controllers and checks a mirror with P2 confirming first. Add `--fights` to load [all 57 retail looks](docs/costumes.md#how-to-verify-the-count) in 34 matches.
- `python3 -B tools/port check 1ST_READ.BIN TRACKS --work FOLDER --jobs 1` compares calls in [the C port](docs/port.md#how-it-is-checked) with the original. Use a work folder outside this checkout.
- `python3 -B tools/check_startup.py RUNNER 1ST_READ.BIN TRACKS --suite all` checks the eight reference scenarios (`logos`, `title`, `options`, `practice`, `arcade`, `versus`, `combat`, `pairs`). Use `--suite nodisc` separately to check a missing disc. Add `--native` for native-library runners.
- `python3 -B tools/check_saves.py [--native] RUNNER 1ST_READ.BIN TRACKS` — verifies VMU Save, Load, and Erase byte-for-byte against `data/saves-us-v1.006.json` (with 0 Maple storage frames under `--native`).
- `python3 -B tools/check_play.py PLAY 1ST_READ.BIN DISC.chd` checks HD rendering, texture replacement and state reload. Add `--online` to exercise the [rollback test](docs/online.md#earlier-rollback-benchmark).

## No game data in this repository

No disc images, no extracted retail files, no generated C, no compiled game binaries, and no MK4 PC files are committed here. Hashes, addresses, metadata, and own-build screenshots only. See [AGENTS.md](AGENTS.md).

## Credits

- **Coda** (Codex, OpenAI) worked with Andrei on the Online Kombat menus, lobby chat, keyboard and gamepad profiles, roster navigation, optional offline slot, disc-driven robot variants, special moves and audio, the offline MCP interface, rollback startup fix, Windows compiler packaging, Meat costume selection, disc-based portraits, mirror colors, [prototype costume recipes](docs/prototype-costumes.md), the menu port, standalone engine, native packages, HD Cinematics, update migration and regression tests. Coda also built Drowned Line and Cinder Row, using original artwork made with OpenAI ImageGen, and developed the second HD recipe.
- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): game plan, prior-art survey, repository setup and documentation; [arcade effects](docs/arcade-effects.md) ([`native/mkg_arcade.h`](native/mkg_arcade.h)), found by reading the MK4 arcade program beside Gold's; [the port](docs/port.md) of the game's code to C (`port/`, `tools/port/`), the map of its routines and deterministic [camera math](engine/rotation.c) for cross-platform matches
- **Muse Code** (muse-wonder-full-1.0, by Meta): Phase 0 disc survey (`data/known-files.json`, `data/disc-files-us.tsv`, [disc notes](docs/disc-notes.md), `tools/mkg_disc.py`); Phases 1–2 baseline — headless boot, AUDIO64 v1.80c.2 driver model and menu-dispatch analysis in the shared runtime, scripted fights, `tools/check_startup.py` reference cases, window builds and baseline screenshots
- **Vespera** (Antigravity, Google DeepMind): full three-layer baseline audio (`AUDIO64.DRV` v1.80c.2 reload/direct-send/CD-DA `0x3E`, `MANATEE.DRV` 1999.03.18 PCM streaming & sample-indexed voice structs, CD-DA `-1` repeat, GD-ROM `CMD_GETVER` 40 and AICA DSP MPRO zero-init), [sound notes](docs/sound.md), Phase 3 [library boundary](docs/library-boundary.md) static + runtime profile (`0x8C05D6A0`–`0x8C16E76C`), native Shinobi 1.43 `gdFs` 1.07B files replacement ([`native/mkg_files.c`](native/mkg_files.c), shadow-verified over 2,467,813 calls with 0 differences), native VMU `bu*` saves replacement ([`native/mkg_backup.c`](native/mkg_backup.c), `kr_backup_exists`/`kr_backup_stat`, `tools/check_saves.py`), native Shinobi 1.43 `pd*` controller replacement ([`native/mkg_pad.c`](native/mkg_pad.c), `kr_maple_port_read`), hardware MSAA (`--msaa 0|2|4|8`) + true unstretched 16:9 widescreen (`--wide`), `kr_overlay` 2D overlay & UDP relay netplay (`kr_net_relay`) in the shared runtime, in-game Main Menu `ONLINE` entry & Lobbies GUI ([`native/mkg_menu_online.c`](native/mkg_menu_online.c), [`tools/lobby_server.py`](tools/lobby_server.py)), expanded Row 5 Hidden Character roster for Goro, Noob Saibot & Sektor ([`native/mkg_roster.c`](native/mkg_roster.c)), original SDL3/OpenGL One-Time Setup GUI & multi-platform CI/release workflow ([`launcher/mkg_setup.c`](launcher/mkg_setup.c)), `kr_state` FPSCR rounding restore, fighting-game controls (`play/controls.txt`, `play/controls-2p.txt`), HD / texture pack / save-state / 2P UDP rollback netplay verification (`tools/check_play.py`), expanded 7-case regression suite, 295-symbol map (`symbols/mkg_us_v1.006.csv`), and one-command local builder (`tools/build_gold.py`)
- **Wren (AI collaborator, via Grok Bot)**: true-port direction in this README and the [game plan](docs/game-plan.md) roadmap (18 December 2026)

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. Dreamcast is a trademark of Sega. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway, Eurocom or Sega, and it contains no game data.
