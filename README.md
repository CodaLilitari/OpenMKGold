# OpenMKGold

OpenMKGold is a PC port of **Mortal Kombat Gold** (Eurocom and Midway, 1999) for the Sega Dreamcast, built locally from your own disc image. **The goal is a true native port, not merely a static recompilation:** a standalone native program, written clean-room in C, that runs Mortal Kombat Gold from your own disc's assets with no recompiled SH-4 binary and no model of the Dreamcast's hardware underneath it.

**Where it stands today.** The playable build is a **deterministic static-recompilation baseline**. [katana-recomp](https://github.com/CodaLilitari/katana-recomp) translates Eurocom's SH-4 executable (`1ST_READ.BIN`, 8,019 functions) into C ahead of time; the Shinobi 1.43 file (`gdFs` 1.07B), VMU save (`bu*`) and controller (`pd*`) libraries are already replaced with native code, and the remaining SDK and CRI middleware still run recompiled over katana-recomp's device models. That baseline is the working reference and the shadow-verification oracle. From here, the project replaces the remaining Dreamcast SDK / CRI middleware libraries, and then Eurocom's own recompiled SH-4 game code, subsystem by subsystem, with clean-room native code, until neither the recompiled SH-4 binary nor the Dreamcast hardware model is needed. See the [Roadmap](#roadmap) and the [game plan](docs/game-plan.md).

**A port, not an emulator.** No Dreamcast BIOS and no retail game data are shipped in this repository.

## Current status

**Playable today — locally built from your own US V1.006 / Redump Rev 1 (`T-9701N`) `.chd`, `.gdi`, or tracks folder:**

- **Original One-Time Asset Setup GUI & Multi-Platform Releases (`launcher/mkg_setup.c`, `.github/workflows/release.yml`):** Clean-room native SDL3/OpenGL setup wizard on first launch (Windows, Linux, macOS). Select or drag-and-drop your own US V1.006 `.chd`, `.gdi`, or disc folder once to verify `1ST_READ.BIN` (`0518524820d8a24d...`), extract assets, and compile locally; every subsequent launch skips setup and boots straight into Mortal Kombat Gold (pass `--setup` anytime to re-open).
- **In-Game `ONLINE` Menu & Netplay Lobbies (`native/mkg_menu_online.c`, `tools/lobby_server.py`, [`docs/online.md`](docs/online.md)):** Adds **`ONLINE`** directly underneath **`TOURNAMENT`** on MK Gold's original Main Menu (in MK Gold's native font & red highlight box), opening an in-window **Online Kombat Lobbies** GUI with LAN auto-discovery (UDP `7846`), Lobby Directory + NAT-friendly UDP Relay Server (`tools/lobby_server.py`, UDP `7847`), Create Lobby, and Direct IP:Port rollback netplay. Verified end-to-end across direct UDP (**6,900/6,900 bit-identical safe points at 105 ms RTT**) and UDP Relay (**2,700/2,700 bit-identical safe points, 0 desyncs**).
- **Expanded Character Select Roster — Goro, Noob Saibot & Sektor (`native/mkg_roster.c`):** Adds all three hidden fighters in their own dedicated stone-beveled **Row 5** slots directly underneath the original 20-fighter grid (portraits and matching marble decoded at runtime straight from your own disc's `/LADDER_G.IMG` & `/SELECT_G.IMG` — zero retail art shipped). Playable by both P1 and P2 in Arcade, Versus, Practice, and Online Rollback (pass `--classic` anytime for original 1999 6-item menu & 20-slot roster).
- **Native `gdFs` 1.07B files library ([`docs/files.md`](docs/files.md)):** All 35 Shinobi 1.43 file-system functions replaced natively (`native/files-us-v1.006.csv`, `native/mkg_files.c`). Call-by-call shadow verification across all 7 scripted cases (`logos`, `title`, `options`, `practice`, `arcade`, `versus`, `combat`): **2,467,813 calls compared, 0 differences**; **0 GD-ROM drive calls** in native builds.
- **Native VMU `bu*` saves library ([`docs/saves.md`](docs/saves.md)):** All 15 Shinobi 1.43 backup functions replaced natively (`native/backup-us-v1.006.csv`, `native/mkg_backup.c`). Verified by `tools/check_saves.py` across **Save, Load, and Erase** (`MKGOLD___SYS`, 5 blocks): **100% byte-for-byte identical 128 KiB `A1.bin`** to baseline with **0 Maple storage bus frames**.
- **Native Shinobi 1.43 controller library ([`docs/controls.md`](docs/controls.md)):** All 5 `pd*` peripheral functions replaced natively (`native/pad-us-v1.006.csv`, `native/mkg_pad.c`) via `kr_maple_port_read`. Combined with native files and saves, OpenMKGold runs with **0 GD-ROM calls, 0 Maple storage frames, and 0 Maple controller DMA frames**.
- **Full 3-layer audio ([`docs/sound.md`](docs/sound.md)):** `MANATEE.DRV` stereo PCM16 Sofdec movie soundtracks, `AUDIO64.DRV` v1.80c.2 ADPCM fight SFX & announcer voices, and all 50 Red Book CD-DA music tracks streamed directly from `.chd`.
- **True 16:9 widescreen, hardware MSAA, HD scaling, texture packs & save states ([`docs/play.md`](docs/play.md)):** Direct `.chd` player mode with `--scale N` (1280×960 / 1708×960 / 2562×1440), hardware `--msaa 2|4|8`, unstretched `--wide` 16:9 3D arenas with centered 4:3 HUD (verified bit-identical `KR_STATE_HASHES` to 4:3), `--dump-textures` / `--textures` replacement packs, and `F5`/`F9` save states + dirty-page rewind (`0` unmarked pages across 40 replayed safe points).
- **2-player local & online rollback netplay ([`docs/controls.md`](docs/controls.md), [`docs/online.md`](docs/online.md)):** Fighting-game keyboard, gamepad, and fight-stick bindings (`play/controls.txt`, `play/controls-2p.txt`) and live 2-player UDP rollback netplay (`--host` / `--join` / `--rollback 8`) verified across a full 6,900-frame Cyrax vs Baraka match at 105 ms RTT (**12 rollbacks, 0 stall frames, 0 desyncs, 6,900/6,900 bit-identical safe points**).
- **Expanded symbol map (`symbols/mkg_us_v1.006.csv`):** **295 confirmed symbols** spanning Shinobi 1.43 `gdFs*`/`bu*`/`syChain*`/`pd*`, Kamui 1.10, Audio64 `ac*`/`am*`, Sofdec `mw*`, and Eurocom MK Gold game functions (with shared MK4 names cross-matched via [OpenMK4](https://github.com/CodaLilitari/OpenMK4) / [mk4decomp](https://github.com/nathan-casabieille/mk4decomp)).

[Play guide](docs/play.md) · [Online rollback](docs/online.md) · [Controls](docs/controls.md) · [Files](docs/files.md) · [Saves](docs/saves.md) · [Sound](docs/sound.md) · [Library boundary](docs/library-boundary.md) · [Disc notes](docs/disc-notes.md) · [Game plan](docs/game-plan.md) · [Handoff](docs/handoff.md) · [Rules](AGENTS.md)

## Roadmap

Full details, decisions and evidence are in the [game plan](docs/game-plan.md). In short:

| Stage | Status | What it covers |
| --- | :---: | --- |
| **Phases 0–2: disc survey and static-recompilation baseline** | Done | US V1.006 (`T-9701N`, Redump Rev 1) identified as the sole US target; all 8,019 functions of `1ST_READ.BIN` recompiled; headless and window builds with full three-layer audio; 7 scripted reference cases pinned ([handoff](docs/handoff.md)). |
| **Phase 3: native SDK libraries** | In progress | **Done:** Shinobi 1.43 `gdFs` 1.07B files, `bu*` VMU saves and `pd*` controllers, shadow-verified against the baseline. **Remaining:** Audio64 `ac*`/`am*` sound and Manatee `sd*`, CRI Sofdec 1.28 `mwPly*` movies (with ADX/ADXF/SFA/SJ used inside them), Kamui 1.10.0.1 `km*` graphics, and Shinobi core/system/timing (`syChain*`, `sy*`, `crt0`), per the [library boundary](docs/library-boundary.md). |
| **Phase 4: player goals** | Mostly done | SDL3 player, HD scaling, hardware MSAA, unstretched 16:9 widescreen, texture packs, save states and rewind, fighting-game keyboard/gamepad/fight-stick controls with rebinding, 2-player rollback netplay with UDP relay, the in-game `ONLINE` lobbies menu, the Row 5 hidden roster, the One-Time Setup GUI and multi-platform release workflow. Still open: the interactive live-monitor play test. |
| **True port 1: finish SDK and middleware independence** | Next | Complete the remaining Phase 3 replacements so that no Dreamcast device model is needed for files, saves, controllers, sound, movies, graphics or timing. |
| **True port 2: name and map Eurocom's game code** | Planned | Extend `symbols/mkg_us_v1.006.csv` across the game-code range `0x8C05D6A0`–`0x8C16E76C` and split it into subsystems, cross-referenced with [OpenMK4](https://github.com/CodaLilitari/OpenMK4) and [mk4decomp](https://github.com/nathan-casabieille/mk4decomp) names and notes (credited, never copied). |
| **True port 3: clean-room native game engine, subsystem by subsystem** | Planned | Native reimplementation of formats and loaders, renderer and camera, the fight state machine and combat script interpreter, animation, menus and UI, and rollback-ready game state, each run beside the baseline and shadow-verified against it the way native `gdFs` was, accounting for Gold's additions over MK4 (six extra fighters, new arenas, revised weapon system, Dreamcast assets). |
| **True port 4: retire the recompiled SH-4 executable** | Planned | The native engine takes over completely; OpenMKGold builds and runs as a standalone native port from the user's own disc assets, with zero recompiled SH-4 code and no Dreamcast hardware model. Publishing remains Andrei's decision. |

All native game code is written clean-room under the [project rules](AGENTS.md#clean-room): no retail game data and no retail-derived decompiled source are committed.

## Screenshots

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

- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): game plan, prior-art survey, repository setup and documentation
- **Muse Code** (muse-wonder-full-1.0, by Meta): Phase 0 disc survey (`data/known-files.json`, `data/disc-files-us.tsv`, [disc notes](docs/disc-notes.md), `tools/mkg_disc.py`); Phases 1–2 baseline — headless boot, AUDIO64 v1.80c.2 driver model and menu-dispatch analysis in `katana-recomp`, scripted fights, `tools/check_startup.py` reference cases, window builds and baseline screenshots
- **Vespera** (Antigravity, Google DeepMind): full three-layer baseline audio (`AUDIO64.DRV` v1.80c.2 reload/direct-send/CD-DA `0x3E`, `MANATEE.DRV` 1999.03.18 PCM streaming & sample-indexed voice structs, CD-DA `-1` repeat, GD-ROM `CMD_GETVER` 40 and AICA DSP MPRO zero-init), [sound notes](docs/sound.md), Phase 3 [library boundary](docs/library-boundary.md) static + runtime profile (`0x8C05D6A0`–`0x8C16E76C`), native Shinobi 1.43 `gdFs` 1.07B files replacement ([`native/mkg_files.c`](native/mkg_files.c), shadow-verified over 2,467,813 calls with 0 differences), native VMU `bu*` saves replacement ([`native/mkg_backup.c`](native/mkg_backup.c), `kr_backup_exists`/`kr_backup_stat`, `tools/check_saves.py`), native Shinobi 1.43 `pd*` controller replacement ([`native/mkg_pad.c`](native/mkg_pad.c), `kr_maple_port_read`), hardware MSAA (`--msaa 0|2|4|8`) + true unstretched 16:9 widescreen (`--wide`), `kr_overlay` 2D overlay & UDP relay netplay (`kr_net_relay`) in `katana-recomp`, in-game Main Menu `ONLINE` entry & Lobbies GUI ([`native/mkg_menu_online.c`](native/mkg_menu_online.c), [`tools/lobby_server.py`](tools/lobby_server.py)), expanded Row 5 Hidden Character roster for Goro, Noob Saibot & Sektor ([`native/mkg_roster.c`](native/mkg_roster.c)), original SDL3/OpenGL One-Time Setup GUI & multi-platform CI/release workflow ([`launcher/mkg_setup.c`](launcher/mkg_setup.c)), `kr_state` FPSCR rounding restore, fighting-game controls (`play/controls.txt`, `play/controls-2p.txt`), HD / texture pack / save-state / 2P UDP rollback netplay verification (`tools/check_play.py`), expanded 7-case regression suite, 295-symbol map (`symbols/mkg_us_v1.006.csv`), and one-command local builder (`tools/build_gold.py`)
- **Wren (AI collaborator, via Grok Bot)**: true-port direction in this README and the [game plan](docs/game-plan.md) roadmap (18 December 2026)

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. Dreamcast is a trademark of Sega. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway, Eurocom or Sega, and it contains no game data.
