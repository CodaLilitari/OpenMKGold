# Saves (Native VMU `bu*` Replacement)

The [native C port and Recomp](play.md#choose-how-to-play) share the VMU cards in `game/saves`. Back up that folder before an [update](updates.md). Keep quick states with the mode and release that created them. The native port handles card access in [card.c](../engine/card.c). The measurements below cover the earlier library replacement.

Mortal Kombat Gold saves and loads its configuration (`MKGOLD___SYS`, 5 blocks) via Sega's Shinobi 1.43 backup library (`bu*`) on a Visual Memory Unit (VMU) in Port A, Socket 1 (`A1.bin`).

## Where it stands

- **Baseline Maple VMU:** Works out of the box with `KR_MAPLE_MEMORY=FOLDER` (headless) or `--memory FOLDER` (play). MK Gold mounts `A1.bin` automatically on boot via `buInit(..., auto_mount_work, ...)`, creates `MKGOLD___SYS` (blocks 199–195, VMS description `"MK GOLD"`, Dreamcast description `"MORTAL KOMBAT GOLD"`), loads it cleanly without altering the unit, and erases it cleanly back to 200/200 free blocks.
- **Native VMU library (`native/backup-us-v1.006.csv` + `native/mkg_backup.c`):** Replaces all 15 Shinobi 1.43 `bu*` functions with the [shared native backup library](../katana-recomp/runtime/lib/kr_backup.c), including `kr_backup_exists` (`buIsExistFile`, `0x8C047464`) and `kr_backup_stat` (`buStat`, `0x8C0474C4`).
- **Verification (`tools/check_saves.py`):**
  - Baseline runner: `save`, `load`, and `erase` all pass (`unit_sha256 = 3fe0a173b42f5ab6...`, `file_sha256 = c562ffa380015047...`).
  - Native saves-only runner (`--native`): **byte-for-byte identical 128 KiB `A1.bin`**, **0 Maple storage bus frames**, `save` + `load` + `erase` all pass.
  - Combined native files + native saves runner (`--native`): **byte-for-byte identical 128 KiB `A1.bin`**, **0 Maple storage bus frames**, **0 GD-ROM drive calls**, `save` + `load` + `erase` all pass.

## How it maps to MK Gold (US V1.006)

MK Gold's VMU manager lives at `0x8C05D860`–`0x8C05EDE0`:

- `0x8C05D860` calls `buInit` (`0x8C046C48`) with `drives = 0xFF`, a non-zero auto-mount work area (`0x8C1A4D34`), and init callback `0x8C05DDE0`, which registers complete callback `0x8C05DE20` (`buSetCompleteCallback`) and progress callback `0x8C05DEE0` (`buSetProgressCallback`).
- `0x8C05EB60` checks whether `MKGOLD___SYS` (`0x8C17A3F4`) exists via `buIsExistFile` (`0x8C047464`).
- `0x8C05D900` saves 5 blocks via `buSaveFile` (`0x8C047640`, with verify bit `0x80000000`).
- `0x8C05D8E0` loads `MKGOLD___SYS` via `buLoadFile` (`0x8C0475E8`).
- `0x8C05D940` erases `MKGOLD___SYS` via `buDeleteFile` (`0x8C047372`).
- `0x8C05ED20` / `0x8C05ED60` poll drive completion via `buStat` (`0x8C0474C4`).

### Glue (`native/mkg_backup.c`)

| Constant | US V1.006 Address | Meaning |
| --- | --- | --- |
| `SET_SERVICE` | `0x8C04DEF6` | System library service slot registrar (`R4 slot, R5 fn`) |
| `SERVICE_SLOT` | `0x8C053EA8` | Global storing `bu*`'s service slot index |
| `SERVICE` | `0x8C046D98` | `buServe` (`kr_backup_serve`) |

## Running the check

```sh
# Baseline (through Maple storage bus):
KR_LIBFLAC=/usr/lib/x86_64-linux-gnu/libFLAC.so.14 \
python3 -B tools/check_saves.py PATH_TO_BASELINE_RUNNER PATH/1ST_READ.BIN PATH/tracks

# Native saves (0 Maple storage frames, byte-identical A1.bin):
KR_LIBFLAC=/usr/lib/x86_64-linux-gnu/libFLAC.so.14 \
python3 -B tools/check_saves.py --native PATH_TO_NATIVE_RUNNER PATH/1ST_READ.BIN PATH/tracks
```
