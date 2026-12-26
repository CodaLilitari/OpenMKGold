# Game plan

Written 16 December 2026, the day the project started. The generic work happens in [katana-recomp](https://github.com/CodaLilitari/katana-recomp/blob/main/docs/roadmap.md); this page orders what *Mortal Kombat Gold* needs from it, and what is its own.

The early phases record the original project plan. **As of 26 December the [native build](native.md) uses no recompiled game code.** The [port notes](port.md) explain how to check the function inventory, investigate a mismatch and distinguish source coverage from tested behavior. The goals below remain useful as a verification checklist.

## The direction

**The primary build runs directly from the project’s C sources.** The player supplies a US V1.006 disc image for data. The native executable needs neither recompiled SH-4 code nor a Dreamcast CPU or device model.

The project started, like [OpenDemolition](https://github.com/CodaLilitari/OpenDemolition/blob/main/AGENTS.md#direction-a-port-not-an-emulation) and [OpenMKSF](https://github.com/CodaLilitari/OpenMKSF/blob/main/AGENTS.md#direction-a-port-not-an-emulation), by recompiling Eurocom's game code to C ahead of time and replacing the libraries it calls (Sega's Shinobi, the graphics library, CRI's middleware) with native code. The first playable version ran the recompiled libraries over katana-recomp’s device models. That version became a reference for the native work.

[katana-recomp](https://github.com/CodaLilitari/katana-recomp) still supplies the reference build for [call-by-call comparisons](port.md#how-it-is-checked). For example, the [native file functions](files.md) matched 2,467,813 calls. On 26 December Andrei chose to keep **Enhanced Recomp** and **Original Recomp** as optional, separately built players alongside the two native modes. [Setup](play.md#choose-how-to-play) remembers the last successful selection.

From the baseline, the port goes in two layers:

1. **Libraries.** Finish replacing the Dreamcast SDK and CRI middleware natively (Phase 3), so no Dreamcast device model is needed.
2. **Game code.** Replace Eurocom’s game routines in C. The [library boundary](library-boundary.md) and [map](port.md#the-map) use US V1.006 `1ST_READ.BIN` with SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`. The mapped range starts at `0x8C05D6A0` and ends just before `0x8C16E76C`.

This follows the path [OpenMK4](https://github.com/CodaLilitari/OpenMK4/blob/main/docs/game-plan.md) set for the PC game: keep the original running while its code is replaced piece by piece, then leave the original executable behind.

The clean-room rules in [AGENTS.md](../AGENTS.md#clean-room) apply throughout. No retail game data and no retail-derived decompiled source are committed; recompiler output is generated locally and never committed. Native code is written from the game binary's observed behaviour, hardware documentation and our own notes, and verified against the baseline. Names and notes from [mk4decomp](https://github.com/nathan-casabieille/mk4decomp) (MIT) and findings from [OpenMK4](https://github.com/CodaLilitari/OpenMK4) may inform it, with credit; mk4decomp's decompiled C never comes into this repository. A matching decompilation, if anyone wants one, goes in a separate repository, so that game-derived source never lives here.

## Prior art

Searched on 16 December 2026. Nobody has published a static recompilation of Mortal Kombat Gold that we could find.

- **[MaryNCRT/MORTAL-KOMBAT-GOLD-DECOMPILED](https://github.com/MaryNCRT/MORTAL-KOMBAT-GOLD-DECOMPILED)** is reverse engineering toward a native Windows and Linux port with modern graphics, modding and online play. Its [progress page](https://github.com/MaryNCRT/MORTAL-KOMBAT-GOLD-DECOMPILED/blob/main/PROGRESS.md), last updated 8 November 2026, reports Phase 1 (rebuilding the SH-4 engine) in progress and no port code yet. It has chosen a reconstructed decompilation with **no recompiled code**, and its only SDK item is tagging CRI and Shinobi strings; nobody there is replacing the libraries. Its findings are real and useful as pointers: a combat script interpreter with a 120-entry opcode table, packed animation rotations, and 148 `GEO` model files. **It states no licence**, so its code and tables are off limits here ([AGENTS.md](../AGENTS.md#clean-room)); we confirm anything it found against the binary ourselves, and credit it where it led us.
- **ZKaiMods**, a modder known for Mortal Kombat Gold skins and a texture replacement tool (MKGE, April 2026, on [Mortal Kombat Secrets](https://www.mksecrets.net/forums/eng/viewtopic.php?t=51449)), [posted a video](https://www.youtube.com/watch?v=kXmmiFPelCc) around 21 November 2026 saying he had started "a recomp" of the game. Its approach was not public in what we could read. Worth a direct message before either project goes far, since a texture-pack format could be shared.
- **Dreamcast recompilers.** sp00nznet/dcrecomp (used for *ChuChu Rocket!*) and bwalsh321/dc-recomp are GPL-2.0 and keep a model of the console's chips under the game; OpenDemolition set them aside for both reasons ([its handoff](https://github.com/CodaLilitari/OpenDemolition/blob/main/docs/handoff.md#the-approach)). Other Dreamcast recomps exist (*Street Fighter Alpha 3*, *Outtrigger*, *Rayman 2*); their licences have not been checked, so treat their code as off limits until someone does.
- Other Mortal Kombat ports: *Mythologies*, *Shaolin Monks*, *Komplete Edition* and the arcade MK1 to UMK3 have recomps; [OpenMKSF](https://github.com/CodaLilitari/OpenMKSF) is ours for *Special Forces*. None that we found covers MK4's engine.

## Which disc

Gold was released twice in North America: the first pressing on a gold-tinted disc, then a re-release on a red-tinted one about a month later that fixed bugs ([Wikipedia](https://en.wikipedia.org/wiki/Mortal_Kombat_Gold), [Giant Bomb](https://www.giantbomb.com/mortal-kombat-gold/61-4652/)). There was also a European release.

**Decided, 16–17 December 2026: US V1.006 (`T-9701N`, Redump Rev 1) is the canonical US target.** Phase 0 found Andrei's disc to be `T-9701N` version 1.006, whose files match Redump's `(USA) (Rev 1)` byte for byte (the bug-fixed red re-release, [disc notes](disc-notes.md#which-pressing-likely-the-bug-fixed-one)). On 17 December 2026 Andrei confirmed we have **no interest in supporting the buggy original US gold first pressing (Rev 0)** — US V1.006 (Rev 1) is the sole US release supported, with the PAL release as the only optional future regional variant.

## MK4 PC as a reference

Gold runs on Mortal Kombat 4's engine ([MobyGames](https://www.mobygames.com/game/3889)), and Eurocom also made MK4's Windows port ([TCRF](https://tcrf.net/Mortal_Kombat_4_(Windows))), which is sold on GOG. Andrei has both the 1998 PC CD and the GOG release (16 December 2026). The PC game is far better understood than Gold:

- **[mk4decomp](https://github.com/nathan-casabieille/mk4decomp)** (MIT) is a matching decompilation of the PC executable: all 2,914 functions rebuilt byte for byte, with names and notes on the renderer, the fight state machine, menus and file formats.
- **[OpenMK4](https://github.com/CodaLilitari/OpenMK4)**, our own OpenJKDF2-style reimplementation of the PC game, started the same day. What it learns about the engine is meant to flow both ways.

What MK4 PC can give us, and what it cannot:

- **Names.** mk4decomp's names, and strings and file names in the PC executable, can name functions and data whose SH-4 counterparts have none. Matching is by behaviour, strings, constants and call shape; the two builds are different compilers for different CPUs, so byte patterns will not carry across. MIT lets us use mk4decomp's names and notes with credit; its decompiled C never comes into this repository, which holds no game-derived source.
- **Formats.** Model, animation, script and archive formats are likely shared or close. Anything learned from PC files is a lead to confirm on the disc, not a fact about Gold.
- **Behaviour.** The PC game runs natively today, so it can answer "what should happen here" questions (a move's timing, a camera, a menu path) for the parts Gold did not change.
- **Not a substitute.** Gold adds six fighters, new arenas and a different weapon system, runs on the Dreamcast's graphics chip and libraries, and is the game we are porting. MK4 PC is never linked into, copied into or shipped with OpenMKGold, and nothing from it is committed ([AGENTS.md](../AGENTS.md#never-commit-game-files)).

Which PC executable to compare against is OpenMK4's first decision (the CD's, if it is the build mk4decomp matched); use the same one here.

## The arcade program as a reference

Added 21 December 2026, after reading the MK4 arcade program (version 3.0, MAME's `mk4` set) next to Gold's. Gold's own game code is a translation of the arcade's assembly, routine by routine and in the same order. It even keeps the arcade processor's registers, as fixed words in memory (R0 at `0x8C2F3130`, AR0 at `0x8C2F3104`), and its 32-bit word addresses. So for the parts Gold did not rewrite, the arcade program answers "what is this meant to do", down to the constant.

- **What it gave us first:** [seven effects Gold lost](arcade-effects.md), most of them still in its executable.
- **What it can give the true port:** the intent behind each game routine. A scripted comparison has paired 1,256 of the arcade's 2,358 routines with one of Gold's so far. [The map](port.md#the-map) lists them and says how strong the evidence is for each.
- **What it cannot give:** the renderer, which Eurocom wrote anew for the Dreamcast, and everything Gold added.

## Phase 0: know the disc

**Status: completed** (Muse Code, 16 December 2026; [handoff](handoff.md#where-things-stand), [disc notes](disc-notes.md)).

Phase 0 used the original US CHD and the [disc survey tools](disc-notes.md). See the [recorded hashes](../data/known-files.json) for the reference files.

- Identify and hash the image and `1ST_READ.BIN`: product number, version, IP.BIN date, volume name (`tools/dcdisc.py identify`). Record them in `data/`.
- The file list with LBAs and sizes, and any archives (the `GEO` files above are a start).
- **The library survey, which decides how much carries over from Demolition.** Which Shinobi version, which graphics library (Kamui, Kamui2 or Ninja; a 1999 launch title may differ from Demolition's 2000 Kamui2), which CRI versions (ADX, Sofdec, AFS), and whether the code is loaded in pieces after boot. Demolition's signature sets are for Shinobi 1.68, Kamui2, ADX/ADXF 5.55 and Sofdec 1.31; any other version gets its own set in katana-recomp.
- The first boundary: which library functions game code calls, and any game code that touches hardware registers itself (`tools/sh4scan.py`, `tools/strxref.py`, `tools/hwscan.py`, `tools/boundary.py`).
- The [disc notes](disc-notes.md) record surviving references to Belokk. The strings alone do not establish a playable fighter.

## Phase 1: the code

**Status: completed** (Muse Code, 16 December 2026). All 8,019 functions of `1ST_READ.BIN` recompiled; no code is loaded after boot beyond the Manatee/AUDIO64 AICA drivers.

- Recompile `1ST_READ.BIN` with katana-recomp and build it headless with every library entry a logged stub, then run it to its first device wait.
- Find any code loaded after boot (overlays or modules) and recompile it too, called while it is the one in memory, as OpenMKSF does for its overlays.
- Start the symbol map under `symbols/`, in the format OpenOutwars and OpenDemolition use, with names from MK4 PC marked as such.

## Phase 2: the baseline

**Status: completed** (Muse Code and Vespera, 16 December 2026). Headless and window builds with all three audio layers, and **7 scripted reference cases** pinned in `tools/check_startup.py` (`logos`, `title`, `options`, `practice`, `arcade`, `versus`, `combat`) plus `nodisc`. This baseline is the verification oracle for everything that follows.

- On katana-recomp's device models, headless: logos, title, attract mode, character select, a fight to its end. Then in a window through katana-recomp's play front end, with sound, controls and saves.
- Scripted runs pinned as references (frames, RAM at safe points, library calls), the same on Windows and Linux, as OpenDemolition's 21 cases are. A fighting game needs at least: a full arcade ladder on a script, every arena loaded, a fatality, a weapon pickup, and two players.

## Phase 3: replacements

**Status: in progress** (Vespera, 16–17 December 2026). **Done:** Shinobi 1.43 `gdFs` 1.07B files (35 functions, [files](files.md)), `bu*` VMU saves (15 functions, [saves](saves.md)) and `pd*` controllers (5 functions, [controls](controls.md)); native builds run with 0 GD-ROM calls, 0 Maple storage frames and 0 Maple controller DMA frames. **Remaining,** per the [library boundary](library-boundary.md#phase-3-replacement-order-files-first): Audio64 `ac*`/`am*` sound and Manatee `sd*`, CRI Sofdec 1.28 `mwPly*` movies, Kamui 1.10.0.1 `km*` graphics, and Shinobi core/system/timing (`syChain*`, `sy*`, `crt0`). See [True port 1](#true-port-1-finish-sdk-and-middleware-independence).

Each library family replaced natively and checked against the baseline, in katana-recomp's order. Where Gold uses the same library versions as Demolition, the replacement should work with little more than a signature match; that is the toolkit's real test. Where it does not, the new version goes into katana-recomp for every game after this one.

## Phase 4: goals

**Status: mostly done** (Vespera, 16–17 December 2026). SDL3 player, HD scaling, hardware MSAA, unstretched 16:9 widescreen, texture packs, save states and rewind, fighting-game keyboard, gamepad and fight-stick bindings with rebinding, 2-player UDP rollback netplay with a relay, the in-game `ONLINE` lobbies menu, the Row 5 hidden roster, the One-Time Setup GUI and the multi-platform release workflow have landed ([play](play.md), [online](online.md)). Still open: the interactive live-monitor play test ([handoff](handoff-2026-12-16-phase3.md#remaining-next-steps)).

**Andrei's goals, set on 16 December 2026**, as for OpenDemolition:

- **SDL3** for the window, input and sound, through katana-recomp's play front end, which already uses it.
- **Modern netcode for online play.** Rollback is what fighting games need most, and katana-recomp already has it: lockstep and rollback over UDP, with whole-machine fingerprints compared as the game runs. Gold is a two-player game, so it fits the existing model directly. Still to do there: a relay for players behind NAT, and a lobby.
- **Higher resolutions, and widescreen** where the camera allows it without showing what the arenas were never built to show.
- **Custom textures**: dump the game's textures and replace them by hash, at any size, with katana-recomp's tools. ZKaiMods' texture work is a possible collaboration.
- **Mouse and keyboard**, with rebinding, alongside any gamepad or arcade stick.
- Save states and shorter loads, both free from katana-recomp.

## True port: beyond recompilation

Added 18 December 2026. These phases carry OpenMKGold from the recompiled baseline to a true native port. True port 1 finishes Phase 3 and can run alongside the start of true port 2.

**On 22 December 2026 Andrei made this the main job**, ahead of new enhancements. [The port](port.md) describes the method, the map and how each replacement is checked. Replacements go in routine by routine, from the bottom of the call graph up, so every version stays playable. The subsystems below are the goals along that way, not separate builds.

### True port 1: finish SDK and middleware independence

The original Phase 3 plan called for the following replacements. The standalone player now uses [native audio](../engine/audio.c), [movies](../engine/movie.c), [graphics](../engine/mkg_graphics.c) and [startup](../engine/game.c). The [verification notes](handoff.md#what-was-checked) record the paths tested.

- **Sound:** Audio64 `ac*`/`am*` (native mixer `kr_mixer` directly under them) and Manatee `sd*` ([sound](sound.md)).
- **Movies:** CRI Sofdec 1.28 `mwPly*`/`mwMng*`, with a native MPEG-1 video and stereo PCM decoder, retiring the YUV converter, Manatee, and the ADX/ADXF 5.52, SFA 5.55 and SJ 5.45 code Sofdec uses internally.
- **Graphics:** Kamui 1.10.0.1 `km*` texture and render control. The game's own 8 direct Tile Accelerator polygon-FIFO writers (`0x8C168F20`–`0x8C16B5C0`) are game code, not library code, so they are replaced with the renderer in true port 3.
- **Shinobi core:** `syChain*`, system and timing (`sy*`, `syStart`, `syRtc`, `syG2`) and `crt0`.

The C library / libgcc / heap block stays recompiled only while game code is recompiled; native game code uses the host C library.

**Exit:** the recompiled game code runs with no Dreamcast device model behind it.

### True port 2: name and map Eurocom's game code

Red mapped 4,884 candidate entries on 22 December 2026. Of these, 4,111 (76% of the bytes) have a twin in MK4 PC or the arcade program. [The map](port.md#the-map) and [the inventory](../tools/port/native_report.py) now distinguish callable routines from fragments, table initializers and platform services. Some routines still need descriptive names.

- Extend the names across the game-code range (295 confirmed symbols in `symbols/mkg_us_v1.006.csv` before the map), and divide it into subsystems: startup and main loop, file and asset loading, formats, renderer and camera, fight state machine, combat script interpreter, animation, sound glue, menus and UI, movies, saves and options.
- Cross-reference names and notes from OpenMK4 and mk4decomp where the MK4 engine is shared, matching by behaviour, strings, constants and call shape ([MK4 PC as a reference](#mk4-pc-as-a-reference)). Credit mk4decomp in `NOTICE`.
- Record each subsystem's inputs, outputs and state, so it can be shadowed.

**Exit:** a subsystem map with named entry points and a replacement order.

### True port 3: clean-room native game engine, subsystem by subsystem

**26 December 2026.** Red’s earlier port and selection draft, with corrections and further menu work by Coda, reached 4,270 routines. The [C port](port.md) now contains 4,691 game routines plus 32 native entry points in the engine. The player includes the remaining menus, save support, platform services and drawing code. See [how the port is checked](port.md#how-it-is-checked) and [what remains](port.md#what-is-left).

The original plan grouped the clean-room C11 work into seven areas.

1. **Formats and loaders:** archives, `GEO` models, textures, animation and script data, read from the player's own disc.
2. **Renderer and camera:** the drawing the game does through Kamui and its direct polygon-FIFO writers, on the native renderer.
3. **Fight state machine and combat script interpreter.**
4. **Animation.**
5. **Menus, character select and UI,** including the in-game `ONLINE` entry and Row 5 roster as native features.
6. **Sound, movie and CD-DA glue,** calling the native libraries from true port 1.
7. **Rollback-ready game state:** game state held in structures the native engine owns, so save states and rollback snapshot the game rather than the whole machine.

The [reference cases](#phase-2-the-baseline) exercise part of each subsystem. The checker compares the C routines reached during play and in extra trials. OpenMK4 informed the engine architecture where the games share it. Gold’s own binary and disc establish the differences, including six extra fighters, new arenas, a revised weapon system and Dreamcast asset formats.

**Exit:** every game subsystem runs natively, shadow-verified.

### True port 4 — standalone native play

- Neither native mode recompiles, links or runs the original program. Both load the verified data portion of the boot file from disc.
- Windows and Linux packages have been exercised locally. The [macOS build](../.github/workflows/release.yml) still needs a run on Apple silicon.
- The reference tools remain available to developers. Players who choose a Recomp button build that mode separately, on their own machine.
- The Phase 4 features (HD, MSAA, 16:9, texture packs, save states, rollback and lobbies) carry over to the native engine.

**Exit:** a true native port with zero recompiled SH-4 code and no Dreamcast hardware model.

## Releases

The [release workflow](../.github/workflows/release.yml) assembles the C player, SDL3, the graphical setup and an opt-in update helper. Players supply a US V1.006 disc image. Setup verifies the data and saves the path to the image. Native play starts without a build. Only the two optional Recomp modes require a compiler.

The [published v1.1.x packages](https://github.com/CodaLilitari/OpenMKGold/releases) use the earlier local build system. Their updater can install a native release beside an existing copy. See [updates](updates.md) for details. Source changes here do not update a published package.
