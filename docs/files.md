# Files (Native `gdFs` 1.07B Replacement)

The [native C port](native.md) reads data directly from the disc image in [platform.c](../engine/platform.c) and [game.c](../engine/game.c). For the separate [Recomp](play.md#choose-how-to-play) build, we first replaced the Shinobi file functions with native code. Disc reads, ISO 9660 directory loads and Red Book CD-DA track commands go through the [shared file library](../katana-recomp/runtime/lib/kr_files.c) without a GD-ROM drive model. The comparisons below document that replacement.

## Where it stands

- **Call-by-call verification (`files-check`):** Checked against MK Gold US V1.006's own Shinobi 1.43 / `gdFs Ver 1.07B` library across all seven scripted cases (`logos`, `title`, `options`, `practice`, `arcade`, `versus`, `combat`):
  - `logos`: 346,718 calls compared, **0 differences**
  - `title`: 347,588 calls compared, **0 differences**
  - `options`: 350,215 calls compared, **0 differences**
  - `practice`: 354,432 calls compared, **0 differences**
  - `arcade`: 354,973 calls compared, **0 differences**
  - `versus`: 356,658 calls compared, **0 differences**
  - `combat`: 357,229 calls compared, **0 differences**
  - **Total: 2,467,813 calls compared, 0 differences** — including byte-for-byte verification of audio banks (`fx.kat`, `menu.kat`, fighter banks) streamed directly into AICA sound RAM (`0xA0830040`, `0xA0928240`) and blocking `gdFsRead` calls that wait across VBlank interrupts.
- **Standalone native build (`files-native`):** All four cases plus `nodisc` run to completion with **0 GD-ROM drive calls** and identical results with or without `MKG_INSTANT_FILES=1` (MK Gold's asset loader uses synchronous `gdFsRead` calls; only Sofdec movie playback uses asynchronous `gdFsReqRd32`).
- **References:** Baseline references in `data/summary-sha256-us-v1.006.json` stay pinned on the unmodified executable, as in OpenDemolition. Native-files runs shift by a few cycles because native file operations take zero virtual cycles instead of spinning on GD-ROM status registers.

## How it maps to MK Gold (US V1.006)

MK Gold links Shinobi 1.43 with `gdFs Ver 1.07B` (`0x8C0418B0`–`0x8C043767`), ISO 9660 directory helpers (`0x8C04CC2A`–`0x8C04CFC3`), and a 31-entry vtable at `0x8C0537AC` published to global `0x8C055418`.

### Glue (`native/mkg_files.c`)

Start-up (`0x8C042AB0`) and shut-down (`0x8C042CB8`) register and remove the two Shinobi `syChain` event handlers that the library owns:

| Constant | US V1.006 Address | Meaning |
| --- | --- | --- |
| `CALL_ON_EVENT` | `0x8C045CA0` | `syChainAddHandler(event, fn, priority, arg)` |
| `CALL_NO_MORE` | `0x8C045FA8` | `syChainDeleteHandler(handle)` |
| `FRAME_CALL` | `0x8C055420` | Stored chain handle for VBlank (`0x0900`, priority `80`, fn `0x8C042768`) |
| `DRIVE_CALL` | `0x8C055424` | Stored chain handle for drive IRQ (`0x0A40`, priority `16`, fn `0x8C04274E`) |

Setting `MKG_INSTANT_FILES=1` enables `kr_files_instant(1)` for asynchronous reads (CD-DA music commands keep single-frame timing).

### Override table (`native/files-us-v1.006.csv`)

35 replaced functions (16 direct handle functions, 2 event handlers, and 17 vtable implementations) plus 8 unreached vtable slots mapped to `kr_files_unsupported`:

- **Direct file-handle routines (`0x8C0418B4`–`0x8C04215C`):** `kr_files_wait` (`0x8C0418B4`), `kr_files_dir_prepare` (`0x8C041994`), `kr_files_close` (`0x8C0419B8`), `kr_files_size` (`0x8C0419F0`), `kr_files_sectors` (`0x8C041A0A`), `kr_files_seek` (`0x8C041A3E`), `kr_files_tell` (`0x8C041A8A`), `kr_files_at_end` (`0x8C041AA0`), `kr_files_read_wait` (`0x8C041AE2`), `kr_files_read_unaligned` (`0x8C041B70`), `kr_files_read` (`0x8C041C48`), `kr_files_state` (`0x8C041F68`), `kr_files_transferred` (`0x8C041F80`), `kr_files_stop` (`0x8C041F96`), `kr_files_error` (`0x8C0420C4`), `kr_files_on_file_error` (`0x8C04215C`).
- **Event handlers:** `kr_files_interrupt` (`0x8C04274E`), `kr_files_frame` (`0x8C042768`).
- **Vtable implementations (`0x8C042AB0`–`0x8C043572`):** `mkg_files_start` (`0x8C042AB0`), `mkg_files_finish` (`0x8C042CB8`), `kr_files_dir_load` (`0x8C042D1A`), `kr_files_dir_set` (`0x8C042E2A`), `kr_files_info` (`0x8C042E92`), `kr_files_open` (`0x8C042F4C`), `kr_files_open_range` (`0x8C042FC8`), `kr_files_serve` (`0x8C04303A`), `kr_files_busy` (`0x8C043066`), `kr_files_drive` (`0x8C04306E`), `kr_files_drive_status` (`0x8C043100`), `kr_files_audio_poll` (`0x8C043138`), `kr_files_on_error` (`0x8C0431C8`), `kr_files_audio_play` (`0x8C043208`), `kr_files_audio_pause` (`0x8C04340C`, `0x8C0434B6`), `kr_files_audio_resume` (`0x8C043572`).

## Building and verifying

Shadow-check build (compares original `gdFs` against `kr_files.c` on every call):

```sh
python3 -B katana-recomp/tools/headless.py PATH/1ST_READ.BIN --scratch /tmp/mkg-check --build-only \
    --overrides native/files-check-us-v1.006.csv --native native/mkg_files_check.c
```

Native files build (no GD-ROM drive model):

```sh
python3 -B katana-recomp/tools/headless.py PATH/1ST_READ.BIN --scratch /tmp/mkg-native --build-only \
    --overrides native/files-us-v1.006.csv --native native/mkg_files.c
```

Pass `KR_LOG_FILES=1` to log every open, read, and CD-DA command.
