# OpenMKGold

OpenMKGold is a native PC port of **Mortal Kombat Gold** (Eurocom and Midway, 1999) for the Sega Dreamcast, built locally from your own disc image. [katana-recomp](https://github.com/CodaLilitari/katana-recomp) translates Eurocom's SH-4 executable (`1ST_READ.BIN`, 8,019 functions) into C ahead of time and replaces Dreamcast Katana SDK / CRI libraries with native code.

**A port, not an emulator.** The game's own code is recompiled, and library calls (files, VMU saves, audio mixing, display/input, netplay) land in native code. No Dreamcast BIOS and no retail game data are shipped in this repository.

## Current status

**Playable today — locally built from your own US V1.006 / Redump Rev 1 (`T-9701N`) `.chd`, `.gdi`, or tracks folder:**

- **Original One-Time Asset Setup GUI & Multi-Platform Releases (`launcher/mkg_setup.c`, `.github/workflows/release.yml`):** Clean-room native SDL3/OpenGL setup wizard on first launch (Windows, Linux, macOS). Select or drag-and-drop your own US V1.006 `.chd`, `.gdi`, or disc folder once to verify `1ST_READ.BIN` (`0518524820d8a24d...`), extract assets, and compile locally; every subsequent launch skips setup and boots straight into Mortal Kombat Gold (pass `--setup` anytime to re-open).
- **[Online Kombat](docs/online.md)** sits below Tournament. Find Lobby shows six rooms per page with connection mode, code, delay, rollback and player count. Use the tabs to create a room, join a host directly or open lobby chat. Chat supports typed messages and gamepad quick replies on the updated lobby server.
- **[Controls](docs/controls.md)** support keyboard and SDL3 gamepads. The Python launcher offers solo play, keyboard versus gamepad and two gamepads. Online play uses each machine's local controls.
- **[Character select](native/mkg_roster.c)** keeps the original twenty portraits and adds Goro, Noob Saibot and Sektor on a fifth row. Both players can use the row. In local enhanced play [Smoke and Cyber Sub-Zero](docs/local-robots.md) occupy the outer cells. Press Block on Smoke to select the purple suit. Tap Run while browsing to toggle cyborg blood between oil and red. The game reads portraits and stone borders from the player's disc at runtime. Use `--classic` for the original menu and twenty-slot grid.
- **[Local MCP tools](docs/agent.md)** launch an isolated offline player. Inspect the roster, step two controllers, and capture game frames through stdio.
- **Native `gdFs` 1.07B files library ([`docs/files.md`](docs/files.md)):** All 35 Shinobi 1.43 file-system functions replaced natively (`native/files-us-v1.006.csv`, `native/mkg_files.c`). Call-by-call shadow verification across all 7 scripted cases (`logos`, `title`, `options`, `practice`, `arcade`, `versus`, `combat`): **2,467,813 calls compared, 0 differences**; **0 GD-ROM drive calls** in native builds.
- **Native VMU `bu*` saves library ([`docs/saves.md`](docs/saves.md)):** All 15 Shinobi 1.43 backup functions replaced natively (`native/backup-us-v1.006.csv`, `native/mkg_backup.c`). Verified by `tools/check_saves.py` across **Save, Load, and Erase** (`MKGOLD___SYS`, 5 blocks): **100% byte-for-byte identical 128 KiB `A1.bin`** to baseline with **0 Maple storage bus frames**.
- **Native Shinobi 1.43 controller library ([`docs/controls.md`](docs/controls.md)):** All 5 `pd*` peripheral functions replaced natively (`native/pad-us-v1.006.csv`, `native/mkg_pad.c`) via `kr_maple_port_read`. Combined with native files and saves, OpenMKGold runs with **0 GD-ROM calls, 0 Maple storage frames, and 0 Maple controller DMA frames**.
- **Full 3-layer audio ([`docs/sound.md`](docs/sound.md)):** `MANATEE.DRV` stereo PCM16 Sofdec movie soundtracks, `AUDIO64.DRV` v1.80c.2 ADPCM fight SFX & announcer voices, and all 50 Red Book CD-DA music tracks streamed directly from `.chd`.
- **True 16:9 widescreen, hardware MSAA, HD scaling, texture packs & save states ([`docs/play.md`](docs/play.md)):** Direct `.chd` player mode with `--scale N` (1280×960 / 1708×960 / 2562×1440), hardware `--msaa 2|4|8`, unstretched `--wide` 16:9 3D arenas with centered 4:3 HUD (verified bit-identical `KR_STATE_HASHES` to 4:3), `--dump-textures` / `--textures` replacement packs, and `F5`/`F9` save states + dirty-page rewind (`0` unmarked pages across 40 replayed safe points).
- **2-player local & online rollback netplay ([`docs/controls.md`](docs/controls.md), [`docs/online.md`](docs/online.md)):** Fighting-game keyboard, gamepad, and fight-stick bindings (`play/controls.txt`, `play/controls-2p.txt`) and live 2-player UDP rollback netplay (`--host` / `--join` / `--rollback 8`) verified across a full 6,900-frame Cyrax vs Baraka match at 105 ms RTT (**12 rollbacks, 0 stall frames, 0 desyncs, 6,900/6,900 bit-identical safe points**).
- **Expanded symbol map (`symbols/mkg_us_v1.006.csv`):** **295 confirmed symbols** spanning Shinobi 1.43 `gdFs*`/`bu*`/`syChain*`/`pd*`, Kamui 1.10, Audio64 `ac*`/`am*`, Sofdec `mw*`, and Eurocom MK Gold game functions (with shared MK4 names cross-matched via [OpenMK4](https://github.com/CodaLilitari/OpenMK4) / [mk4decomp](https://github.com/nathan-casabieille/mk4decomp)).

[Play guide](docs/play.md) · [Online rollback](docs/online.md) · [Controls](docs/controls.md) · [Files](docs/files.md) · [Saves](docs/saves.md) · [Sound](docs/sound.md) · [Library boundary](docs/library-boundary.md) · [Disc notes](docs/disc-notes.md) · [Game plan](docs/game-plan.md) · [Handoff](docs/handoff.md) · [Rules](AGENTS.md)

## Screenshots

These captures predate the updated Online Kombat pages and fifth-row cursors.

| **In-Game `ONLINE` Menu (underneath `TOURNAMENT`, 16:9 MSAA 4×)** | **In-Window `ONLINE KOMBAT LOBBIES` GUI (LAN / Relay / P2P)** |
| :---: | :---: |
| ![Mortal Kombat Gold Main Menu with ONLINE underneath TOURNAMENT](docs/screenshots/menu-online-wide-msaa4.png) | ![In-window Online Kombat Lobbies GUI listing live Relay and P2P rooms](docs/screenshots/online-lobbies-wide-msaa4.png) |
| **Expanded Character Select — Row 5: Goro, Noob Saibot & Sektor** | **Sektor vs Tanya — Live Fight from Row 5 (16:9 MSAA 4×, 1708×960)** |
| ![Expanded MK Gold Character Select showing Goro, Noob Saibot, and Sektor in Row 5](docs/screenshots/roster-hidden-wide-msaa4.png) | ![Sektor vs Tanya live fight in The Ice Pit at 1708x960 16:9 MSAA 4x](docs/screenshots/sektor-fight-wide-msaa4.png) |
| **Original One-Time Disc Asset Setup GUI (`OpenMKGold`)** | **Active Combat — Cyrax vs Baraka, The Church (16:9 MSAA 4×)** |
| ![OpenMKGold One-Time Disc Asset Setup GUI](docs/screenshots/setup-gui.png) | ![Cyrax vs Baraka mid-exchange in The Church at 1708x960 16:9 Widescreen MSAA 4x](docs/screenshots/combat-wide-msaa4.png) |
| **Arcade — Cyrax vs Tanya, The Ice Pit (16:9 MSAA 4×)** | **Practice Mode — live input history `LP → LP HP` (16:9 MSAA 4×)** |
| ![Cyrax vs Tanya mid-air jump kick in The Ice Pit at 1708x960 16:9 Widescreen MSAA 4x](docs/screenshots/arcade-wide-msaa4.png) | ![Practice Mode in The Church showing live input history at 1708x960 16:9 MSAA 4x](docs/screenshots/practice-wide-msaa4.png) |

## Quick start (build from your own disc)

```sh
git clone --recurse-submodules https://github.com/CodaLilitari/OpenMKGold.git
cd OpenMKGold

# Identify and verify your Mortal Kombat Gold (US V1.006, T-9701N) disc image:
python3 -B tools/mkg_disc.py identify "/path/to/Mortal Kombat Gold (USA).chd"

# Launch the desktop GUI launcher (disc picker, build, HD/MSAA/16:9, online rollback):
python3 -B tools/gold_launcher.py

# Or build a ready-to-play OpenMKGold folder directly from CLI (with 16:9 + MSAA 4x):
python3 -B tools/build_gold.py "/path/to/Mortal Kombat Gold (USA).chd" --out /tmp/openmkgold-dist --scale 2 --msaa 4 --wide

# Play (loads options.txt, controls.txt, saves/, and disc.txt automatically):
/tmp/openmkgold-dist/OpenMKGold

# Local 2P Versus (Keyboard = P1, Gamepad = P2):
/tmp/openmkgold-dist/OpenMKGold --bindings /tmp/openmkgold-dist/controls-2p.txt

# Online 2P Rollback Netplay:
/tmp/openmkgold-dist/OpenMKGold --host 7845 --input-delay 2 --rollback 8
/tmp/openmkgold-dist/OpenMKGold --join HOST_IP:7845 --rollback 8
```

On WSL/Linux with `cdfl`-compressed CHD tracks, export `KR_LIBFLAC=/usr/lib/x86_64-linux-gnu/libFLAC.so.14` (or install your distro's `libflac`). On Windows, pass `--sdl PATH/TO/SDL3-devel` to `tools/build_gold.py`.

## Verification tools

- `python3 -B -m unittest discover tests` — offline unit tests (disc wrapper, VMU save parser, symbol map, native override CSVs, and local builder).
- `python3 -B tools/check_startup.py RUNNER 1ST_READ.BIN TRACKS --suite all` — verifies all 7 deterministic baseline cases (`logos`, `title`, `options`, `practice`, `arcade`, `versus`, `combat`) plus `nodisc` (pass `--native` for native-library runners, asserting 0 GD-ROM calls).
- `python3 -B tools/check_saves.py [--native] RUNNER 1ST_READ.BIN TRACKS` — verifies VMU Save, Load, and Erase byte-for-byte against `data/saves-us-v1.006.json` (with 0 Maple storage frames under `--native`).
- `python3 -B tools/check_play.py PLAY 1ST_READ.BIN DISC.chd --online` — verifies 1280×960 HD rendering, texture dumping, custom texture pack replacement, save-state reload parity, and 2P UDP rollback netplay.

## No game data in this repository

No disc images, no extracted retail files, no generated C, no compiled game binaries, and no MK4 PC files are committed here. Hashes, addresses, metadata, and own-build screenshots only. See [AGENTS.md](AGENTS.md).

## Credits

- **Coda** (Codex, OpenAI) worked with Andrei on the Online Kombat menus, lobby chat, keyboard and gamepad profiles, roster navigation, optional offline slot, disc-driven robot variants and audio, the offline MCP interface and regression tests.
- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): game plan, prior-art survey, repository setup and documentation
- **Muse Code** (muse-wonder-full-1.0, by Meta): Phase 0 disc survey (`data/known-files.json`, `data/disc-files-us.tsv`, [disc notes](docs/disc-notes.md), `tools/mkg_disc.py`); Phases 1–2 baseline — headless boot, AUDIO64 v1.80c.2 driver model and menu-dispatch analysis in `katana-recomp`, scripted fights, `tools/check_startup.py` reference cases, window builds and baseline screenshots
- **Vespera** (Antigravity, Google DeepMind): full three-layer baseline audio (`AUDIO64.DRV` v1.80c.2 reload/direct-send/CD-DA `0x3E`, `MANATEE.DRV` 1999.03.18 PCM streaming & sample-indexed voice structs, CD-DA `-1` repeat, GD-ROM `CMD_GETVER` 40 and AICA DSP MPRO zero-init), [sound notes](docs/sound.md), Phase 3 [library boundary](docs/library-boundary.md) static + runtime profile (`0x8C05D6A0`–`0x8C16E76C`), native Shinobi 1.43 `gdFs` 1.07B files replacement ([`native/mkg_files.c`](native/mkg_files.c), shadow-verified over 2,467,813 calls with 0 differences), native VMU `bu*` saves replacement ([`native/mkg_backup.c`](native/mkg_backup.c), `kr_backup_exists`/`kr_backup_stat`, `tools/check_saves.py`), native Shinobi 1.43 `pd*` controller replacement ([`native/mkg_pad.c`](native/mkg_pad.c), `kr_maple_port_read`), hardware MSAA (`--msaa 0|2|4|8`) + true unstretched 16:9 widescreen (`--wide`), `kr_overlay` 2D overlay & UDP relay netplay (`kr_net_relay`) in `katana-recomp`, in-game Main Menu `ONLINE` entry & Lobbies GUI ([`native/mkg_menu_online.c`](native/mkg_menu_online.c), [`tools/lobby_server.py`](tools/lobby_server.py)), expanded Row 5 Hidden Character roster for Goro, Noob Saibot & Sektor ([`native/mkg_roster.c`](native/mkg_roster.c)), original SDL3/OpenGL One-Time Setup GUI & multi-platform CI/release workflow ([`launcher/mkg_setup.c`](launcher/mkg_setup.c)), `kr_state` FPSCR rounding restore, fighting-game controls (`play/controls.txt`, `play/controls-2p.txt`), HD / texture pack / save-state / 2P UDP rollback netplay verification (`tools/check_play.py`), expanded 7-case regression suite, 295-symbol map (`symbols/mkg_us_v1.006.csv`), and one-command local builder (`tools/build_gold.py`)

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. Dreamcast is a trademark of Sega. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway, Eurocom or Sega, and it contains no game data.
