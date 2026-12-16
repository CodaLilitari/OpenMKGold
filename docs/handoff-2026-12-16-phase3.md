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

### Remaining next steps

1. **Interactive play test** (item 1 above — Andrei or a real GUI window): verify pacing, focus, keyboard/gamepad, and live sound across the full arcade loop (try passing the `.chd` directly so CD-DA music plays alongside FMVs and fight SFX).
2. **Phase 3a — native `gdFs` files replacement**: write `native/files-us-v1.006.csv` covering the 10 live `gdFs` entry points in [library-boundary.md](library-boundary.md), shadow-verify call-for-call with `kr_files_check`, then switch active using function-wait controller scripts.
3. **Phase 3b — native sound, controller/saves, Sofdec, Kamui 1.10** in katana-recomp's order, expanding `symbols/mkg_us_v1.006.csv` alongside each subsystem.

## Working notes that cost time to learn

- `kr_headless` takes the load base as `argv[2]` (`0x8C010000`); the disc comes from the `KR_DISC` environment variable, not a flag. `KR_LIBFLAC=/usr/lib/x86_64-linux-gnu/libFLAC.so.14` is needed at runtime in WSL. Budgets go through `KR_CYCLES`/`KR_TIMEOUT`; the preview helper strips `KR_*` from the environment, so pass `--cycles`/`--timeout` to `preview.py` itself.
- Preview captures must reach the cycle target **before** the guest stops (it stops on its own in headless runs; reason unpinned). Title = request 900 at 4.5G cycles; attract = request 3200 at 12.8G. `--shot` frame numbers count *drawn* frames, which lag `--frames` (e.g. 1,188 drawn in 1,600).
- Maple scripts: frame = virtual frame at 3,333,333 cycles; Start `0008`, A `0004`, Right `0080`, Left `0040`; a `B` prefix addresses port B. The canonical scripts live in the checker's CASES.
- Windows play build: cross-compile from WSL (`--cc x86_64-w64-mingw32-gcc --sdl <SDL3 dir>`); the MSVC-flavoured clang cannot link the mingw SDL archive, and native MinGW gcc fails silently on `dispatch.c`. `SDL3.dll` must sit beside `kr_play.exe`.
- `warn_once` in `kr_core.c` prints without limit once its 256-page table fills — filter run logs (`tail`, `grep`), and keep logs in WSL `/tmp`, not on the mounted drive. Disk on this PC (E:) is tight; unfiltered multi-GB logs once filled it and took WSL down.

## Guardrails (unchanged)

Any katana-recomp change passes its own tests and OpenDemolition's 21 reference cases byte-identical before it goes to katana's `main`; push katana first, then move this repo's submodule pointer in a separate commit; never move OpenDemolition's pointer. No game data in either repository — own-build screenshots are the one exception.
