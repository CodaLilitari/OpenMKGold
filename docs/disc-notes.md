# Disc notes: US V1.006 (T-9701N)

Everything here was read from the image whose hashes are in [data/known-files.json](../data/known-files.json), with katana-recomp's `tools/dcdisc.py` (via `tools/mkg_disc.py`) and its `sh4scan.py` / `strxref.py` / `hwscan.py` / `boundary.py` over the extracted `1ST_READ.BIN`, all outside this checkout. Guesses are marked as guesses. Plain addresses are SH-4 virtual addresses in this release's `1ST_READ.BIN` (SHA-256 `05185248…d1e37a`, load address `0x8C010000`, so VA = `0x8C010000` + file offset); disc positions are LBAs of this GD-ROM.

## Image

The reference image is a CHD v5 (`Mortal Kombat Gold (USA).chd`, 596,038,019 bytes, SHA-256 `db850a50…634b30`, CHD SHA-1 `1717cba7…b78734`, CHD raw SHA-1 `3276664c…ad14ef`; full hashes in [data/known-files.json](../data/known-files.json)). The CHD header (124 bytes) declares compressors `cdlz`, `cdzl`, `cdfl`, hunk size 19,584 bytes, unit size 2,448 bytes and a logical size of 1,344,500,352 bytes. Three data tracks and fifty audio tracks make 549,150 frames in total (last track: LBA 218493 + 330,657 frames).

## Tracks

Read by `identify` from the image above; every track's first LBA is the previous track's first LBA plus its frame count.

| Track | Type | First LBA | Frames | Notes |
| --- | --- | --- | --- | --- |
| 1 | data | 0 | 606 | single-density area |
| 2 | audio | 606 | 44,394 | padding region before the high-density area (guess: mostly padding so track 3 lands on LBA 45000, as on other GD-ROMs) |
| 3 | data | 45000 | 34,243 | high-density area starts here: IP.BIN (16 sectors from LBA 45000) and the ISO 9660 descriptors; holds `/WARNING.DA` at LBA 78661 |
| 4–52 | audio | 79243 … 218043 | 450 … 6,901 each | 49 CD audio tracks |
| 53 | data | 218493 | 330,657 | the rest of the file system, at the outer edge; `1ST_READ.BIN` is at LBA 545910, near its end |

Counting track 2, the disc has 50 audio tracks. Nothing here says which audio track is which piece of music.

## IP.BIN

The 32,768-byte boot area at LBA 45000 hashes to SHA-256 `aaa5c2f6…729aa0` (full hash in [data/known-files.json](../data/known-files.json), which records every field below). Field offsets are IP.BIN byte offsets.

| Field (offset) | Value |
| --- | --- |
| Hardware ID (`0x00`) | `SEGA SEGAKATANA` |
| Maker ID (`0x10`) | `SEGA ENTERPRISES` |
| Device info (`0x20`) | `2F0A GD-ROM1/1` |
| Area symbols (`0x30`) | ` U` (North America only; leading space preserved) |
| Peripherals (`0x38`) | `0799A10` |
| Product number (`0x40`) | `T-9701N` |
| Product version (`0x4A`) | `V1.006` |
| Release date (`0x50`) | `19990909` |
| Boot file (`0x60`) | `1ST_READ.BIN` |
| Company (`0x70`) | `MIDWAY` |
| Title (`0x80`) | `MORTAL KOMBAT GOLD` |

### Which pressing? (likely the bug-fixed one)

Gold was first pressed on a gold-tinted disc and re-released about a month later, with fixes, on a red-tinted one ([game plan](game-plan.md#which-disc)). Both images Andrei has say `V1.006`, dated `19990909`, the US launch day.

On 16 December 2026 Andrei added a second image, a Redump-style set named `Mortal Kombat Gold (USA) (Rev 1)` (hashes in [data/known-files.json](../data/known-files.json)). Red compared it with the CHD: its IP.BIN has the same SHA-256 (`aaa5c2f6…729aa0`), and **all 375 files have the same LBA, size and SHA-256**, `1ST_READ.BIN` included. The two images carry the same game build.

Redump labels a later release of a disc "Rev 1", and the later release was the red bug-fix one, so this build is **likely the red re-release**. Then the CHD is the same release, and the earlier guess (the gold first pressing, from the launch-day date) was probably wrong. The bug fixes left the version and date in IP.BIN unchanged. Not certain until an image of the first pressing turns up: if its files differ from these, this is settled.

## File system

Volume ID `MKGOLD1`; 375 files, 676,785,117 bytes in total. The full list with LBAs, sizes and SHA-256 is [data/disc-files-us.tsv](../data/disc-files-us.tsv) (header `lba`, `size`, `sha256`, `path`; 375 rows, the verbatim output of `dcdisc.py hashes`, re-run and matched line for line when this note was written). By extension: 149 `.GEO` and 149 `.IMG` (model/texture pairs by name, guess), 46 `.SFD`, 25 `.KAT`, 2 `.DRV`, 1 `.PVR`, 1 `.DA`, 1 `.MLT` and the single `.BIN`, `/1ST_READ.BIN`. There are no `.AFS` or `.ADX` files (0 of each in the TSV), so CRI audio is not shipped as AFS archives here.

| Path (LBA, size) | What it is |
| --- | --- |
| `/1ST_READ.BIN` (LBA 545910, 6,326,337) | the boot executable (below) |
| `/WARNING.DA` (LBA 78661, 883,648; SHA-256 `f09a3b65…f920`) | the start-up warning screen (guess, from the name); the only file in track 3's range listed here |
| `/0GDTEX.PVR` (LBA 218718, 131,104) | a PowerVR texture (guess, from the extension); first file of track 53 |
| `/AUDIO64.DRV` (LBA 219071, 20,732), `/MANATEE.DRV` (LBA 236859, 33,568) | AICA (ARM) sound drivers loaded after boot; see below |
| `/STREAM.MLT` (LBA 537158, 288) | named with the drivers by the sound code; see below |
| `/CH_*.KAT`, `/FX.KAT` (LBA 227805), `/MENU.KAT` (LBA 236876) | 25 `.KAT` bundles, one per fighter by name plus effects/menu (guess, from the names) |
| `/MV*.SFD`, `/MVBIO*.SFD`, `/MVEND*.SFD` (e.g. `/MVMIDWAY.SFD`, LBA 519675) | 46 CRI Sofdec movies: logos, intro, bios and endings (guess, from the names) |
| `/*_GEO.GEO` / `/*_GEO.IMG` (e.g. `/WIND_GEO.GEO`, LBA 545359) | arena/character geometry and images (guess, from the names) |

### Is there code outside 1ST_READ.BIN?

For SH-4 code, no candidate was found: `/1ST_READ.BIN` (LBA 545910) is the only `.BIN` among the 375 files, and no other extension in the table is an SH-4 binary format by name. That is evidence from the file list, not proof — a `.KAT` bundle could in principle carry code (guess: the `.KAT` files are data bundles). Two files are code for the other CPU: the AICA ARM sound drivers `/MANATEE.DRV` (33,568 bytes, LBA 236859) and `/AUDIO64.DRV` (20,732 bytes, LBA 219071), plus `/STREAM.MLT` (288 bytes, LBA 537158). In `1ST_READ.BIN`, the strings `manatee.drv` and `stream.mlt` at `0x8C17A3C0` (file `+0x16A3C0`) are referenced by the function at `0x8C05E720`, and `audio64.drv` is referenced by the functions at `0x8C17282C` and `0x8C172902`; the `acSystemInstallDriver` / `amInit` error strings at `0x8C17C9DC`+ name the ARM-driver install path. So the post-boot loads found in Phase 0 are sound drivers into sound RAM, not SH-4 overlays.

## The boot executable

`1ST_READ.BIN` (6,326,337 bytes, LBA 545910, SHA-256 `05185248…d1e37a`) loads at `0x8C010000`, the Katana boot load address that every katana-recomp tool used here defaults to (for example `katana-recomp/tools/sh4scan.py --base`, default `0x8C010000`). Its first bytes are six `nop`s (`0x0009` ×6, then `0xD005` at file `+0x0C`), and file `+0x30` holds `Lib Handle Start` (`0x8C010030`). `sh4scan.py` at that base finds 8,019 functions covering 1,042,694 bytes of code (16.5% of the file), with 1,717 register-indirect `jsr`s it cannot resolve and no VBR table found; `strxref.py` finds 2,019 strings, 729 of them referenced from 358 functions. Library dispatch is heavily indirect (`Lib Handle Start`/`End` also at `0x8C0538D0`), so every boundary count below is a lower bound.

### Libraries (version strings in 1ST_READ.BIN)

| Library | Evidence (verbatim string @ VA, file offset) |
| --- | --- |
| Shinobi 1.43 | `Shinobi Ver 1.43 Build:Jul 23 1999 16:13:51` @ `0x8C053F79` (`+0x43F79`); ` Shinobi Library for Dreamcast Version 1.43` @ `0x8C053EFC` |
| Shinobi sub-libraries | `gdFs Ver 1.07` @ `0x8C053839`, `pdLcd Ver 1.03` @ `0x8C053865`, `pd Ver 1.46` @ `0x8C0538F1`, `pdVib Ver 1.01` @ `0x8C053949`, `syBt Ver 1.04` @ `0x8C0539A1`, `syFbr Ver 1.11` @ `0x8C0539D1`, `syTmr Ver 1.03` @ `0x8C053A01`, `syCache Ver 1.52` @ `0x8C053A35`, `syChain Ver 1.35` @ `0x8C053A6D`, `syHw Ver 1.06` @ `0x8C053A9D`, `syInt Ver 1.35` @ `0x8C053DB1`, `syMalloc Ver 1.35` @ `0x8C053DE5`, `sySq Ver 1.35` @ `0x8C053E1D`, `bu Ver 1.44` @ `0x8C053E49`, `kd Ver 1.45` @ `0x8C05423D`, `sd Ver 1.00.18` @ `0x8C0530E1`; a second, high-linked group `syStart Ver 1.07` @ `0x8C17C811`, `syCbl Ver 1.10` @ `0x8C17C845`, `syRtc Ver 1.02` @ `0x8C17C8D5`, `syG2 Ver 1.01.02` @ `0x8C17C905` |
| GD-ROM file system | `FSI Module: FSG / SHINOBI(GDFS)` @ `0x8C0530BC` |
| Kamui (v1) 1.10.0.1 | `KAMUI Ver 1.10.0.1 Build:Jul 09 1999 11:27:46` @ `0x8C053719` (`+0x43719`); the string `KAMUI` @ `0x8C05310C` is referenced by the functions at `0x8C02B14C` and `0x8C02B1DC`. This is the original Kamui, not Kamui2 |
| Ninja 01000086 | `Ninja Ver 01000086 Build:Apr 09 1999 19:34:49` @ `0x8C05359D`; `?SEGA Ninja Library` @ `0x8C053587`. Both strings are unreferenced in `strxref.py` output, so which of Kamui 1.10 and Ninja actually renders is unresolved (guess: both are linked; the live path needs call-site work) |
| CRI ADXF 5.52 | `ADXF Ver.5.52 Build:Apr 23 1999 14:38:48` @ `0x8C052689`; its error strings name its functions (for example `E9040803:can't get FAD of '%s'.(ADXF_LoadPartition)` @ `0x8C0520AC`) |
| CRI SFA 5.55 / SJ 5.45 | `SFA Ver.5.55 Build:Apr 23 1999 21:21:02` @ `0x8C051B21`; `SJ Ver.5.45 Build:Mar 16 1999 20:32:02` @ `0x8C051AE5` |
| CRI ADX core (version unresolved) | present only through error strings naming its functions — `ADXSTM_OpenFname` @ `0x8C051B4C` (function `0x8C01AB2E`), `ADXT_SetOutPan` @ `0x8C051C50` (function `0x8C01B4A8`). No `ADX Ver` string exists in the binary (0 hits), so the exact ADX version is unresolved beyond the 5.5x family its neighbours suggest (guess) |
| CRI Sofdec 1.28 / SFD 1.12 | `mwSfd Ver.1.28 Build:Apr 24 1999 00:58:24` @ `0x8C050BD1`; `CRI SFD  Ver.1.12` @ `0x8C05184E`, `MPS Version 1.12` @ `0x8C051CAC`, `MPV Version 1.12` @ `0x8C051F30`, `MWGSC Version 1.12` @ `0x8C052FB4`, `mwMng Ver.1.23` @ `0x8C053019`, `mwPly Ver.1.23` @ `0x8C053045`, `mwRna Ver.1.20` @ `0x8C05120D`, `mwRnv Ver.1.26` @ `0x8C053071`. The 46 `.SFD` files above are its movies |
| AICA sound (Manatee) | `manatee.drv` @ `0x8C17A3C0`, `audio64.drv` referenced from `0x8C17282C`/`0x8C172902`, and the `ac*`/`am*` driver error strings from `0x8C17C9DC` (for example `acSystemInstallDriver - driverSize is 0` @ `0x8C17D6C8`) |

No AFS version string was found (0 `AFS` library strings), matching the absence of `.AFS` files: ADXF appears to be used directly (guess, from those two absences plus the ADXF partition error strings).

### Belokk and the fighter-name table

The US V1.006 executable contains two strings for Belokk — `belokk` @ `0x8C17BEB8` (file `+0x16BEB8`, unreferenced in `strxref.py` output) and `Belokk Wins` @ `0x8C31C0A0` (file `+0x30C0A0`). No disc file is named for him (0 matches in [data/disc-files-us.tsv](../data/disc-files-us.tsv)).

A fighter-name table in the data section contains a 32-bit pointer to `belokk`. The first word is `0x12` (18). It precedes 24 name pointers, in this order — `scorpion`, `raiden`, `sonya`, `liu kang`, `sub zero`, `fujin`, `shinnok`, `reiko`, `quan chi`, `tanya`, `reptile`, `kai`, `jarek`, `jax`, `cage`, `goro`, `kitana`, `noob saibot`, `baraka`, `mileena`, `cyrax`, `kung lao`, `sektor`, `belokk`, followed by a null terminator. Belokk is last, at zero-based index 23. This entry alone does not establish that he was playable. In this release the count is at file `+0x3264F4`, and the pointer to `belokk` is at file `+0x326554` (VA `0x8C336554`). Practice menu labels occur in the string data at file offsets `+0x16BF4C` through `+0x16BF74` (`Difficulty`, `Opponent`, `Kombat Zone`, `Practice Info`). Their proximity to the fighter names suggests a possible Practice mode connection. They do not immediately precede the table, and its use remains unconfirmed.

A scan of US V1.006 `1ST_READ.BIN` (SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`) for the table address `0x8C3364F4` as an aligned, little-endian 32-bit word gives six file offsets — `+0x080BB8`, `+0x080E60`, `+0x149FB0`, `+0x14A030`, `+0x14A38C` and `+0x14AA98`. These are matches for the address value. Determining which code uses them requires a separate check.

[The original comparison](https://github.com/CodaLilitari/OpenMKGold/pull/3) reports the same 24 entries in the [July 27, 1999 Dreamcast prototype](https://hiddenpalace.org/Mortal_Kombat_Gold_%28Jul_27%2C_1999_prototype%29) (V0.100, `1ST_READ.BIN` MD5 `e8b24ce4b4f4e0291ba6c8fc5d569fde`). In that build the reported string offset is `+0x165A58` and the pointer is at `+0x337E30`, immediately after the entry for `sektor`. The comparison found no file named for Belokk there and no `belokk` string in the May 15 or May 21, 1998 PlayStation executables or the June 2, 1998 PC executable.

### Game code touching hardware registers

`hwscan.py` finds 1,253 hardware-access sites in 334 functions across the whole binary (for example the `ccn` site at `0x8C01000C` in the start-up code at `0x8C010000`). Splitting "game" from "library" by address is a guess — the link order is interleaved (Shinobi `sy*` version strings sit at both `0x8C053xxx` and `0x8C17Cxxx`) — so `boundary.py` was run with a guessed game range of `0x8C060000:0x8C180000`: it reports 35 boundary functions, 17 of them reaching hardware, with 1,053 register-indirect calls not followed. Under that guessed split, candidate game-code functions that write the Tile Accelerator FIFOs directly, outside the low library cluster, include the texture-FIFO (`ta-tex`) writers at `0x8C062260`, `0x8C07F6A0`, `0x8C086AA0`, `0x8C0C37E0`, `0x8C0F6620`, `0x8C1048C0` (18 sites), `0x8C11D860` and `0x8C12B260`, and the polygon-FIFO (`ta-poly`) writers at `0x8C077A60`, `0x8C09F640` and `0x8C157960` — which suggests game or Ninja code submitting TA lists itself (guess, attribution tentative per function). Definite library hardware access is in the low cluster instead (PVR/TA/Holly/DMAC functions around `0x8C02Cxxx`–`0x8C03Bxxx`; the single Maple site is in the function at `0x8C050154`). The boundary root at `0x8C05E320` reaches 358 functions and 15,606 instructions across almost every device block, so it is likely a main dispatcher (guess).

Per [AGENTS.md](../AGENTS.md), register-level handling belongs in the product only for documented cases like these, one game function at a time; this list is the Phase 0 starting point, not that documentation.

## What katana-recomp needs for this game (handoff, not done here)

Nothing in the toolkit was changed for this note; per [AGENTS.md](../AGENTS.md#generic-or-game-specific) these are katana-recomp tasks, recorded here for its handoff. No library version matches the Demolition sets exactly (Shinobi 1.68, Kamui2, ADX/ADXF 5.55, Sofdec 1.31 there), so each item below is a new signature set or model, however many individual unchanged functions a byte-pattern matcher may still catch:

- A Shinobi **1.43** signature set (`0x8C053F79`), including its sub-libraries as listed above (`gdFs 1.07` @ `0x8C053839` … `syG2 1.01.02` @ `0x8C17C905`).
- A **Kamui 1.10.0.1** set (`0x8C053719`) — the original Kamui, not Kamui2 — and, once call sites settle which library renders, possibly a **Ninja 01000086** set (`0x8C05359D`).
- CRI sets for **ADXF 5.52** (`0x8C052689`), **SFA 5.55** (`0x8C051B21`) and **SJ 5.45** (`0x8C051AE5`), plus an ADX-core set whose exact version first has to be pinned down by something other than a version string (none exists; see above).
- A **Sofdec 1.28 / SFD 1.12** set (`mwSfd` @ `0x8C050BD1`, `CRI SFD` @ `0x8C05184E`, `mwMng`/`mwPly 1.23`, `mwRna 1.20`, `mwRnv 1.26`) for the 46 `.SFD` movies.
- An AICA transport model for the **Manatee/AUDIO64** ARM drivers (`/MANATEE.DRV` LBA 236859, `/AUDIO64.DRV` LBA 219071, install strings from `0x8C17C9DC`), which is a different sound path from Demolition's Shinobi-sound transport.

## Open questions

- The exact CRI ADX core version (no `ADX Ver` string; only ADXF 5.52 @ `0x8C052689`, SFA 5.55 and SJ 5.45 bound it).
- Whether Kamui 1.10 (`0x8C053719`) or Ninja 01000086 (`0x8C05359D`) is the live renderer; both are linked, and the Ninja strings are unreferenced.
- The true game/library boundary: the `0x8C060000:0x8C180000` range above is a guess, the link order is interleaved, and 1,717 indirect `jsr`s are unresolved, so per-function attribution of the hardware sites is tentative.
- Which pressing this `V1.006` / `19990909` disc is (guess above; Andrei decides which release the project targets first).
