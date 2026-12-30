# Sound in OpenMKGold

## HD Sound

In **OpenMKGold-Setup**, select **HD Sound → On (48 kHz)** and press a **Play** button. With [HD packs installed](hd-packs.md), choose **Disc Pack** to use 812 recordings built from your own disc or **Filter Only** for real-time filtering. With a separate [local pack](#local-sound-packs), you can also choose **Local Pack**. All three choices play at 48 kHz. Choose **Off** and press **Play** to restore the original path. Try the announcer on character select, a cyborg net and the first few hits of a round at the same volume.

| Source | What changes with HD Sound |
| --- | --- |
| Menus, announcer, fighters and effects | The built-in filter reconstructs the samples between the original ones with a windowed sinc. The game retains the pitch, start, release and loop timing. |
| Extra cyborg cues | The filter runs on the completed lines assembled from your disc. |
| Disc music and movies | Both stereo channels pass through the same 44.1 to 48 kHz converter. The music, movie tracks and track selection stay as recorded. |

When a new bank replaces the menu sounds, the mixer keeps the last 3.6 ms of a released sound for its fade. This avoids playing a piece of the incoming bank during the transition. [The bank swap test](../katana-recomp/tests/test_hifi.c) checks the fade with and without the filter.

Reconstructed voices have extra headroom until the game applies their volume. The mixer softens loud overlaps. A second guard at the final output catches peaks between samples, including in movies. Both use the same gain for left and right to preserve the stereo balance. Playback has about **1.45 ms** of extra filter delay (64 input frames), separate from the device’s buffer. Your hardware or OS can resample the stream again. A higher output rate alone cannot restore details missing from the source.

To override the saved preference for a single player run, use `--hd-sound` (prefer `sounds-hd`), `--sound-pack DIR` (choose a specific folder), `--filter-sound` (built-in only) or `--original-sound`. The [native audio code](../engine/audio.c), [native player](../engine/player.c), [recomp player](../katana-recomp/runtime/play/kr_play.c), [mixer](../katana-recomp/runtime/src/kr_mixer.c) and [output filter](../katana-recomp/runtime/play/kr_hifi.c) show the two paths. The mixer clock remains 44,100 frames per second. The conversion uses the exact ratio 160/147, shared across channels and blocks. The [audio test](../katana-recomp/tests/test_hifi.c) exercises that ratio with synthetic signals.

## Disc Pack

Choose **Build HD Packs → Build Art and Sound**. The standard [recipe](hd-packs.md) prepares the recordings offline using a 160-tap windowed-sinc filter. It uses no external model. The game reads the generated WAV files from `game/hd-v2/sounds` and falls back to its live filter when a recording is missing. The original disc still supplies the game data, music and movie audio, including when you enable [HD Cinematics](cinematics.md).

To check a **Recomp** session, play a fight with sound on and quit normally. Open `game/last-run.log` before starting Recomp again. Look for `HD recordings loaded` and `built-in reconstructions`. The first number counts local recordings loaded into the cache. The second counts clips the live filter prepared. Replaying a cached sound does not increase either number. The log can contain personal paths, so share only the relevant line.

## Local sound packs

The [optional high-frequency recipe](../tools/hd_sound/README.md) uses your verified banks and a separate local FlashSR installation. It blends an estimate of high frequencies above the original band with the original signal. This is an experiment for users with a suitable Python environment. Setup never downloads or runs the model.

**Most players can skip this.** If you already have a private 48 kHz recording pack for your copy, place its individual WAV files directly in `game/sounds-hd/` beside the player and reopen Setup. In **HD Sound**, select **Local Pack** to hear the new recordings or **Filter Only** to compare them with the built-in filter. The player uses the filter for missing or unusable files. Switching HD Sound off bypasses both. No recording is sent to another player.

![HD Sound set to Local Pack in One-Time Disc Setup](screenshots/setup-sound.png)

This 960 × 600 picture comes from the Windows v1.3.0 launcher’s `--setup-shot` command with a verified disc, Refined picture, update checks enabled and a local recording in `game/sounds-hd/`. Update checks are independent of sound.

For authors, use **mono PCM16 little-endian at 48,000 Hz**, with a 44-byte RIFF/WAVE header and no extra chunks. One filename is the 64 lowercase hex digits of the SHA-256 of the original compressed sample, followed by `.wav`. For cues built by [the speech assembler](../native/mkg_robot_speech.h), hash the finished little-endian PCM16 bytes instead. Keep the original duration rounded to the nearest output frame. The game derives playback length from the original, so padding a file changes its effective pitch. The player accepts up to 2 MiB per file. The [updater](../tools/update_gold.py) carries matching, regular files up to 256 MiB in total.

To check your disc without extracting anything, run `python tools/check_sound_pack.py GAME.chd` from a source checkout or an extracted package. On Windows the package includes `python/python.exe`. Use `--list` to see the keys and exact WAV durations. To check an existing pack add `--pack PATH_TO_SOUNDS_HD` and optionally `--complete` to require all 798 distinct bank recordings and all 14 extra cues. The [inspector](../tools/check_sound_pack.py) checks structure and length, not how a recording sounds. The keys for ROBOT/0 through ROBOT/13 follow the order of the speech assembler.

An inventory of the US V1.006 disc counts 25 `.KAT` banks, 1,496 entries and 798 unique compressed recordings. The 1,477 entries at 11,025 Hz, 18 at 22,050 Hz and one at 31,250 Hz are all mono Yamaha ADPCM. The additional 14 cue keys cover four arranged announcer lines and ten decoded fighting sounds. The disc music and movie streams are separate. Keep sound packs private. The project and the downloads contain no extracted audio.

## Earlier reference build

The following measurements describe the baseline with the original sound path. The addresses are for US V1.006, `1ST_READ.BIN` SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`.

Mortal Kombat Gold uses **three distinct audio layers**. The [reference build at `4c2c799`](https://github.com/CodaLilitari/katana-recomp/commit/4c2c799) played all three with zero runtime warnings. We verified stereo output with `KR_AUDIO`.

1. **Sofdec FMV movie audio — `MANATEE.DRV` (1999.03.18)**
2. **Gameplay SFX & announcer speech — `AUDIO64.DRV` v1.80c.2**
3. **Background music — 50 Red Book CD-DA tracks (tracks 4–52) via GD-ROM `CMD_PLAY`**

## Driver switching at runtime

Gold dynamically swaps between the two AICA ARM drivers on disc:

1. **Boot (`cycle ~75M`)**: `amInit` (`0x8C172902`) installs `/AUDIO64.DRV` (20,732 bytes, LBA `219071`, SHA-256 `2c19fe6f…7f4d`) and initializes CD-DA (`0x3E`).
2. **Each Sofdec movie (`MVMIDWAY.SFD` at `1.046B`, `MVEUROCM.SFD` at `3.153B`, `MVINTRO.SFD`, …)**: `DcMovie_InitManatee` (`0x8C05E720`) stops AUDIO64, calls `sdDrvInit` (`0x8C027554`) → `sdMemClear` (`0x8C0281B0`, filling all 2 MiB of AICA RAM with `0x41474553` `"SEGA"`), uploads `/MANATEE.DRV` (33,568 bytes = 32-byte `"SDRV"` header + 33,536-byte ARM binary, LBA `236859`, SHA-256 `12c461d7…5afc`), and loads `/STREAM.MLT` (288 bytes, LBA `537158`) via `sdMultiUnitDownload` (`0x8C027AB0`) into the PCM bank table at AICA `0x14180`.
3. **Return to Title / Menus / Gameplay (`cycle ~5.876B`)**: `amInit` reloads `/AUDIO64.DRV` over the `"SEGA"`-filled AICA RAM.

## Root causes resolved (shared runtime `4c2c799`)

| Layer | Root cause on prior baseline | Fix (verified from driver ARM binaries) |
| --- | --- | --- |
| `AUDIO64.DRV 1.80c.2` reload | `kr_aica_control_write` left `0xB200..0xB403` filled with `sdMemClear`'s `"SEGA"` (`0x41474553`), causing `_acSetHostCommand` (`0x8C1712D2`) to fail `acCdInit()` and permanently break `amInit` (`64` `amErrorSet` errors; `0` fight SFX). | Clear request ring `0xB200..0xB3FF` and doorbell `0xB400` on AUDIO64 reset release, matching real `AUDIO64.DRV`'s startup drain (`0x016C`/`0x39A0`). `amErrorSet` drops `64 → 0`. |
| `AUDIO64.DRV 1.80c.2` mixing | `1.90h.2` `0xAD` reads direct send from `packet[10]` (always `0x00` in Gold), muting every `1.80c.2` SFX; `0x3E` initialized CD-DA sends to `0, 0`. | Disassembly of `1.80c.2` (`0x4720`, `0x46D0`, `0x4868`, `0x3D00`): `0x96` and `0xAD` carry 4-bit `DISDL` in `packet[3]` (leaving `TL=0`), `0x95` is DSP-only (unmodelled), and `0x3E` enables CD-DA sends at full level (`15, 15`, pans `0x0F, 0x1F`). Gated on `is_180c` so `1.90h.2` (OpenDemolition) is untouched. |
| `MANATEE.DRV` movie audio & voice-struct units | `MANATEE.DRV` was unrecognized; `0x13400` stayed `0x53` (`"SEGA"`), so `sdSysServer` (`0x8C028518`) returned `SDD_ERR_DRV_BUSY` and Sofdec ran unsynced against a zero cursor. `0x13600` had been misattributed to AUDIO64 `1.80c.2`. | Recognize Manatee's `0xC4=0x13600 / 0xC8=0x13400 / 0xD0=0x13200 / 0xEC=0` header (`0x043C`, `0x0170`–`0x0184`), drain `0x13200` on byte doorbell `0x13400` (`0x21`/`0x22`/`0x25`/`0x26`/`0x2E`), stream bank table `0x14180` (`0x0E`/`0x0F`) through `kr_mixer`, and publish proven sample-indexed structs at `0x13A00 + ch*32` (`+0` status, `+12` loops, `+20` total samples, `+24` position; verified at `0x65D8`–`0x6684`). |
| CD-DA music (`CMD_PLAY` `20`) | `DcCdda_PlayTrack` (`0x8C05FD20`) passes `repeat = -1` (`0xFFFFFFFF`) to `gdFsDaPlay` (`0x8C043208`), which `kr_disc.c` rejected as `> 15`. | Map `repeat == 0xFFFFFFFF` to indefinite `15` (still rejecting `16..0xFFFFFFFE`). |
| AICA DSP MPRO init | `acDspReset` (`0x8C1713A2`) zeroes `0xA0703BFC..0xA0703400`, emitting 8 `unhandled write32` warnings. | Silently accept unmodelled AICA DSP MPRO writes (`0x00703400..0x00703BFC`) in `kr_dev.c`. |

## Measured audio digests (`KR_AUDIO`)

Measured on WSL Linux GCC with shared runtime revision `4c2c799` across the four pinned reference cases (`tools/check_startup.py`). With `tracks/` (data tracks only), output mixes Manatee stereo PCM16 movies and AUDIO64 `1.80c.2` ADPCM SFX; with the `.chd` image directly, `libchdr` also streams all 50 Red Book CD-DA music tracks (tracks 10, 35, 29, 30, 22 in `arcade`). Game execution and `check_startup.py` digests are identical between `tracks/` and `.chd`.

| Case | Cycles | Duration | `tracks/` audio (`fnv64`) | `.chd` audio (`fnv64`) | Peak | Notes |
| --- | ---: | ---: | --- | --- | ---: | --- |
| `logos` | 6.0B | 30.00 s | `b28a91562f63eacb` | `b28a91562f63eacb` | 32768 | `MVMIDWAY.SFD` (10.15 s) + `MVEUROCM.SFD` (13.55 s) stereo Manatee PCM16; identical on tracks & CHD (no CD-DA yet) |
| `title` | 7.5B | 37.50 s | `f24016b237184f6b` | `b5e585b4cb2bf115` | 32768 | Adds Title screen CD-DA Track 10 (`repeat=15`) on CHD (`rms 3,046–5,752`, `diff/rms 0.085–0.187`) |
| `arcade` | 20.0B | 100.00 s | `c4fb2fbbedbe30ab` | `38ca42af1da70750` | 32768 | Both FMVs + 61 AUDIO64 `1.80c.2` `0x90`/`0xAD` SFX & speech (57 end-of-sample IRQs, 0 `amErrorSet`) + 6 CD-DA tracks on CHD |
| `versus` | 23.0B | 115.00 s | `b712905626f603bb` | `5930ce745ff5d4c7` | 32768 | Both FMVs + 2P menu/fight AUDIO64 SFX + CD-DA music on CHD |
