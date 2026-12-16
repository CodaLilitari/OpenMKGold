# Sound on the baseline (US V1.006)

Mortal Kombat Gold uses **three distinct audio layers** during a run, all now working on the katana-recomp baseline (`katana-recomp` [`4c2c799`](https://github.com/CodaLilitari/katana-recomp/commit/4c2c799)) with zero runtime warnings and verified stereo output via `KR_AUDIO`:

1. **Sofdec FMV movie audio — `MANATEE.DRV` (1999.03.18)**
2. **Gameplay SFX & announcer speech — `AUDIO64.DRV` v1.80c.2**
3. **Background music — 50 Red Book CD-DA tracks (tracks 4–52) via GD-ROM `CMD_PLAY`**

## Driver switching at runtime

Gold dynamically swaps between the two AICA ARM drivers on disc:

1. **Boot (`cycle ~75M`)**: `amInit` (`0x8C172902`) installs `/AUDIO64.DRV` (20,732 bytes, LBA `219071`, SHA-256 `2c19fe6f…7f4d`) and initializes CD-DA (`0x3E`).
2. **Each Sofdec movie (`MVMIDWAY.SFD` at `1.046B`, `MVEUROCM.SFD` at `3.153B`, `MVINTRO.SFD`, …)**: `DcMovie_InitManatee` (`0x8C05E720`) stops AUDIO64, calls `sdDrvInit` (`0x8C027554`) → `sdMemClear` (`0x8C0281B0`, filling all 2 MiB of AICA RAM with `0x41474553` `"SEGA"`), uploads `/MANATEE.DRV` (33,568 bytes = 32-byte `"SDRV"` header + 33,536-byte ARM binary, LBA `236859`, SHA-256 `12c461d7…5afc`), and loads `/STREAM.MLT` (288 bytes, LBA `537158`) via `sdMultiUnitDownload` (`0x8C027AB0`) into the PCM bank table at AICA `0x14180`.
3. **Return to Title / Menus / Gameplay (`cycle ~5.876B`)**: `amInit` reloads `/AUDIO64.DRV` over the `"SEGA"`-filled AICA RAM.

## Root causes resolved (`katana-recomp` `4c2c799`)

| Layer | Root cause on prior baseline | Fix (verified from driver ARM binaries) |
| --- | --- | --- |
| `AUDIO64.DRV 1.80c.2` reload | `kr_aica_control_write` left `0xB200..0xB403` filled with `sdMemClear`'s `"SEGA"` (`0x41474553`), causing `_acSetHostCommand` (`0x8C1712D2`) to fail `acCdInit()` and permanently break `amInit` (`64` `amErrorSet` errors; `0` fight SFX). | Clear request ring `0xB200..0xB3FF` and doorbell `0xB400` on AUDIO64 reset release, matching real `AUDIO64.DRV`'s startup drain (`0x016C`/`0x39A0`). `amErrorSet` drops `64 → 0`. |
| `AUDIO64.DRV 1.80c.2` mixing | `1.90h.2` `0xAD` reads direct send from `packet[10]` (always `0x00` in Gold), muting every `1.80c.2` SFX; `0x3E` initialized CD-DA sends to `0, 0`. | Disassembly of `1.80c.2` (`0x4720`, `0x46D0`, `0x4868`, `0x3D00`): `0x96` and `0xAD` carry 4-bit `DISDL` in `packet[3]` (leaving `TL=0`), `0x95` is DSP-only (unmodelled), and `0x3E` enables CD-DA sends at full level (`15, 15`, pans `0x0F, 0x1F`). Gated on `is_180c` so `1.90h.2` (OpenDemolition) is untouched. |
| `MANATEE.DRV` movie audio & voice-struct units | `MANATEE.DRV` was unrecognized; `0x13400` stayed `0x53` (`"SEGA"`), so `sdSysServer` (`0x8C028518`) returned `SDD_ERR_DRV_BUSY` and Sofdec ran unsynced against a zero cursor. `0x13600` had been misattributed to AUDIO64 `1.80c.2`. | Recognize Manatee's `0xC4=0x13600 / 0xC8=0x13400 / 0xD0=0x13200 / 0xEC=0` header (`0x043C`, `0x0170`–`0x0184`), drain `0x13200` on byte doorbell `0x13400` (`0x21`/`0x22`/`0x25`/`0x26`/`0x2E`), stream bank table `0x14180` (`0x0E`/`0x0F`) through `kr_mixer`, and publish proven sample-indexed structs at `0x13A00 + ch*32` (`+0` status, `+12` loops, `+20` total samples, `+24` position; verified at `0x65D8`–`0x6684`). |
| CD-DA music (`CMD_PLAY` `20`) | `DcCdda_PlayTrack` (`0x8C05FD20`) passes `repeat = -1` (`0xFFFFFFFF`) to `gdFsDaPlay` (`0x8C043208`), which `kr_disc.c` rejected as `> 15`. | Map `repeat == 0xFFFFFFFF` to indefinite `15` (still rejecting `16..0xFFFFFFFE`). |
| AICA DSP MPRO init | `acDspReset` (`0x8C1713A2`) zeroes `0xA0703BFC..0xA0703400`, emitting 8 `unhandled write32` warnings. | Silently accept unmodelled AICA DSP MPRO writes (`0x00703400..0x00703BFC`) in `kr_dev.c`. |

## Measured audio digests (`KR_AUDIO`)

Measured on WSL Linux GCC with `katana-recomp` `4c2c799` across the four pinned reference cases (`tools/check_startup.py`). With `tracks/` (data tracks only), output mixes Manatee stereo PCM16 movies and AUDIO64 `1.80c.2` ADPCM SFX; with the `.chd` image directly, `libchdr` also streams all 50 Red Book CD-DA music tracks (tracks 10, 35, 29, 30, 22 in `arcade`). Game execution and `check_startup.py` digests are identical between `tracks/` and `.chd`.

| Case | Cycles | Duration | `tracks/` audio (`fnv64`) | `.chd` audio (`fnv64`) | Peak | Notes |
| --- | ---: | ---: | --- | --- | ---: | --- |
| `logos` | 6.0B | 30.00 s | `b28a91562f63eacb` | `b28a91562f63eacb` | 32768 | `MVMIDWAY.SFD` (10.15 s) + `MVEUROCM.SFD` (13.55 s) stereo Manatee PCM16; identical on tracks & CHD (no CD-DA yet) |
| `title` | 7.5B | 37.50 s | `f24016b237184f6b` | `b5e585b4cb2bf115` | 32768 | Adds Title screen CD-DA Track 10 (`repeat=15`) on CHD (`rms 3,046–5,752`, `diff/rms 0.085–0.187`) |
| `arcade` | 20.0B | 100.00 s | `c4fb2fbbedbe30ab` | `38ca42af1da70750` | 32768 | Both FMVs + 61 AUDIO64 `1.80c.2` `0x90`/`0xAD` SFX & speech (57 end-of-sample IRQs, 0 `amErrorSet`) + 6 CD-DA tracks on CHD |
| `versus` | 23.0B | 115.00 s | `b712905626f603bb` | `5930ce745ff5d4c7` | 32768 | Both FMVs + 2P menu/fight AUDIO64 SFX + CD-DA music on CHD |
