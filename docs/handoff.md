# OpenMKGold handoff, December 2026

Andrei started OpenMKGold on 16 December 2026. Read [AGENTS.md](../AGENTS.md) before contributing, and [Direction](../AGENTS.md#direction-a-port-not-an-emulation) before anything else. The plan is in [game-plan.md](game-plan.md).

## HD Cinematics in v1.3.0

The [movie builder](../tools/movie_pack.py) runs from **Build HD Packs → HD Cinematics**. It creates private, video-only replacements from the player's own verified disc. Native and Recomp share [one decoder](../native/mkg_mpeg.h) for those files. The existing disc sound and skip handling stay with each engine. Keep generated movies, tools and models out of the project and release archives.

Start with the [intro and update checks](native.md#check-hd-cinematics). On Windows, the game decoder checked all 46 movies with each recipe. Each set contained 54,702 pictures. For every movie, the picture count matched the original ADX sample count divided by 1,470 and rounded up. Separate startup tests used both Recomp executables built by Setup and both Native modes. In a playback test with a damaged copy of the Portable intro, Native reverted to the disc at frame 743. A later native capture matched the disc-only reference. The native Windows display and headless builds shared revision `5d8ad9d2bb8c9e8d`. Both Recomp modes matched the native Portable preview at the [documented capture points](native.md#check-hd-cinematics). The RTX Hybrid preview also matched Enhanced Recomp at 854×480 with a centered 4:3 picture. Repeat the presentation checks on Linux and macOS before treating those paths as verified.

## Native, Recomp and one-time setup in v1.3.0

Each package supports the [true native C port](native.md) and a separate static
recompilation of the game from the player’s disc. Both versions offer Enhanced
and original rules in [One-Time Disc Setup](play.md#one-time-setup). The
launcher starts the native C player by default and remembers the last
successful [Play choice](play.md#choose-how-to-play) in `game/`. The optional updater can bring
over v1.1.8 settings and cards. For a source build, start in the repository root
after initializing the pinned submodule. The first command uses SDL3 development
files from pkg-config. With an SDL3 prefix, add `--sdl3 PATH`. On Windows use
a C11 compiler such as LLVM-MinGW Clang, add `--cc clang` and run the executable
with its `.exe` suffix.

```sh
python3 -B tools/native_game.py --out ../gold-native
../gold-native/OpenMKGold-native "/path/to/your/US-v1.006.chd"
```

Enhanced play is the default. Pass `--classic` to the player for the regular
rules. To check a build without opening a window or installing SDL3, use a
separate output directory. The last two arguments below request a picture on
tick 2300.

```sh
python3 -B tools/native_game.py --headless --out ../gold-check
../gold-check/OpenMKGold-native "/path/to/your/US-v1.006.chd" 2600 ../frame.ppm 2300
```

[The builder](../tools/native_game.py) takes no disc input. It compiles
`port/`, `engine/`, the selected enhancements and the kit libraries. It makes
a registry from C function names and the numeric identifiers in the scripts.
[The player](../engine/game.c) stops on an unregistered call. There is no
fallback to generated game code. The C routines still share a register context
and an address-based data layout. Removing those conventions is a separate
refactoring task.

The reference is US V1.006 `1ST_READ.BIN` (SHA-256
`0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`).
The player keeps 4,843,541 bytes from that file, beginning at file offset
`0x16a02c`, with SHA-256
`a67410c222758442a275e671c651c0fb50d09f9357069e971082a84815994fc5`.
The disc remains necessary for these data, movies, sound and other assets.
`python3 -B tools/port assets BOOT` checks the initialized script tables
separately. Keep all game data and generated reference code outside Git.

### What was checked

These checks used local preview builds and a US V1.006 disc. The controls
are in [One-Time Disc Setup](play.md#picture-and-sound). See the
[capture notes](screenshots/comparison/README.md#capture-notes) to
reproduce the Classic and Enhanced screenshots.

For the [520d0bd](https://github.com/CodaLilitari/OpenMKGold/commit/520d0bd041ceb24103d0d84b4cf026c559adc877) checks, [CI](https://github.com/CodaLilitari/OpenMKGold/actions/runs/52110862729)
passed on Windows x64, macOS arm64 and Ubuntu 22.04 and 26.04 x64.
The local disc and update checks for native revision `735d932a5cf0352d`
ran on Windows and Linux. CI builds the macOS player and tests Setup
without a disc.

- In the Windows Full preview, all four Play choices reopened twice without
  recompiling. With both disc packs enabled, each choice loaded 11 recordings
  and drew 22 replacement textures in the first 4,670 frames of the
  [Net script](screenshots/comparison/README.md#capture-notes). None of
  the 11 sounds needed the live filter. This used SDL's dummy audio device.
  [The desktop shutdown fix](https://github.com/CodaLilitari/katana-recomp/commit/5dbfd6d920cdb5fbf10b416d5b3d037839db53b4)
  makes the Recomp totals visible in `game/last-run.log`.
- The Windows [Setup](../launcher/mkg_setup.c) test built [both packs](hd-packs.md)
  from a CHD. A [local update](../tools/check_native_update.py) with `--hd-packs`
  rebuilt them from a GDI. All 164 PNGs, 812 WAVs and the completion marker
  matched byte for byte. A Linux x64 update from CHD produced the same 977 files.
  The packaged [independent check](../tools/hd_recipes.py)
  verified the source groups and output inventory. A failed Setup attempt
  left an existing installation and its packs unchanged.
  For `--exact`, sort the 977 relative paths with forward slashes. For each
  file append its lowercase SHA-256, two spaces, the relative path and LF
  to an ASCII manifest. The SHA-256 of that manifest was
  `87beed1b3f0b3d6a7e14ecfa0d2ea09f0fc98aba1dfe005c482178c4018af4fb`.
- The [disc check](../engine/hd_assets.c) refused three private GDI test
  copies before creating output. Each had one changed byte in the program,
  an image container or a sound bank. All three still passed the ordinary
  native data check. The pack recipe requires the entire original set.
- [The renderer tests](../katana-recomp/tools/test_play.py) passed on Mesa.
  The Windows native runs with the HD Pack reported 22 texture replacements,
  zero unreadable files and zero unsupported draws in each menu, net and
  Prison capture. Moving the configured textures out of the way restored
  the original images. An explicit, invalid `--textures` argument still
  reports an error.
- On 27 December, the Windows and Linux [presentation test](../tools/check_native_play.py)
  matched 1,980 game states through tick 3,400 in three runs. Refined changed
  the menu image, while Filter Only left it unchanged. The trace SHA-256 was
  `46432b68f3a23995ffcaf923b33a25329e994a6040f7905399ed7748459a6c96`.
- The [sound inventory](../tools/check_sound_pack.py) matched the same 812
  private WAVs against CHD and GDI. A run of the Net script in the capture
  notes through tick 4,670 loaded 11 local recordings without a fallback.
  **Filter Only** reconstructed those same 11 in memory. Both runs produced
  the same picture at draw 2,976. The [mixer test](../katana-recomp/tests/test_hifi.c)
  checks the fade when a fighter bank replaces the menu bank.

- On 26 December, the [setup checks](../tools/test_native_setup.py) passed on
  Windows and Linux, including failed changes, opt-in and restoring each mode.
  In the Windows Full preview the bundled compiler built both optional players
  from a US V1.006 image. All four choices reopened twice without a rebuild.
  Native Classic and Native Enhanced wrote different, expected snapshot IDs.
- Both Windows package variants and the Linux x64 package passed the
  [migration test](../tools/check_native_update.py) with a local release server,
  a VMU card and the actual updater from v1.1.8. The old updater's SHA-256 is
  `7667b80e99b6896ee83bd235a2db7a10d885fa4c5cf558641dcc4d86941f5461`.
  The [Linux package checks](../.github/workflows/release.yml) cover all
  three binaries. In the local build using Ubuntu 22.04 libraries and
  SDL 3.4.22, the highest required glibc symbol was `GLIBC_2.34`.
  The packaged [Linux desktop test](../tools/check_native_play.py) matched
  all 150 states and the image after a reload. Its texture override changed
  the image and preserved every recorded gameplay hash.
- On Windows and Linux, the desktop [card test](../tools/check_native_play.py)
  saved in Native Classic and loaded in Native Enhanced, then reversed
  the order with a new card. Loading preserved the bytes both ways.
  Each erase restored 200 free blocks. Run with `--case cards`.
- For v1.2.1, Coda checked Red’s change on Windows x64 (LLVM-MinGW) and Linux x64
  (GCC under WSL) at native revision `74d00946ce868dfb`. See the
  [finisher results](online.md#native-finisher-checks-in-v121). For the angle
  comparison, multiply each unsigned 16-bit phase by the game's single-precision
  radians per unit as in `turned_by`. Compare the resulting sine and cosine bits
  across platforms under each rounding mode separately. For the gameplay check,
  give each headless test case a fresh `MKG_HASHES` path. The 40 traces all
  reached both library calls. The intro movie advances the clock between records
  242 and 1,663 without a gameplay step.
- On 28 December, after v1.2.0, Red compared the [40 finishers](../tools/check_native_fighters.py)
  between a Linux build (GCC 13) and a Windows build (LLVM-MinGW, run under Wine).
  Every tick had the same state. So did 24 more runs in which the opponent sidesteps
  first, and an online match of 11,000 ticks of random buttons between the two with
  `KR_NET_LAG=40:10`, rollback 8 and about 400 rollbacks on each side.
  Reading for host math found one gap: `8C175418` and `8C1757BC` still used the host's
  `cosf` and `sinf`. glibc and Wine's C runtime differ at 1,717 of 65,536 angles, by one
  step. None of these runs hit such an angle, but a scene that starts where the fighters
  stand can. [`mkg_angle_sine`](../engine/rotation.c) replaces both, and
  [the C tests](../tests/test_port.c) check its bits on Linux, Windows and macOS.
  Like the hosts' functions, it is closer to the true sine than the console's library,
  which is off by up to 0.0000002.
- On 29 December Red mended 2 on 2 in the native player and released it as v1.3.1
  ([what was wrong](port.md#29-december-2026--a-partner-steps-in)). The published
  Linux build then played 10,700 frames of 2 on 2 in both Native modes, and the
  partner stepped in. On Windows and macOS only the automatic tests have run.
- [Windows and Linux players](online.md#native-connection-check-27-december-2026)
  agreed on 6,000 confirmed ticks at native revision `735d932a5cf0352d`.
  Both see the same fog table and 16-bit rotations. [The C tests](../tests/test_port.c)
  run all 65,536 phases with nearest and toward-zero rounding.
- The Windows native player with SHA-256
  `880b943a9088b681fd06470333eb5b66fab5a2623db17f19d08c3dead0d0c6c3`
  ran the same combat script with an intact GDI and with a temporary test
  track in which the first 1,482,796 bytes of the boot file were zero.
  The data suffix still matched the hash above. Across 7,320 ticks, all 5,900
  recorded state hashes and pictures at draws 900, 3,400, 4,060 and 5,350
  matched. The full save at tick 6,600 was also byte-identical (SHA-256
  `0789d3ae86c9cb77c8b08aa31bc53853b3eadf70cc269309c2deffd64df18695`).
  This used [the combat inputs](../tools/check_startup.py), 1× rendering and
  a fresh card per run. Only native play was tested this way. Keep an intact
  disc for installation and both optional recomp builds.
- On Windows, [the two-cursor selection check](../tools/check_costumes.py)
  covered 226 selection states across 25 portraits. The 34 mirror matches
  exercised all 57 retail outfits, including automatic color changes for P2.
  Selecting dark purple Smoke on both sides gave the second player violet.
- The [source inventory](port.md) accounts for all 4,884 map entries. On
  the reference disc the startup verifier checked 11,741 words in 40 routines.
- The standalone C test passed both finishers for each of the 20 original
  fighters (1,162 distinct C targets across 40 cases). It sets up the end of
  a round, lands a hit and invokes the finishing routine after a real KO.
  The Enhanced Arcade check shortened 14 rounds, presented 6,488 movie frames
  in the ending phase, reached high scores and returned to the menu. Repeat
  with [the test driver](../tools/check_native_fighters.py) and `--arcade`.
- Repeating the Windows update with Original Recomp selected and the Linux
  update with Enhanced Recomp selected built only the chosen optional player.
  Ordinary launches then reopened the correct engine. These were local
  [release fixtures](../tools/check_native_update.py), with no public upload.

### Earlier checks

- At port revision `64dd0809`, the reference comparison below reached
  1,016 of 4,691 C routines in 50,888,786 calls with zero differences and
  zero unmarked writes. Interrupts excluded 174,124 comparisons. This checks
  the routines it reaches. It does not validate every path in the new host.
- The Windows SDL player ran 18 scripted roster cases through the agent
  interface. The reported selections matched the previous player. A save
  during combat reproduced the same picture 2,860 ticks after reloading.
- On Linux the headless player saved, loaded and erased the Classic memory
  unit. Its saved SHA-256 was
  `3fe0a173b42f5ab61d6d0ac6c32940966b9dfb3984b6eac9b498451608be6261`.
  Two local peers with rollback agreed on game-state hashes over 6,000 ticks.
  Use the same native build and mode on both ends.

```sh
python3 -B tools/port check BOOT DISC --work ../gold-reference --cc gcc --jobs 1 --random 20000 --probe 100 --moves 90
```

### Where to resume

The [27 December control comparisons](port.md#27-december-2026--a-control-run-for-every-scenario)
resolved the scheduler discrepancy. Combat reaches 5,600 scheduler steps
both with and without trials. For `5e0e3b09`, the [extended comparison](port.md#model-lists-and-finisher-timing)
added `--unseen --fatalities all` to the command above. All 40 finishers
matched at a common tick. It compared 4,616 of the 4,691 routines and found
no state or cycle differences. Repeat this longer check after changing the
scheduler, port routines or the comparison driver.

Use the [build, test and migration instructions](native.md) for this branch. The [release workflow](../.github/workflows/release.yml) packages the native player and both launcher entry points. The two Windows variants run the same player. Only Full includes a compiler and the full native C sources. The other Windows download runs both native modes and can use an installed x64 MinGW-w64 GCC for recomp. The two optional recompiled players are local builds made only on request.

Before a public release, exercise the packages on the target systems, including macOS, test remote peers on different networks and try physical input and audio. [Earlier release measurements](online.md#measured-verification-on-mortal-kombat-gold) belong to the versions named there. Keep the reference tools for investigating discrepancies.

**Historical notes follow.** The remaining sections describe the original baseline, its setup and the project decisions that led to the native player. For current build commands and the active submodule pin use the branch you checked out.

## Why this project

Andrei asked whether anyone had already made a "true" recomp of Mortal Kombat Gold, meaning the same thing he asked of OpenDemolition and OpenMKSF: the game's own code recompiled and the console's libraries replaced natively, not "a glorified emulation". Nobody had. The nearest project has chosen a reconstructed decompilation with no recompiled code and no library replacement, and a modder's announced "recomp" has no public details yet ([prior art](game-plan.md#prior-art)). Andrei asked for the same setup as his other two ports, starting with just the repository, the game plan and this handoff.

## The approach

- **Original baseline.** Recompile Eurocom’s game code and replace the SDK and CRI libraries with native implementations. The device models provided a [reference](game-plan.md#the-direction) for the native port.
- **Two repositories, as OpenDemolition has.** The [shared toolkit](https://github.com/CodaLilitari/katana-recomp) is a submodule here. OpenMKGold holds the game-specific code.
- **Licence:** the OpenOutwars arrangement, as for OpenDemolition and OpenMKSF: Apache-2.0 plus the AI Attribution Addendum, with the AI collaborators credited in `NOTICE`.
- **MK4 PC as a reference.** Same engine, same studio's Windows port. Studied, never copied in ([game plan](game-plan.md#mk4-pc-as-a-reference)).

## Where things stand

- **The repository**: README, rules, licence, `.gitignore`, the submodule, the [game plan](game-plan.md), this note, and now `data/known-files.json`, `data/disc-files-us.tsv`, [disc-notes.md](disc-notes.md), `tools/mkg_disc.py` and `tests/` (Phase 0, below). Still no recompiled code.
- **Phase 0 done by Muse Code (16 December 2026), per [handoff-muse-2026-12-16.md](handoff-muse-2026-12-16.md) tasks 1–7:** the CHD is US V1.006 (`T-9701N`, 19990909; 596,038,019 bytes; SHA-256 and CHD SHA-1s in `data/known-files.json`), with 375 files hashed (`data/disc-files-us.tsv`) and `1ST_READ.BIN` (6,326,337 bytes at `0x8C010000`) surveyed — Shinobi 1.43, Kamui (v1) 1.10.0.1 and Ninja 01000086 both linked, ADXF 5.52 (+ SFA 5.55 / SJ 5.45; ADX core version stringless), Sofdec 1.28, Manatee/AUDIO64 AICA drivers as the only post-boot code, no SH-4 overlays, candidate game-code TA-FIFO writers listed — all in [disc-notes.md](disc-notes.md). Pressing: **guess only** (launch-dated V1.006 reads like the first pressing; nothing on the disc settles it). Toolkit task 1: `python -B -m unittest discover katana-recomp/tests` passes (112 tests, 7 skipped); `tools/test_runtime.py` fails with its bare default on this PC (`clang` not on PATH) and passes with an explicit `--cc` — recorded, not fixed here. katana-recomp untouched at `74b664a`; its Gold needs (new signature sets et al.) are listed in disc notes `"What katana-recomp needs". CDDA audio extraction still needs a libFLAC DLL (none on this PC); all 375 data files hashed without it.
- **The Rev 1 image** checked on 16 December contained a CUE sheet and 53 BIN files. Its game data matched the CHD. See the [disc notes](disc-notes.md) for the identification results.
- **Phases 1–2 + full baseline audio + Phase 3 boundary groundwork (16 December 2026):**
  - Muse Code completed M1–M5 (8,019 functions recompiled, headless boot/fights, window builds, screenshots).
  - Vespera (Antigravity, Google DeepMind) closed all four remaining baseline gaps in the shared runtime [`4c2c799`](https://github.com/CodaLilitari/katana-recomp/commit/4c2c799) (with all 21 OpenDemolition reference cases byte-identical): `AUDIO64.DRV` v1.80c.2 reload ring-clear + 4-bit `DISDL` (`0x96`/`0xAD`) + audible CD-DA `0x3E`, `MANATEE.DRV` (1999.03.18) stereo PCM16 streaming + proven sample-indexed voice structs at `0x13A00+ch*32`, GD-ROM `CMD_GETVER` (`40`, `"GDC Version 1.00 1998-09-25"`) + `CMD_PLAY` `repeat = -1 -> 15`, and silent AICA DSP MPRO zero-init (`0x00703400`–`0x00703BFC`).
  - All three audio layers (Manatee FMV soundtracks, AUDIO64 gameplay SFX/IRQs, and direct-from-CHD CD-DA music) are verified via `KR_AUDIO` ([sound.md](sound.md)); the 4 reference cases in [tools/check_startup.py](../tools/check_startup.py) are re-pinned to the real 44.1 kHz audio-synced movie timings and visually verified by CPU preview (`title`, `arcade`, `versus`), matching bit-for-bit on both `tracks/` and `.chd`.
  - Phase 3 groundwork landed: exact game-code range `0x8C05D6A0`–`0x8C16E76C` mapped and profiled ([library-boundary.md](library-boundary.md), `data/library-boundary-us-v1.006.tsv`, `data/boundary-profile-us-v1.006.tsv`) — settling that **Kamui 1.10.0.1** (not Ninja) renders Gold and mapping the `gdFs` files-first replacement surface — plus initial `symbols/mkg_us_v1.006.csv` cross-named from OpenMK4/`mk4decomp`.
- **Phase 3 native libraries + Phase 4 player stack (Vespera, 16–17 December 2026):**
  - **Native Shinobi 1.43 `gdFs` 1.07B files library ([files.md](files.md)):** `native/mkg_files.c`, `native/files-us-v1.006.csv`, and `native/mkg_files_check.c`. Shadow-checked call-by-call via `kr_files_check` across all 7 cases: **2,467,813 calls compared, 0 differences**; **0 GD-ROM drive calls** in native builds.
  - **Native Shinobi 1.43 VMU `bu*` saves library ([saves.md](saves.md)):** `native/mkg_backup.c`, `native/backup-us-v1.006.csv` (15 functions including `kr_backup_exists`/`kr_backup_stat`), `data/saves-us-v1.006.json`, `tools/check_saves.py`. Verified `SAVE`/`LOAD`/`ERASE` of `MKGOLD___SYS`: **byte-for-byte identical 128 KiB `A1.bin`** with **0 Maple storage frames**.
  - **Native Shinobi 1.43 controller library ([controls.md](controls.md)):** `native/mkg_pad.c`, `native/pad-us-v1.006.csv` on `kr_maple_port_read` with VBlank-In sampling + service-table dispatch — reducing Maple bus traffic to **0 frames** alongside 0 GD-ROM drive calls.
  - **Fighting-game controls, HD SDL3/OpenGL player, hardware MSAA, true 16:9 widescreen, texture packs, save states, rewind & 2P online rollback ([play.md](play.md), [online.md](online.md)):** `play/controls.txt` / `play/controls-2p.txt`, `tools/check_play.py --online` (direct `.chd` HD `--scale 2`, texture pack round-trip, dirty-page rewind, and 6,900-frame 2P UDP rollback match with 12 rollbacks, 0 stalls, 6,900/6,900 matching `KR_STATE_HASHES`), plus hardware `--msaa 0|2|4|8` and unstretched `--wide` 16:9 widescreen (`1708×960` at scale 2, verified edge-to-edge 3D arenas, unstretched 4:3 HUD, and 100% bit-identical `KR_STATE_HASHES` against 4:3).
  - **Expanded 7-case regression suite, 295-symbol map, one-command builder & desktop GUI launcher:** `tools/check_startup.py` (7 baseline + 7 native cases + `nodisc`), `symbols/mkg_us_v1.006.csv` (295 confirmed symbols), `tools/build_gold.py` (`--msaa`, `--wide`, `--windows`), and `tools/gold_launcher.py`. See [handoff-2026-12-16-phase3.md](handoff-2026-12-16-phase3.md).
- **Arcade effects (Red, 21 December 2026), released in v1.1.7:** Andrei asked for the arcade's effects in Gold, so we read the MK4 arcade program next to it. Seven are back in enhanced play, on by default as he asked: the explosion flash, the organs, the winner's fall, blood on the lens, Raiden's lightning, The Prison's steam and the ice clone's glitter. [arcade-effects.md](arcade-effects.md) has the players' part, the addresses on both sides, what was checked and what is known to differ. The code is [`native/mkg_arcade.h`](../native/mkg_arcade.h), tested by `check_arcade` in [`tests/test_roster.c`](../tests/test_roster.c).
  - **The switch** is Options' Jump Pack row, renamed. If this port ever drives a vibration pack, the two need separate rows.
  - **Online** it plays with v1.1.6, with the effects off for both. The rules revision in `native/mkg_roster.c` did not change.
  - **Not done:** nobody has played it on a real screen with sound, on real Windows (it ran under Wine) or on macOS, or between two homes. A second sequence that uses the flash (`0x8C082BE0`) has not been seen on screen.
  - **For whoever hooks Gold's routines next:** an interrupt can end a routine without returning to its hook, so [do the work first](arcade-effects.md#how-it-is-built).
- **The C port after v1.1.8.** Red started replacing the game’s own code on 22 December. Her sixth batch brought `main` to 4,168 routines. At the menu checkpoint, the branch had 4,270 of the [4,884 mapped routines](port.md#the-map), or 76.4% of the original bytes. The [native player](native.md) now accounts for the whole map. See [the port overview](port.md) for the division of work and the tools.
  - **Selection and menus.** Coda reviewed Red’s [selection draft](https://github.com/CodaLilitari/OpenMKGold/commit/ed7c5a4929f86b56e8aaf3ec221d497b24e0d283). After dropping an overlapping tail, 72 routines in [choosing.c](../port/choosing.c) and two in [stack.c](../port/stack.c) remained. Coda added 28 routines in [menus.c](../port/menus.c). Some enhancements identify the caller by its return address. Use `port_call_at` [where the hook depends on it](port.md#calling-an-enhancement-from-c).
  - **Repeat the comparison** with `python3 -B tools/port check 1ST_READ.BIN DISC --work FOLDER --jobs 1 --moves 90 --unseen --fatalities all`. Keep `FOLDER` outside the checkout. [The results](port.md#how-it-is-checked) separate the routine comparisons from the end-of-match checks.
  - The remaining menu and memory card screens, platform services and drawing now run in C. [Follow-up checks](port.md#what-is-left) focus on fidelity.
  - **Costumes.** [The guide](costumes.md) covers the new mirror colors and the original costumes. The [disc test](costumes.md#how-to-verify-the-count) checks the table against the appearance records. Run [the live picker test](../tools/check_costumes.py) as well. It exercises overlapping flips and a mirror where P2 locks first.
  - **MK4 PC has the same port.** [OpenMK4](https://github.com/CodaLilitari/OpenMK4/blob/main/docs/port.md) has carried all of it over by 29 December 2026 and compared it with `MK4.EXE`, which also corrected [the map](port.md#the-map). Since then it can add Gold's six fighters to the PC game from the player's own disc, and with them Smoke, Cyber Sub-Zero, human Smoke and Meat from here ([its page about them](https://github.com/CodaLilitari/OpenMK4/blob/main/docs/gold-fighters.md)).
  - **Online checks** covered Windows and Linux on one machine. A match between two homes remains unverified. [Online play](online.md) and [updates](updates.md) explain why players should use matching versions and the same Enhanced mode.
  - **Pace:** the third batch, 1,438 routines (207 KB), took about four hours to write and four to check. The fourth, 924 routines (176 KB), took under three altogether, because the checker was there. The fifth, 1,248 routines (325 KB), took eleven hours with its checks, MK4 PC's port included. The sixth, 382 routines (94 KB), was written while those checks ran. Drawing, the menus and the very large ones will be slower.
  - **Watch out for the disc:** while a C routine waits for it, the game [loses frames](port.md#time-and-interrupts), so its `PORT` line has to say 4000000.
  - **Not in the repository:** the scripts that paired the routines. The map can be corrected by hand in the CSV.
- **Making a release:** move **Unreleased** in [CHANGELOG.md](../CHANGELOG.md) under the new version. Update the version in the README, its three translations, [play.md](play.md), [online.md](online.md) and [updates.md](updates.md). Update the [release notes](../.github/workflows/release.yml) and [packaged quick start](../tools/package_native.py). Push `main` and wait for CI, then push an annotated tag such as `v1.3.0`. The tag builds the four packages, checks them and publishes the release page. Without tag access, use [GitHub's release page](https://github.com/CodaLilitari/OpenMKGold/releases/new) with the new tag on `main` and the **Pre-release** label. The same workflow then attaches the packages and makes it the latest release.
  - **The Linux package is built in an Ubuntu 22.04 container.** A program only starts on systems at least as new as the one that built it. Every version up to v1.1.7 came from `ubuntu-latest`, by then Ubuntu 26.04, and did not open on 24.04. The release stops if the package needs more than glibc 2.35. Keep the SDL3 cache keys of the two systems apart, or the old problem comes back through the cache. CI runs the tests on Ubuntu 22.04 and 26.04, because players compile with GCC of both ages.
  - **Mac runners can run out.** The v1.1.7 build waited 15 minutes for one and was cancelled. **Re-run failed jobs** on the workflow run finishes the release.
  - **Windows without a Windows PC:** the Full ZIP's own tools set the game up under Wine 9 in about two minutes. Wine has no `CopyFile2`, so in that test copy add `import site` to `python/python314._pth` and a `sitecustomize.py` that deletes `_winapi.CopyFile2`. Wine also wants a clean environment (`env -i`).
- **MK4 PC:** Andrei has the 1998 PC CD and GOG's release (bought 16 December), both in `E:\OpenMK4-work`, for [OpenMK4](https://github.com/CodaLilitari/OpenMK4), our own reimplementation of the PC game, started the same day. Its handoff lists them. Nothing from either is in any repository. OpenMK4's Phase 0 (same night) hashed both: neither PC executable is mk4decomp's build, so PC-side names will need re-derivation there too.

## Open questions for Andrei

1. **The release: decided.** Andrei chose US V1.006 (`T-9701N`, Redump Rev 1) on 16 December 2026 ([disc notes](disc-notes.md#which-pressing-likely-the-bug-fixed-one)). On 17 December 2026 he confirmed **no interest in supporting the buggy original US gold first pressing (Rev 0)**; only the PAL release remains as an optional future regional variant.
2. **Goals: set.** Andrei set them on 16 December 2026: SDL3, modern netcode for online play, higher resolutions and widescreen, custom textures, mouse and keyboard ([game plan](game-plan.md#phase-4-goals)).
3. **Toolkit changes: decided.** Work for Gold may change the shared toolkit directly, as long as its tests and OpenDemolition's pinned cases still pass ([AGENTS.md](../AGENTS.md#generic-or-game-specific)).
4. **ZKaiMods.** Whether to send him a direct message about his announced recomp and his texture work (Andrei prefers a direct message to an unsolicited GitHub issue).

## Next, in order

**Current Phase 3/4 status and remaining native targets live in [handoff-2026-12-16-phase3.md](handoff-2026-12-16-phase3.md)**: native files (`gdFs` 1.07B), native saves (`bu*`), native controllers (`pd*`), fighting-game controls, HD SDL3/OpenGL play, hardware MSAA, true 16:9 widescreen, texture packs, save states, rewind, 2P online rollback netplay, the one-command local builder (`tools/build_gold.py`), and desktop GUI launcher (`tools/gold_launcher.py`) are all done and verified. Remaining work: interactive live-monitor playtest, native audio (`AUDIO64`/`MANATEE`), native Sofdec 1.28 FMV, native Kamui 1.10.0.1 graphics, and optional PAL disc support (buggy US Rev 0 dropped).

Steps 1, 2 and 4, and the wrapper below, were handed to Muse Code in [handoff-muse-2026-12-16.md](handoff-muse-2026-12-16.md) and [handoff-muse-2026-12-16-phase1.md](handoff-muse-2026-12-16-phase1.md) and are done (Phases 0–2, above).

1. ~~**Phase 0 on the disc**~~ — done: `data/known-files.json`, `data/disc-files-us.tsv`, [disc-notes.md](disc-notes.md), `tools/mkg_disc.py` (read-only `identify`/`ls`/`hashes`) + tests, all verified against the CHD. Keep survey outputs outside the checkout.
2. ~~**The library survey.**~~ — done ([disc notes](disc-notes.md#libraries-version-strings-in-1st_readbin)): Shinobi 1.43, Kamui 1.10.0.1 + Ninja 01000086 (live renderer unresolved), ADXF 5.52 / SFA 5.55 / SJ 5.45 (ADX core unversioned), Sofdec 1.28, Manatee AICA. **Verdict: no exact Demolition matches.** Correction (Red, 16 December): that does not block Phase 1. The reference build runs the libraries recompiled over its device models and uses no signatures; its signature matcher is not built yet ([its roadmap](https://github.com/CodaLilitari/katana-recomp/blob/main/docs/roadmap.md#phase-1-analysis-tools-mostly-done)). The new signature sets are needed for the native replacements, after the baseline runs.
3. **MK4 PC, side by side.** Use OpenMK4's reference executable (the 1998 CD build, chosen 16 December), and mk4decomp's names for it, to name what Gold shares with the PC game. Credit mk4decomp in `NOTICE` when its names are used.
4. ~~**Phase 1**: recompile, build headless with logged library stubs, run to the first device wait.~~ — done, and Phase 2 with it (M1–M5 above). Toolkit-side leftovers from Phase 0: CDDA still wants a libFLAC on Windows (WSL's `libFLAC.so.14` covers exports and runs), and `test_runtime.py`'s bare-`clang` PATH default still fails on this PC.

## Publishing

Red created [CodaLilitari/OpenMKGold](https://github.com/CodaLilitari/OpenMKGold) through Andrei's browser and pushed from the cloud workspace on 16 December 2026. The repository was public, with the shared toolkit pinned at `74b664a` and no GitLab mirror at the time.

## Setting up

- Clone with `--recurse-submodules`, or run `git submodule update --init`, to get the matching shared libraries and recompiler.
- Keep the disc image, MK4 PC and everything extracted from them outside the checkout.
- `python -B -m unittest discover katana-recomp/tests` and `python -B katana-recomp/tools/test_runtime.py` check the toolkit without a disc.
