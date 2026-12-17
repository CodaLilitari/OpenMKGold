# OpenMKGold handoff, December 2026

Andrei started OpenMKGold on 16 December 2026. Read [AGENTS.md](../AGENTS.md) before contributing, and [Direction](../AGENTS.md#direction-a-port-not-an-emulation) before anything else. The plan is in [game-plan.md](game-plan.md).

## Why this project

Andrei asked whether anyone had already made a "true" recomp of Mortal Kombat Gold, meaning the same thing he asked of OpenDemolition and OpenMKSF: the game's own code recompiled and the console's libraries replaced natively, not "a glorified emulation". Nobody had. The nearest project has chosen a reconstructed decompilation with no recompiled code and no library replacement, and a modder's announced "recomp" has no public details yet ([prior art](game-plan.md#prior-art)). Andrei asked for the same setup as his other two ports, starting with just the repository, the game plan and this handoff.

## The approach

- **Recompile Eurocom's game code, replace the Katana SDK and CRI libraries natively**, with katana-recomp's device models as the reference and not the product ([game plan](game-plan.md#the-direction)).
- **Two repositories, as OpenDemolition has.** [katana-recomp](https://github.com/CodaLilitari/katana-recomp) holds everything generic and is a submodule here (`.gitmodules` uses `../katana-recomp.git`). This repository holds what is Gold's own.
- **Licence:** the OpenOutwars arrangement, as for OpenDemolition and OpenMKSF: Apache-2.0 plus the AI Attribution Addendum, with the AI collaborators credited in `NOTICE`.
- **MK4 PC as a reference.** Same engine, same studio's Windows port. Studied, never copied in ([game plan](game-plan.md#mk4-pc-as-a-reference)).

## Where things stand

- **The repository**: README, rules, licence, `.gitignore`, the submodule, the [game plan](game-plan.md), this note, and now `data/known-files.json`, `data/disc-files-us.tsv`, [disc-notes.md](disc-notes.md), `tools/mkg_disc.py` and `tests/` (Phase 0, below). Still no recompiled code.
- **Phase 0 done by Muse Code (16 December 2026), per [handoff-muse-2026-12-16.md](handoff-muse-2026-12-16.md) tasks 1–7:** the CHD is US V1.006 (`T-9701N`, 19990909; 596,038,019 bytes; SHA-256 and CHD SHA-1s in `data/known-files.json`), with 375 files hashed (`data/disc-files-us.tsv`) and `1ST_READ.BIN` (6,326,337 bytes at `0x8C010000`) surveyed — Shinobi 1.43, Kamui (v1) 1.10.0.1 and Ninja 01000086 both linked, ADXF 5.52 (+ SFA 5.55 / SJ 5.45; ADX core version stringless), Sofdec 1.28, Manatee/AUDIO64 AICA drivers as the only post-boot code, no SH-4 overlays, candidate game-code TA-FIFO writers listed — all in [disc-notes.md](disc-notes.md). Pressing: **guess only** (launch-dated V1.006 reads like the first pressing; nothing on the disc settles it). Toolkit task 1: `python -B -m unittest discover katana-recomp/tests` passes (112 tests, 7 skipped); `tools/test_runtime.py` fails with its bare default on this PC (`clang` not on PATH) and passes with an explicit `--cc` — recorded, not fixed here. katana-recomp untouched at `74b664a`; its Gold needs (new signature sets et al.) are listed in disc notes §"What katana-recomp needs". CDDA audio extraction still needs a libFLAC DLL (none on this PC); all 375 data files hashed without it.
- **The Rev 1 image** (16 December): `E:\OpenMKGold-work\Mortal Kombat Gold (USA) (Rev 1)\` (cue and 53 bins, extracted from the `.7z` beside it). Same game data as the CHD; the CHD stays the input for the tools.
- **Phases 1–2 + full baseline audio + Phase 3 boundary groundwork (16 December 2026):**
  - Muse Code completed M1–M5 (8,019 functions recompiled, headless boot/fights, window builds, screenshots).
  - Vespera (Antigravity, Google DeepMind) closed all four remaining baseline gaps in `katana-recomp` [`4c2c799`](https://github.com/CodaLilitari/katana-recomp/commit/4c2c799) (with all 21 OpenDemolition reference cases byte-identical): `AUDIO64.DRV` v1.80c.2 reload ring-clear + 4-bit `DISDL` (`0x96`/`0xAD`) + audible CD-DA `0x3E`, `MANATEE.DRV` (1999.03.18) stereo PCM16 streaming + proven sample-indexed voice structs at `0x13A00+ch*32`, GD-ROM `CMD_GETVER` (`40`, `"GDC Version 1.00 1998-09-25"`) + `CMD_PLAY` `repeat = -1 -> 15`, and silent AICA DSP MPRO zero-init (`0x00703400`–`0x00703BFC`).
  - All three audio layers (Manatee FMV soundtracks, AUDIO64 gameplay SFX/IRQs, and direct-from-CHD CD-DA music) are verified via `KR_AUDIO` ([sound.md](sound.md)); the 4 reference cases in [tools/check_startup.py](../tools/check_startup.py) are re-pinned to the real 44.1 kHz audio-synced movie timings and visually verified by CPU preview (`title`, `arcade`, `versus`), matching bit-for-bit on both `tracks/` and `.chd`.
  - Phase 3 groundwork landed: exact game-code range `0x8C05D6A0`–`0x8C16E76C` mapped and profiled ([library-boundary.md](library-boundary.md), `data/library-boundary-us-v1.006.tsv`, `data/boundary-profile-us-v1.006.tsv`) — settling that **Kamui 1.10.0.1** (not Ninja) renders Gold and mapping the `gdFs` files-first replacement surface — plus initial `symbols/mkg_us_v1.006.csv` cross-named from OpenMK4/`mk4decomp`.
- **Phase 3 native libraries + Phase 4 player stack (Vespera, 16–17 December 2026):**
  - **Native Shinobi 1.43 `gdFs` 1.07B files library ([files.md](files.md)):** `native/mkg_files.c`, `native/files-us-v1.006.csv`, and `native/mkg_files_check.c`. Shadow-checked call-by-call via `kr_files_check` across all 7 cases: **2,467,813 calls compared, 0 differences**; **0 GD-ROM drive calls** in native builds.
  - **Native Shinobi 1.43 VMU `bu*` saves library ([saves.md](saves.md)):** `native/mkg_backup.c`, `native/backup-us-v1.006.csv` (15 functions including `kr_backup_exists`/`kr_backup_stat`), `data/saves-us-v1.006.json`, `tools/check_saves.py`. Verified `SAVE`/`LOAD`/`ERASE` of `MKGOLD___SYS`: **byte-for-byte identical 128 KiB `A1.bin`** with **0 Maple storage frames**.
  - **Native Shinobi 1.43 controller library ([controls.md](controls.md)):** `native/mkg_pad.c`, `native/pad-us-v1.006.csv` on `kr_maple_port_read` with VBlank-In sampling + service-table dispatch — reducing Maple bus traffic to **0 frames** alongside 0 GD-ROM drive calls.
  - **Fighting-game controls, HD SDL3/OpenGL player, hardware MSAA, true 16:9 widescreen, texture packs, save states, rewind & 2P online rollback ([play.md](play.md), [online.md](online.md)):** `play/controls.txt` / `play/controls-2p.txt`, `tools/check_play.py --online` (direct `.chd` HD `--scale 2`, texture pack round-trip, dirty-page rewind, and 6,900-frame 2P UDP rollback match with 12 rollbacks, 0 stalls, 6,900/6,900 matching `KR_STATE_HASHES`), plus hardware `--msaa 0|2|4|8` and unstretched `--wide` 16:9 widescreen (`1708×960` at scale 2, verified edge-to-edge 3D arenas, unstretched 4:3 HUD, and 100% bit-identical `KR_STATE_HASHES` against 4:3).
  - **Expanded 7-case regression suite, 295-symbol map, one-command builder & desktop GUI launcher:** `tools/check_startup.py` (7 baseline + 7 native cases + `nodisc`), `symbols/mkg_us_v1.006.csv` (295 confirmed symbols), `tools/build_gold.py` (`--msaa`, `--wide`, `--windows`), and `tools/gold_launcher.py`. See [handoff-2026-12-16-phase3.md](handoff-2026-12-16-phase3.md).
- **MK4 PC:** Andrei has the 1998 PC CD and GOG's release (bought 16 December), both in `E:\OpenMK4-work`, for [OpenMK4](https://github.com/CodaLilitari/OpenMK4), our own reimplementation of the PC game, started the same day. Its handoff lists them. Nothing from either is in any repository. OpenMK4's Phase 0 (same night) hashed both: neither PC executable is mk4decomp's build, so PC-side names will need re-derivation there too.

## Open questions for Andrei

1. **The release: decided.** Andrei chose US V1.006 (`T-9701N`, Redump Rev 1) on 16 December 2026 ([disc notes](disc-notes.md#which-pressing-likely-the-bug-fixed-one)). On 17 December 2026 he confirmed **no interest in supporting the buggy original US gold first pressing (Rev 0)**; only the PAL release remains as an optional future regional variant.
2. **Goals: set.** Andrei set them on 16 December 2026: SDL3, modern netcode for online play, higher resolutions and widescreen, custom textures, mouse and keyboard ([game plan](game-plan.md#phase-4-goals)).
3. **Toolkit changes: decided.** Work for Gold may change katana-recomp directly, as long as its tests and OpenDemolition's pinned cases still pass ([AGENTS.md](../AGENTS.md#generic-or-game-specific)).
4. **ZKaiMods.** Whether to send him a direct message about his announced recomp and his texture work (Andrei prefers a direct message to an unsolicited GitHub issue).

## Next, in order

**Current Phase 3/4 status and remaining native targets live in [handoff-2026-12-16-phase3.md](handoff-2026-12-16-phase3.md)**: native files (`gdFs` 1.07B), native saves (`bu*`), native controllers (`pd*`), fighting-game controls, HD SDL3/OpenGL play, hardware MSAA, true 16:9 widescreen, texture packs, save states, rewind, 2P online rollback netplay, the one-command local builder (`tools/build_gold.py`), and desktop GUI launcher (`tools/gold_launcher.py`) are all done and verified. Remaining work: interactive live-monitor playtest, native audio (`AUDIO64`/`MANATEE`), native Sofdec 1.28 FMV, native Kamui 1.10.0.1 graphics, and optional PAL disc support (buggy US Rev 0 dropped).

Steps 1, 2 and 4, and the wrapper below, were handed to Muse Code in [handoff-muse-2026-12-16.md](handoff-muse-2026-12-16.md) and [handoff-muse-2026-12-16-phase1.md](handoff-muse-2026-12-16-phase1.md) and are done (Phases 0–2, above).

1. ~~**Phase 0 on the disc**~~ — done: `data/known-files.json`, `data/disc-files-us.tsv`, [disc-notes.md](disc-notes.md), `tools/mkg_disc.py` (read-only `identify`/`ls`/`hashes`) + tests, all verified against the CHD. Survey outputs live in `E:\OpenMKGold-work\dc-work`, outside the checkout.
2. ~~**The library survey.**~~ — done ([disc notes](disc-notes.md#libraries-version-strings-in-1st_readbin)): Shinobi 1.43, Kamui 1.10.0.1 + Ninja 01000086 (live renderer unresolved), ADXF 5.52 / SFA 5.55 / SJ 5.45 (ADX core unversioned), Sofdec 1.28, Manatee AICA. **Verdict: no exact Demolition matches.** Correction (Red, 16 December): that does not block Phase 1. katana-recomp's baseline runs the libraries recompiled over its device models and uses no signatures; its signature matcher is not built yet ([its roadmap](https://github.com/CodaLilitari/katana-recomp/blob/main/docs/roadmap.md#phase-1-analysis-tools-mostly-done)). The new signature sets are needed for the native replacements, after the baseline runs.
3. **MK4 PC, side by side.** Use OpenMK4's reference executable (the 1998 CD build, chosen 16 December), and mk4decomp's names for it, to name what Gold shares with the PC game. Credit mk4decomp in `NOTICE` when its names are used.
4. ~~**Phase 1**: recompile, build headless with logged library stubs, run to the first device wait.~~ — done, and Phase 2 with it (M1–M5 above). Toolkit-side leftovers from Phase 0: CDDA still wants a libFLAC on Windows (WSL's `libFLAC.so.14` covers exports and runs), and `test_runtime.py`'s bare-`clang` PATH default still fails on this PC.

## Publishing

Published on 16 December 2026: [CodaLilitari/OpenMKGold](https://github.com/CodaLilitari/OpenMKGold), public. Red created the repository through Andrei's browser and pushed from the cloud workspace; a fresh `git clone --recurse-submodules` brings in katana-recomp at `74b664a`. No GitLab mirror yet; add one as OpenDemolition and katana-recomp have, if wanted.

## Setting up

- Clone with `--recurse-submodules`, or run `git submodule update --init`, to get `katana-recomp/`.
- Keep the disc image, MK4 PC and everything extracted from them outside the checkout.
- `python -B -m unittest discover katana-recomp/tests` and `python -B katana-recomp/tools/test_runtime.py` check the toolkit without a disc.
