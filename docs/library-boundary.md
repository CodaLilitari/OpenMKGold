# The library boundary (US V1.006)

OpenMKGold offers a [true native C port](native.md) and a separate [statically recompiled version](play.md#choose-how-to-play). The native port runs the C routines in [port](../port) and [engine](../engine). Recomp builds a player from the program on the user’s disc.

This page documents the **earlier reference build** used to map the boundary between Eurocom’s game code and the Sega and CRI libraries. The [reference architecture](https://github.com/CodaLilitari/katana-recomp/blob/main/docs/architecture.md) let us run recompiled libraries against device models and compare individual calls as we replaced them with native code.

## Exact game-code range

Inspecting `1ST_READ.BIN` (SHA-256 `05185248…d1e37a`, base `0x8C010000`, 8,019 functions) settles the Phase 0 open question on the true game/library split: Eurocom's compiled game code is **one contiguous, 32-byte-aligned block**:

- **Game code**: **`0x8C05D6A0`–`0x8C16E76C`** (first 32-byte-aligned game init function `0x8C05D6A0` through the final game function `0x8C16E760`, right before `crt0` at `0x8C16E76C` calling `main` at `0x8C05E440`).
- **Low SDK block (`0x8C010000`–`0x8C05D69F`)**: CRI Sofdec 1.28 / ADX / ADXF 5.52 / SFA 5.55 / SJ 5.45 (including the inner MPEG/YUV decoders at `0x8C055660`–`0x8C05D290`), Manatee `sd*` (`0x8C027xxx`), Kamui 1.10.0.1 (`0x8C02B100`–`0x8C032FFF`), and Shinobi 1.43 (`0x8C0419B8`–`0x8C050B94`).
- **High SDK block (`0x8C16E76C`–`0x8C17A02C`)**: `crt0`, high-linked Shinobi (`syStart`, `syCbl`, `syRtc`, `syG2`, GD-ROM BIOS stubs `0x8C16F5E8`+), Audio64 / AM (`ac*`/`am*` `0x8C16FA48`–`0x8C1755FF`), and C runtime / libgcc (`0x8C175600`–`0x8C17A02C`).

Note: Eurocom compiled a small set of thin C wrappers directly into the start of the game-code block (`0x8C05E720` `DcMovie_InitManatee`, `0x8C05EE00`–`0x8C05F2C0` `DCDRAW.cpp`, `0x8C05FD20` `DcCdda_PlayTrack`, `0x8C05FFE0` `amSoundPlayRaw`, `0x8C060F00`–`0x8C0612E0` `MyFile*`, `0x8C061560` `_amVoiceIssueCallback`). Because they sit inside Eurocom's 32-byte-aligned block and call directly into the SDK functions below, keeping the boundary at `0x8C05D6A0:0x8C16E76C` exposes the clean SDK surface underneath them.

## Static boundary

[data/library-boundary-us-v1.006.tsv](../data/library-boundary-us-v1.006.tsv) lists every function outside `0x8C05D6A0`–`0x8C16E76C` called directly by game code: **133 functions** (**57** reach hardware, **76** do not; 957 register-indirect calls in the game range are covered by the runtime profile below). Reproduce with [reference tools at `4c2c799`](https://github.com/CodaLilitari/katana-recomp/commit/4c2c799):

```sh
python3 -B katana-recomp/tools/boundary.py ../boot/1ST_READ.BIN \
  --game 0x8C05D6A0:0x8C16E76C \
  --names symbols/mkg_us_v1.006.csv \
  --tsv data/library-boundary-us-v1.006.tsv
```

| Range | Functions | Direct callers | With hardware | Family | Phase 3 plan |
| --- | ---: | ---: | ---: | --- | --- |
| `0x8C010000`–`0x8C026FFF` | 11 | 11 | 5 | CRI Sofdec 1.28 / `mwPly*` / `mwMng*` | Native MPEG-1 video + stereo PCM |
| `0x8C027000`–`0x8C02B0FF` | 7 | 16 | 3 | Manatee `sd*` (`sdDrvInit`, `sdMultiUnitDownload`) | Retired with native Sofdec |
| `0x8C02B100`–`0x8C03FFFF` | 21 | 32 | 15 | Kamui 1.10.0.1 (`kmInitDevice`, `kmRender`, `kmLoadTexture`, …) | Native textures & render control; TA translator stays for game's polygon FIFOs |
| `0x8C040000`–`0x8C050FFF` | 43 | 53 | 14 | Shinobi 1.43 (`gdFs*`, `pd*`, `bu*`, `syInt`, `syHw`, `syChain`) | Replace by family: **files (`gdFs`) first**, then controller (`pd`), saves (`bu`), timing (`sy`) |
| `0x8C16E76C`–`0x8C16F9FF` | 6 | 6 | 6 | `crt0` + high-linked Shinobi (`syStart`, `syRtc`, `syG2`) | Replace with system/timing |
| `0x8C16FA00`–`0x8C175600` | 32 | 43 | 13 | Audio64 / AM (`acDigi*`, `acDspReset`, `amInit`, `amHeap*`, `amBank*`) | Native mixer (`kr_mixer`) directly under `ac*`/`am*` |
| `0x8C175600`–`0x8C17A02C` | 13 | 41 | 1 | C library / libgcc / heap | Stays recompiled |

## Runtime profile across all 4 reference cases

[data/boundary-profile-us-v1.006.tsv](../data/boundary-profile-us-v1.006.tsv) merges `KR_BOUNDARY=8c05d6a0:8c16e76c` across `logos` (6B), `title` (7.5B), `arcade` (20B) and `versus` (23B) (**90,917 interrupts**, zero dropped/overflow/unfinished entries):

- **112 library functions called live** (**39** touch hardware devices; **17** are table thunks that tail-jump to their implementations). Of the 133 static functions, 92 ran and 41 were not exercised in these 4 cases (mainly VMU save/format and options paths); 20 additional functions were reached through thunks/pointers.
- **Live renderer settled (Phase 0 open question)**: MK Gold renders exclusively through **Kamui 1.10.0.1** (`0x8C02B14C`–`0x8C032D9C`, 10,659 `kmRender` / `kmFlipFrameBuffer` calls, 79 `kmLoadTexture` uploads) plus the 8 direct TA polygon-FIFO writers below. **Ninja 01000086 is never called** (0 entries in `0x8C033000`–`0x8C041000`).

### Direct hardware accesses by game code (stays native)

Only **8 game functions** touch hardware directly, and they touch **only** the Tile Accelerator polygon FIFO (`ta-poly`) and store-queue control (`QACR0`/`QACR1`) — zero PVR registers, zero Holly/Maple/GD-ROM/AICA/timer registers, zero direct VRAM reads:

| Function | Calls | Device accesses |
| --- | ---: | --- |
| `0x8C168F20` | 35,870 | `sq-control:35870` |
| `0x8C169220` | 54,707,247 | `sq-control:322998`, `ta-poly:54384249` |
| `0x8C169880` | 10,534,136 | `sq-control:1613614`, `ta-poly:8920522` |
| `0x8C169C80` | 79,286 | `sq-control:53956`, `ta-poly:25330` |
| `0x8C16A340` | 10,402 | `sq-control:2972`, `ta-poly:7430` |
| `0x8C16A4E0` | 67,648 | `sq-control:19328`, `ta-poly:48320` |
| `0x8C16A8A0` | 12,008 | `sq-control:1264`, `ta-poly:10744` |
| `0x8C16B5C0` | 392,091 | `sq-control:112026`, `ta-poly:280065` |

All other console hardware sits cleanly behind SDK library calls.

### Callbacks into game code

Only **6 functions** inside `0x8C05D6A0`–`0x8C16E76C` are entered from outside the game range:

| Function | Name | Calls | Caller / role |
| --- | --- | ---: | --- |
| `0x8C16E760` | game startup stub | 4 | initial entry |
| `0x8C05E440` | `main` | 4 | `crt0_start` (`0x8C16E76C`) |
| `0x8C05DDE0` | VMU init callback | 4 | Shinobi `bu` (`0x8C046CAE`) |
| `0x8C060D60` | `amFile` open/read hook | 86 | Audio64 `amFileGetSize`/`amFileLoad` (`0x8C172BF2`) |
| `0x8C061520` | `syInt` register hook | 12 | Audio64 `acIntInit` (`0x8C16FD40`) |
| `0x8C061540` | `syInt` unregister hook | 8 | Audio64 `acIntShutdown` (`0x8C16FCF6`) |

## Phase 3 replacement order (files first)

1. **Files (`gdFs` 1.07B — 10 live entry points)** — smallest, cleanest first family, matching the shared runtime’s `runtime/lib/kr_files.c` pattern (`kr_files_check` shadow verification first):
   - `gdFsInit` (`0x8C042AAA` → `0x8C0421DC`, 4 calls)
   - `gdFsOpen` (`0x8C04229A` → `0x8C042F4C`, 417 calls)
   - `gdFsClose` (`0x8C0419B8`, 417 calls)
   - `gdFsGetFileSize` (`0x8C0419F0`, 238 calls)
   - `gdFsRead` (`0x8C041AE2`, 195 calls, **27,871 sectors**)
   - `gdFsGetDrvStat` (`0x8C042350` → `0x8C043100`, 9,751 calls)
   - `gdFsDaPlay` (`0x8C042380` → `0x8C043208`, 16 calls)
   - `gdFsDaStop` (`0x8C0423B0` → `0x8C04340C`, 99 calls)
   - `gdFsDaPause` (`0x8C0423C8` → `0x8C0434B6`, 36 calls)
   - `gdFsSetErrFunc` (`0x8C042322` → `0x8C0431C8`, 4 calls)
   - Note: game code makes **zero** direct `ADXF_*` calls (CRI ADX/ADXF is only used internally by Sofdec during movies).
2. **Sound (`ac*`/`am*` Audio64 + Manatee `sd*`)**: move `kr_mixer` directly behind `acDigiOpen`/`acDigiPlay`/`acDigiStop`/`acDigiClose`/`amHeap*`/`amBank*` (retiring `kr_aica.c`'s request ring once Sofdec is also native).
3. **Controller & Saves (`pd*` / `bu*`)**: native Maple input and VMU storage (`kr_backup.c`).
4. **Movies (Sofdec 1.28 `mwPly*`)**: native MPEG-1 + stereo PCM decoder (retiring the YUV converter and Manatee).
5. **Graphics (Kamui 1.10.0.1 `km*`) & System/Timing (`sy*`)**: native texture/render control while keeping the TA translator for the 8 direct polygon-FIFO writers in `0x8C168F20`–`0x8C16B5C0`.
