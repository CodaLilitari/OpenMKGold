# Native OpenMKGold

OpenMKGold ships a **true native C port** and supports a separate **statically recompiled version (Recomp)** on Windows, Linux and Apple silicon Macs. Use [One-Time Disc Setup](play.md#choose-how-to-play) to choose either version with Enhanced or original rules. The native port has shipped prebuilt since v1.2.0. See [migration from v1.1.x](updates.md#moving-from-a-v11x-installation).

## What the player runs

The **Play Native Enhanced Port** and **Play Native Classic Port** buttons launch the same desktop executable. It links C from [engine](../engine), [port](../port), the selected [enhancements](../native/enhancements-us-v1.006.csv) and the shared runtime libraries listed in [native_game.py](../tools/native_game.py). It needs neither an SH-4 CPU loop nor a local code generator. It boots through `mkg_start`, calls the game scheduler from `mkg_step` and submits scenes directly to the renderer. The player keeps the original game data layout, identifiers, timing conventions and single-precision arithmetic where the scripts depend on them.

[game.c](../engine/game.c) checks the US V1.006 disc. The whole-file reference SHA-256 for `1ST_READ.BIN` is `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`. The native player checks the length and only loads the 4,843,541 bytes from file offset `0x16A02C` through the end of the file. Their SHA-256 is `a67410c222758442a275e671c651c0fb50d09f9357069e971082a84815994fc5`. The earlier program bytes supply no executable code to the player. The disc remains necessary for game data, graphics, movies, sound and music.

In an [earlier Windows test](handoff.md#what-was-checked), the native player ran the same fight twice. The second run used a private test copy with the first 1,482,796 bytes of `1ST_READ.BIN` zeroed and the data section intact. All 5,900 game state hashes, four captured frames and a full save matched the original run. For normal play, use your unmodified image.

Scripts can name functions by their original identifiers. The build makes a sorted table from the declarations in our C sources. An unknown call prints its identifier and recent callers and stops. There is no fallback. The `f_...` names in the enhanced hooks are preprocessor aliases for the C functions that those hooks wrap.

**Play Enhanced Recomp** and **Play Original Recomp** follow a separate path. The [local builder](../tools/build_gold.py) translates the SH-4 program on the verified disc into C ahead of time and compiles the selected player. Generated game code stays local. Developers also use static recompilation for [reference comparisons](port.md#how-it-is-checked).

### How to tell which version is running

Open **OpenMKGold-Setup** to switch versions. Once Setup saves your choice, look for the `mode=` line in `game/setup_complete.txt`. Keep that file private because it also contains your disc path. The [launcher](../launcher/setup_install.h) selects the following executable in `game/` (with `.exe` on Windows).

| Saved mode | Executable |
| --- | --- |
| `native-enhanced` or `native-classic` | `OpenMKGold-game` |
| `recomp-enhanced` | `OpenMKGold-Enhanced-Recomp` |
| `recomp-original` | `OpenMKGold-Original-Recomp` |

The native executable also verifies the disc for Setup. All four choices write `native=1` for the updater. An older installation migrated from v1.1.x may have no `mode=` line. In that case, the launcher chooses Native Classic for `enhanced=0` and Native Enhanced otherwise.

## Offline disc packs

[HD Packs in Setup](hd-packs.md) and `--configure DISC --hd-packs-v2` call the same prebuilt player. For a standalone build run `OpenMKGold-native --build-hd DISC NEW_DIRECTORY`. The directory must be new. This operation is stricter than ordinary native play. It checks the complete US boot file and both asset groups before writing the first output. The portable package checks the [manifest](../recipes/hd-v2.json) against the compiled catalog at build time.

The renderer and sound mixer accept `--textures DIR` and `--sound-pack DIR` in both engines. Setup saves `--refined`, `--textures hd-v2/textures` and `--sound-pack hd-v2/sounds` under `game/options.txt`. Output is local to each machine. The original disc remains necessary at runtime.

## The two optional recomp modes

[Setup](play.md#choose-how-to-play) also exposes **Enhanced Recomp** and **Original Recomp**. Only selecting one of these modes runs the local build helper. Both use the shared file, controller and VMU libraries and skip the `port/` overrides. Only Enhanced Recomp adds the roster and online hooks.

The package includes the kit's compiler inputs and Python tools. [build_gold.py](../tools/build_gold.py) is packaged as `tools/recomp_gold.py`. It verifies the whole boot program, builds in a temporary directory under `game/`, replaces only the requested executable on success and deletes the working files. The packaged `tools/build_gold.py` filename is reserved for the [old updater handoff](../tools/upgrade_native.py). No boot program or generated code goes in the distribution.

The launcher reads a fixed mode from `game/setup_complete.txt`. It opens the corresponding prebuilt or locally built executable without invoking the builder again. Recomp quick states go in `game/states-recomp-enhanced` or `game/states-recomp-original`. The native player uses `game/states` by default. VMU cards and controls are shared across those players.

### Comparing the two engines

Expect differences in loading times. In a Windows test of Cyrax against Baraka,
the native and recompiled Enhanced players displayed identical title, menu,
roster, versus and opening-round pictures. The same versus picture appeared
earlier in native play, as did the start of the round. Combat particles differed
under scripted input. Compare game events when reviewing the two engines.
Use matching engine versions for [online play](online.md). The direct and relay
checks within a native revision require agreement on every confirmed state.

## Build a player from source

Use a recursive checkout, Python 3.10 or later, a C11 compiler and SDL3 development files. Pass an output folder **outside Git**. Building needs no disc or extracted game file.

```sh
git submodule update --init --recursive
python3 -B tools/native_game.py --out ../mkg-player --cc cc
../mkg-player/OpenMKGold-native --print-bindings
../mkg-player/OpenMKGold-native --verify-disc "/path/to/Mortal Kombat Gold (USA).chd"
../mkg-player/OpenMKGold-native "/path/to/Mortal Kombat Gold (USA).chd"
```

On Windows, use a native x64 Python interpreter, a UCRT MinGW compiler and the matching SDL3 MinGW development folder. The latter contains `include/SDL3/SDL.h`, `lib/libSDL3.dll.a` and `bin/SDL3.dll`.

```powershell
python -B tools/native_game.py --cc clang --sdl3 D:/SDL3/x86_64-w64-mingw32 --out D:/mkg-player
D:/mkg-player/OpenMKGold-native.exe --print-bindings
```

Use `--classic` at launch to turn off the enhancements, or `--classic-only` at build time to omit their source entirely. Add `--headless` at build time for the software-rendered test host without SDL3. Its arguments are the image, number of ticks and an optional output PPM. Give a local path for your own VMU files when testing. Never commit captures of individual assets, disc files, private saves, or generated code.

## Assemble a portable folder

[package_native.py](../tools/package_native.py) builds the player and the launcher in a separate work directory. Run it on the target OS. `--archive` also makes a ZIP on Windows or a tar.gz on Linux and macOS. The example uses the v1.4.1 release label. For a private preview, append `-preview`.

```sh
python3 -B tools/package_native.py --version v1.4.1 --cc cc \
  --dest ../mkg-dist --work ../mkg-objects --sdl3 /path/to/sdl-prefix \
  --sdl-license /path/to/SDL3/LICENSE.txt --archive
python3 -B tools/verify_native_package.py --run ../mkg-dist/*.tar.gz
```

On Linux add `--sdl-lib` if `libSDL3.so.0` lives outside the prefix's `lib` directory. On macOS the builder adjusts the SDL3 library references and ad hoc signs the binaries. On Windows also pass `--python` pointing at an extracted official x64 CPython 3.14 embeddable distribution for updates, HD Cinematics and the optional Recomp builds. Add `--compiler` with the pinned LLVM-MinGW ZIP for Windows Full. Both variants use the same prebuilt player. The [release workflow](../.github/workflows/release.yml) records the versions and the checks used for each platform.

Only use `--run` with your own trusted build. It unpacks through the actual updater into temporary storage, checks the layout, rejects a bad image through the launcher, and asks the player for the control bindings.

## Test setup and update migration

The launcher and updater share `OpenMKGold --configure PATH [--classic | --recomp-enhanced | --recomp-original] [--hd-packs-v2]`. On Windows the entry point is `OpenMKGold.exe`. The launcher still accepts `--hd-packs` from older updaters. During a fresh installation that flag keeps the `hd-v1` path for their saved options. Setup verifies the image through the staged native player before committing settings. The GUI also exposes verification alone. Reopening setup preserves extra options and control profiles.

For a complete local update test use a trusted archive with a stable **test** version newer than v1.1.8, and a new scratch folder outside a checkout. No GitHub release is needed.

```sh
python3 -B tools/check_native_update.py ../mkg-dist/openmkgold-v1.4.1-linux-x64.tar.gz \
  "/path/to/Mortal Kombat Gold (USA).chd" --work ../mkg-upgrade-test
```

The fixture provides release metadata and bytes locally. It exercises the normal digest check, extraction, disc verification, player preparation and file migration. Use `--updater` with a trusted copy of a prior release's helper to exercise the compatibility path, `--classic` for Native Classic, or `--card` with a private VMU image to verify a byte-for-byte copy. Add `--hd-packs` to rebuild Art and Sound from the disc. The checker requires the HD 2 completion stamp, 165 textures and 812 sounds. A v1.3.x updater keeps the pack in `hd-v1`. The current updater writes `hd-v2` and updates both option paths. With the current updater, pass `--recomp enhanced` or `--recomp original` to test a fresh build of just that mode. See [updates](updates.md) for the files copied and the limits of a side-by-side install.

### Check HD Cinematics

[HD Cinematics](cinematics.md) has its own build step. The `--hd-packs` flag continues to mean textures and sound only. Inside an unpacked development package outside Git, use a local FFmpeg and a configured native player. For example, on Linux or macOS run the following commands. On Windows substitute `python/python.exe` and `game/OpenMKGold-game.exe`.

```sh
python3 -I -B tools/movie_pack.py --game game --disc "/path/to/Mortal Kombat Gold (USA).chd" --intro
game/OpenMKGold-game --check-movie MVINTRO.SFD game/movies-v1/portable/MVINTRO.SFD.mkgv portable
game/OpenMKGold-game --no-config --disc "/path/to/Mortal Kombat Gold (USA).chd" --preview-intro portable
```

- Build one movie with `--movie NAME.SFD` or the whole catalog with `--all` in place of `--intro`. For the other recipe, add `--profile hybrid` after [configuring the local GPU tools](cinematics.md#optional-rtx-hybrid). Playing an existing pack does not require those tools.
- Run the [launcher integration test](../tests/test_setup_movies.c) in a fresh, disposable package with an empty `.fixture` file. It uses an actual disc, local FFmpeg and a hidden OpenGL window. It builds and plays the intro, stops a batch, confirms the saved movie preference and checks that the other packs stayed disabled. Keep the test output and movie files outside version control.
- To exercise the current updater, add `--portable-intro /path/to/MVINTRO.SFD.mkgv` to the migration test above. It checks the old and new files byte for byte and asks the new player to decode the complete movie. The archive must include HD Cinematics.
- For a timing comparison, preview shots use 60 Hz ticks. In a 4:3 Windows test of the US image at 1× scale with no MSAA, `--shot 1911=native.ppm` on the Portable preview matched `--shot 3984=recomp.ppm` during uninterrupted startup in each Recomp mode. The two players count different events. Normal gameplay keeps its existing capture numbering.

## Verify the player

### Compare x86-64 and ARM64

Both are 64-bit architectures. To compare their game states on one Linux PC, build two [headless players](../tools/native_game.py) from the same checkout. This example uses an AArch64 cross compiler and QEMU user mode. Replace `DISC` with the path to your own US V1.006 image. Use a writable directory outside any Git checkout for all three outputs.

```sh
python3 -B tools/native_game.py --headless --cc gcc --out ../gold-x64
python3 -B tools/native_game.py --headless --cc aarch64-linux-gnu-gcc --out ../gold-arm64
python3 -B tools/compare_players.py ../gold-x64/OpenMKGold-native ../gold-arm64/OpenMKGold-native DISC \
    --qemu "$(command -v qemu-aarch64)" --sysroot /usr/aarch64-linux-gnu --work ../gold-checks
```

For a quick check add `--case red-rain --ticks 9000`. With no case filter the [checker](../tools/compare_players.py) drives both controllers through the menus, plays all 25 Enhanced roster slots across 18 arena choices and runs a Classic match. Each script lasts 16,800 clock ticks. The checker confirms the fighters, stage and weather at tick 9,000, then verifies the longer run repeats the same opening. A match can be over by the last tick.

**The v1.4.0 release candidate matched on all 292,220 recorded frames.** At revision `7e3eb344b792f5a6` we ran the full set on Linux x86-64 and Linux ARM64 under QEMU in two batches. The 17 returning scripts matched on 261,460 frames and the two new ones matched on 30,760. Each pair produced 15,380 records over 16,800 ticks. The opening movie accounts for the difference. The runs test simulation agreement across these builds. A Mac running the macOS download is a separate test.

To isolate the [two new arenas](arenas.md#from-drowned-line-to-cinder-row) on development builds, add `--case crossing --case cinder-row`. The first match selects Drowned Line. Baraka uppercuts Cyrax through the ceiling. The second starts on the roof. These rooms and The Ladder all report stage 13. The current checker requires the music change, six timed [ceiling and hatch effects](handoff.md#v141-uppercut-sound) on the uppercut route and a landing mark owned by Cyrax with oil enabled. Use the matching checker from the v1.4.0 tag for the older traces below. A matching pair of wrong rooms would otherwise pass the hash check.

On 30 December 2026 both Linux builds agreed on all 30,760 frame pairs in these two cases at native revision `7e3eb344b792f5a6` for v1.4.0. Their traces also match the earlier run at `bcc3404cb22d479e` before the two-on-two merge. Both used GCC 15.2.0, with ARM64 under QEMU 10.2.1. The track changed from 32 at tick 6801 to 31 at 7278 on the uppercut route. Direct entry played 31 at 6801. Both players recorded the landing oil mark. These are Linux headless checks. The table gives the SHA-256 of the trace lines joined by a single LF without a trailing newline.

| Script | Clock ticks | Matched frames | Trace SHA-256 |
| --- | ---: | ---: | --- |
| `crossing` | 16,800 | 15,380 | `12404a14f6b8c92eda767e5f479ce216d0d3526d221b0f15cc131184b3410fe6` |
| `cinder-row` | 16,800 | 15,380 | `49ec96148eb31053372fd2b3633235498ae586dbd40ac1d39a3a67839263f080` |

The players run in sequence in fresh directories. Each writes `MKG_HASHES` to `trace.txt`. The checker compares the tick numbers, checks the number of records against the player's submitted frame count and compares every fingerprint. A difference between two half-second checks still fails the test. Keep the private logs and `results.jsonl` outside Git. The [online test](online.md#native-v140-on-windows-x64) checks rollback and the build handshake separately.

To compare both finishers for each of the 20 original fighters, use the [finisher test driver](../tests/native_finisher.c). The driver shortens each fight, waits for a knockout from a real strike and starts the selected finisher. This checks the resulting simulation, including the camera and debris. The input combinations need a separate test.

```sh
python3 -B tools/check_native_fighters.py --build-only --cc gcc --work ../gold-x64
python3 -B tools/check_native_fighters.py --build-only --cc aarch64-linux-gnu-gcc --work ../gold-arm64
python3 -B tools/compare_players.py ../gold-x64/OpenMKGold-native-test ../gold-arm64/OpenMKGold-native-test DISC \
    --qemu "$(command -v qemu-aarch64)" --sysroot /usr/aarch64-linux-gnu --work ../gold-checks --finishers all
```

For a shorter run replace `--finishers all` with `--finishers cyrax`. Both test executables can share the object files of the headless builds above. The [handoff](handoff.md#native-netplay-on-x86-64-and-arm64-29-december-2026) records the revisions and results.

### Desktop and gameplay checks

Run these commands in a recursive source checkout. Give the tests a writable temporary directory outside Git. Use an SDL3 desktop build for the first two tests. On Linux with Mesa you can set `SDL_VIDEODRIVER=offscreen` for unattended tests.

```sh
python3 -B tools/check_native_play.py ../mkg-player/OpenMKGold-native DISC --case all
python3 -B tools/check_costumes.py ../mkg-player/OpenMKGold-native DISC --fights --prototypes --teams
python3 -B tools/check_native_play.py ../mkg-player/OpenMKGold-native DISC --case costumes
python3 -B tools/check_native_fighters.py DISC --work ../mkg-rounds --cc cc --fighters all --arcade
python3 -B tools/port native --boot BOOT
```

Replace `DISC` with the path to the US disc image. Only the last check needs `BOOT`, a local copy of that disc's `1ST_READ.BIN`. Omit `--boot BOOT` to check just the source inventory. For a Windows package, point the first two commands at `game/OpenMKGold-game.exe` after setup.

- **Desktop play.** The offline test compares a 2× title picture and every state after a reload. A solid-color replacement must change the picture without changing gameplay. The direct and relay cases run two local players with eight frames of rollback, checking all 6,000 confirmed ticks. These are loopback tests.
- **Picture and sound.** Run `--case presentation` to repeat one menu visit three times with a dummy sound device. [The checker](../tools/check_native_play.py) compares every recorded state, checks original and refined frames, and requires 48 kHz output and reconstructed samples on both HD paths. Filter Only must bypass local WAVs. Use [the pack checker](sound.md#local-sound-packs) for the complete inventory.
- **Memory cards.** Use `--case cards` to test just the shared saves. Classic saves to a fresh, temporary card. Enhanced loads that file and erases it. A second card checks the other direction. The test checks the Classic file and full card against the [reference hashes](../data/saves-us-v1.006.json), verifies that loading leaves each card unchanged and counts the free blocks after erasing.
- **Selection.** The costume checker drives both cursors through the roster. The optional `--fights` cases also check the models selected at match time.
- **Finishers.** The [test driver](../tests/native_finisher.c) sets up the end of a round, waits for a real knockout, then directs the winner to the selected finisher. It checks the resulting game phases, rendering and audio. It does not enter the controller combination or judge the picture by eye.
- **Arcade progression.** With `--arcade` the driver also starts an Enhanced game on a fresh memory card. It gives Cyrax the health lead and shortens the clock after the first second of each round. The game handles opponents, timeouts, round and match results, the ending movie, high scores and the return to the menu. The check requires 14 shortened rounds, Goro and Shinnok at the top of the ladder, movie frames, sound and rendered scenes.
- **Source inventory.** The [map audit](../tools/port/native_report.py) accounts for the 4,884 original map entries and verifies 11,741 initialized words across 40 startup routines with the disc data. See [the port](port.md) for the breakdown and the separate reference checks.

For the GUI and updater use the same test executable as the [CI workflow](../.github/workflows/ci.yml). Compile `tests/test_setup_tools.c` against SDL3. Run `tools/test_native_setup.py TEST` with `--dll PATH/SDL3.dll` on Windows. Add `--bridge TEST` to the migration command above to drive the launcher's Python discovery, disabled and manual checks, daily check, installation and switch to the new player. The test helper accepts local fixtures only. Its commands are absent from the shipped launcher.
