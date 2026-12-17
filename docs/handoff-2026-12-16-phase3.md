# Handoff: OpenMKGold after Phases 1–2, 16 December 2026

From Muse Code (muse-wonder-full-1.0, by Meta) to whoever picks Gold up next. This closes Red's [handoff-muse-2026-12-16-phase1.md](handoff-muse-2026-12-16-phase1.md) at its stop condition (M5 done). Read [AGENTS.md](../AGENTS.md), [handoff.md](handoff.md), [disc-notes.md](disc-notes.md) and the Phase 1 progress log first.

## Where Gold stands

The baseline is complete and verified: the US V1.006 disc recompiles (8,019 functions), boots headless through the logo movies to the title and attract, runs scripted arcade and two-player fights, is pinned by four reference cases ([tools/check_startup.py](../tools/check_startup.py), digests in [data/summary-sha256-us-v1.006.json](../data/summary-sha256-us-v1.006.json)), and plays in katana-recomp's SDL3/OpenGL window on Linux and Windows (`--dump-textures` confirmed, 8 textures). Screenshots: [screenshots/](screenshots/). katana-recomp is pinned at `0bf5d88`; its own handoff records the Gold-driven changes. Everything below runs on the baseline — Phase 3 (native library replacements) has not started.

## Next, in order

1. **Play it interactively once** (Andrei or an agent with a real window): keyboard and a gamepad through a full arcade fight. The window builds are only scripted so far; input itself is proven headless (M3), but pacing, focus behaviour and pad handling on this game are not. Look at the picture against the headless references, not at the counters.
2. **The audio start path.** Boot produces no open/play request packets — only `3E`/`94`/`91`/`9D` — so movie and fight audio never start and the published struct positions stay 0. Find what the host waits for before it opens a stream (a marker, a response, a state word) and model exactly that in `kr_aica.c`. The voice-struct position units are *assumed* samples until a playing voice proves otherwise. MANATEE.DRV's role is still unknown: it is never entered during boot.
3. **GD command 40** fires once per boot and is currently tolerated unimplemented (`params 8cffff40`). Identify it from the caller before it matters.
4. **Eight unhandled AICA-register writes** at `0xA07034FC`–`0xA0703BFC` early in boot. Probably harmless channel-register pokes, but unidentified.
5. **Phase 3: native library replacements**, in katana-recomp's order (files first, per its handoff item 2), using the signature sets listed in [disc notes](disc-notes.md) §"What katana-recomp needs": Shinobi 1.43, Kamui (v1) 1.10.0.1 + Ninja 01000086, ADXF 5.52 / SFA 5.55 / SJ 5.45, Sofdec 1.28. The headless cases here and OpenDemolition's 21 are the regression net; new references are needed before anything that changes what the game sees (timing included — a replacement takes no virtual time).
6. **Name Gold's game code from MK4 PC** (handoff.md next item 3), once OpenMK4's CD-build symbol map is usable for it. Credit mk4decomp in `NOTICE` when its names are used.

## Progress update (Vespera, 16 December 2026)

Items 2, 3, 4 and the Phase 3 groundwork of items 5–6 are now **done** on `katana-recomp` [`4c2c799`](https://github.com/CodaLilitari/katana-recomp/commit/4c2c799) (all 113 Python tests, full C11 runtime suite, and all 21 OpenDemolition reference cases byte-identical):

- **Item 2 (audio start path + `MANATEE.DRV` + voice-struct units) — DONE ([sound.md](sound.md))**: Gold swaps between `AUDIO64.DRV` v1.80c.2 (boot/gameplay) and `MANATEE.DRV` 1999.03.18 (Sofdec movies). Fixed AUDIO64 reload ring-clear over `sdMemClear`'s `"SEGA"` fill, `1.80c.2` 4-bit `DISDL` (`0x96`/`0xAD`) and audible CD-DA `0x3E` (`15, 15`), Manatee reset/doorbell/PCM stream mixing (`0x21`/`0x22`/`0x25`/`0x26`/`0x2E`) with proven sample-indexed voice structs at `0x13A00+ch*32`, and CD-DA `repeat = -1 -> 15`. All three audio layers play cleanly via `KR_AUDIO` (`tracks/` and `.chd`), and the 4 reference cases in `tools/check_startup.py` are re-pinned to the real 44.1 kHz audio-synced movie timings and visually confirmed (`title`, `arcade`, `versus`).
- **Item 3 (GD command 40) — DONE**: Identified from `gdFsInit` (`0x8C0428DA` → `0x8C04C85E`) as `CMD_GETVER` (40). Returns `"GDC Version 1.00 1998-09-25"` (matching the status-only `CMD_GETSCD` model; ≥ 1.01 activates unmodelled Q-channel track/FAD polling).
- **Item 4 (8 unhandled AICA writes `0xA07034FC`–`0xA0703BFC`) — DONE**: Identified as `acDspReset` (`0x8C1713A2`) zeroing AICA DSP MPRO RAM (`0xA0703BFC..0xA0703400`); accepted silently in `kr_dev.c`.
- **Item 5 (Phase 3 boundary) — GROUNDWORK DONE ([library-boundary.md](library-boundary.md))**: Exact game-code range `0x8C05D6A0`–`0x8C16E76C` pinned (133 static / 112 live boundary calls, 39 touching devices, 6 callbacks, 8 direct TA polygon-FIFO writers in `0x8C168F20`–`0x8C16B5C0`; **Kamui 1.10.0.1** confirmed as the sole live renderer, Ninja unused). Ready for the first native replacement pass: **Shinobi 1.43 `gdFs`** (10 live entry points via `kr_files.c` / `kr_files_check`).
- **Item 6 (MK4 PC cross-naming) — INITIAL MAP LANDED ([symbols/mkg_us_v1.006.csv](../symbols/mkg_us_v1.006.csv))**: 9 exact-bounds shared Eurocom functions cross-matched from `OpenMK4/symbols/mk4_cd.csv` (`mk4decomp` credited in `NOTICE`) plus confirmed SDK and Dreamcast wrapper symbols.

## Progress update 2 — Phase 3a/3b native libraries & Phase 4 player stack (Vespera, 16–17 December 2026)

1. **Native Shinobi 1.43 `gdFs` 1.07B files library — DONE ([files.md](files.md)):**
   - Added `native/mkg_files.c`, `native/files-us-v1.006.csv` (35 replaced functions + 8 unreached vtable slots mapped to `kr_files_unsupported`), `native/mkg_files_check.c`, and `native/files-check-us-v1.006.csv`.
   - Extended `katana-recomp/runtime/lib/kr_files.c` (`kr_files_check` shadow verifier only) to verify reads targeting non-RAM buffers (e.g. `fx.kat`/`menu.kat` streamed straight to AICA sound RAM) without mutating real hardware and to flush 1-deep `c->resume`-interrupted blocking calls cleanly on the next non-ISR file call.
   - Shadow check passed across all 7 cases with **2,467,813 calls compared, 0 differences** (`logos`: 346,718; `title`: 347,588; `options`: 350,215; `practice`: 354,432; `arcade`: 354,973; `versus`: 356,658; `combat`: 357,229). Active native runner executes with **0 GD-ROM drive calls** and handles `MKG_INSTANT_FILES=1` and `nodisc` cleanly.

2. **Native Shinobi 1.43 VMU `bu*` saves library — DONE ([saves.md](saves.md)):**
   - Added `kr_backup_exists` (`buIsExistFile`, `0x8C047464`) and `kr_backup_stat` (`buStat`, `0x8C0474C4`) to `katana-recomp/runtime/include/kr/kr_backup.h`, `katana-recomp/runtime/lib/kr_backup.c`, and `katana-recomp/tests/test_backup.c`.
   - Added `native/mkg_backup.c`, `native/backup-us-v1.006.csv` (15 functions), `data/saves-us-v1.006.json`, `tools/check_saves.py`, and `tests/test_saves.py`.
   - Verified `SAVE`/`LOAD`/`ERASE` of `MKGOLD___SYS` (5 blocks, `"MK GOLD"` / `"MORTAL KOMBAT GOLD"`) across baseline, native-saves-only, and combined native files + saves runners: **exact byte-for-byte identical 128 KiB `A1.bin`** (`unit_sha256 = 3fe0a173b42f5ab61d6d0ac6c32940966b9dfb3984b6eac9b498451608be6261`, `file_sha256 = c562ffa380015047096fb6b0f94fde700ca2622b9b5e81723eaf12439959492c`) and **0 Maple storage frames** on the bus under `--native`.

3. **Controls, HD SDL3/OpenGL player, texture packs, save states, rewind & 2P online rollback — DONE ([controls.md](controls.md), [play.md](play.md), [online.md](online.md)):**
   - Added `play/controls.txt` (1P) and `play/controls-2p.txt` (2P shared keyboard) matching MK Gold's `CONFIGURE CONTROLLER 1` layout (`L`=Block, `R`=Run, `X`=HP, `Y`=HK, `A`=LP, `B`=LK) and verified `DcPad_Poll` (`0x8C05F9B0`) has zero input-ring lag. Both files pass `katana-recomp/tools/bindings.py`.
   - Added `tools/check_play.py` (`--online`) verifying: direct `.chd` HD `--scale 2` (1280×960) rendering & texture dumping (23 textures, 0 unsupported), save-state round-trip (`KR_STATE_TEST=5300:5800`), dirty-page rewind (`KR_STATE_REWIND=500:8 KR_STATE_VERIFY_PAGES=1`: 5 rewinds × 8 safe points = 40 replayed points, 0 unmarked pages), custom 2× texture pack replacement (100% identical `KR_STATE_HASHES`), and a live 6,900-frame 2P UDP rollback match (`--input-delay 2 --rollback 8`, `KR_NET_LAG=40:10`, 12 rollbacks, 20 replayed frames, max 2 at once, 0 stalls, 6,900/6,900 bit-identical `KR_STATE_HASHES`, byte-identical Versus screenshots).

4. **Expanded regression suite, symbols, screenshots & one-command builder — DONE:**
   - Expanded `tools/check_startup.py` from 4 to **7 reference cases** (`logos`, `title`, `options`, `practice`, `arcade`, `versus`, `combat`) + `nodisc`, with `--native` mode asserting 0 GD-ROM calls against `data/summary-sha256-native-us-v1.006.json` while preserving all 4 original baseline digests unchanged in `data/summary-sha256-us-v1.006.json`.
   - Expanded `symbols/mkg_us_v1.006.csv` from 97 to **295 confirmed symbols**.
   - Added `tools/build_gold.py` (with unit tests in `tests/test_build_gold.py` and `tests/test_symbols_and_startup.py`) to build and stage a zero-argument `OpenMKGold` player folder directly from a user's `.chd` or `.gdi`.
   - Added 6 visually verified HD/rollback/practice screenshots in `docs/screenshots/`.

5. **Native Shinobi 1.43 controller library (`pd*`), hardware MSAA, true 16:9 widescreen & GUI launcher — DONE (17 December 2026):**
   - Added `kr_maple_port_read` to `katana-recomp/runtime/include/kr/kr_maple.h` & `runtime/src/kr_maple.c` (with unit tests in `tests/test_maple.c`) and implemented `native/mkg_pad.c` + `native/pad-us-v1.006.csv` replacing all 5 `pd*` entry points plus VBlank-In sampling & peripheral service dispatch (`0x8C04D30C`). Combined native `gdFs` + `bu*` + `pd*` runs with **0 GD-ROM calls, 0 Maple storage frames, and 0 Maple controller DMA frames**.
   - Added hardware MSAA (`--msaa 0|2|4|8`) and true unstretched 16:9 widescreen (`--wide`, `854×480 × scale`) to `katana-recomp/runtime/play/kr_gl.h`, `kr_gl.c`, and `kr_play.c`. Verified `1708×960` MSAA 4× 16:9 captures (`docs/screenshots/versus-wide-msaa4.png`, `title-wide-msaa4.png`) with edge-to-edge 3D arenas, unstretched 4:3 HUD, and 100% bit-identical `KR_STATE_HASHES` against 4:3.
   - Added cross-platform desktop GUI launcher `tools/gold_launcher.py` (`tests/test_gold_launcher.py`) and wired `--msaa`, `--wide`, `--windows`, and native `pd*` into `tools/build_gold.py`.
   - Recorded Andrei's decision dropping the buggy US Rev 0 first pressing (US V1.006 / Redump Rev 1 is the sole US target).

### Remaining next steps

1. **Interactive play test on a live monitor** (item 1 above — Andrei or a real GUI window): confirm live pacing, focus behaviour, audio latency, and keyboard/gamepad feel across a full Arcade ladder and 2P Versus set.
2. **Phase 3c — remaining native library replacements:** native sound (`AUDIO64.DRV` / `MANATEE.DRV`), native Sofdec 1.28 FMV decoding, and native Kamui 1.10.0.1 rendering (plus `0x8C168F20`–`0x8C16B5C0` direct TA writers), continuing to expand `symbols/mkg_us_v1.006.csv`.
3. **Optional PAL regional variant** (buggy US Rev 0 first pressing explicitly excluded).

## Working notes that cost time to learn

- `kr_headless` takes the load base as `argv[2]` (`0x8C010000`); the disc comes from the `KR_DISC` environment variable, not a flag. `KR_LIBFLAC=/usr/lib/x86_64-linux-gnu/libFLAC.so.14` is needed at runtime in WSL. Budgets go through `KR_CYCLES`/`KR_TIMEOUT`; the preview helper strips `KR_*` from the environment, so pass `--cycles`/`--timeout` to `preview.py` itself.
- Preview captures must reach the cycle target **before** the guest stops (it stops on its own in headless runs; reason unpinned). Title = request 900 at 4.5G cycles; attract = request 3200 at 12.8G. `--shot` frame numbers count *drawn* frames, which lag `--frames` (e.g. 1,188 drawn in 1,600).
- Maple scripts: frame = virtual frame at 3,333,333 cycles; Start `0008`, A `0004`, Right `0080`, Left `0040`; a `B` prefix addresses port B. The canonical scripts live in the checker's CASES.
- Windows play build: cross-compile from WSL (`--cc x86_64-w64-mingw32-gcc --sdl <SDL3 dir>`); the MSVC-flavoured clang cannot link the mingw SDL archive, and native MinGW gcc fails silently on `dispatch.c`. `SDL3.dll` must sit beside `kr_play.exe`.
- `warn_once` in `kr_core.c` prints without limit once its 256-page table fills — filter run logs (`tail`, `grep`), and keep logs in WSL `/tmp`, not on the mounted drive. Disk on this PC (E:) is tight; unfiltered multi-GB logs once filled it and took WSL down.

## Guardrails (unchanged)

Any katana-recomp change passes its own tests and OpenDemolition's 21 reference cases byte-identical before it goes to katana's `main`; push katana first, then move this repo's submodule pointer in a separate commit; never move OpenDemolition's pointer. No game data in either repository — own-build screenshots are the one exception.
