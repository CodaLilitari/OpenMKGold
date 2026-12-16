# Game plan

Written 16 December 2026, the day the project started. The generic work happens in [katana-recomp](https://github.com/CodaLilitari/katana-recomp/blob/main/docs/roadmap.md); this page orders what *Mortal Kombat Gold* needs from it, and what is its own.

## The direction

The same as [OpenDemolition](https://github.com/CodaLilitari/OpenDemolition/blob/main/AGENTS.md#direction-a-port-not-an-emulation) and [OpenMKSF](https://github.com/CodaLilitari/OpenMKSF/blob/main/AGENTS.md#direction-a-port-not-an-emulation): recompile Eurocom's game code to C ahead of time, and replace the libraries it calls (Sega's Shinobi, the graphics library, CRI's middleware) with native code. The first build that boots runs those libraries recompiled over katana-recomp's device models. That build is the reference, not the product. A matching decompilation, if anyone wants one, goes in a separate repository later, so that game-derived source never lives here.

## Prior art

Searched on 16 December 2026. Nobody has published a static recompilation of Mortal Kombat Gold that we could find.

- **[MaryNCRT/MORTAL-KOMBAT-GOLD-DECOMPILED](https://github.com/MaryNCRT/MORTAL-KOMBAT-GOLD-DECOMPILED)** is reverse engineering toward a native Windows and Linux port with modern graphics, modding and online play. Its [progress page](https://github.com/MaryNCRT/MORTAL-KOMBAT-GOLD-DECOMPILED/blob/main/PROGRESS.md), last updated 8 November 2026, reports Phase 1 (rebuilding the SH-4 engine) in progress and no port code yet. It has chosen a reconstructed decompilation with **no recompiled code**, and its only SDK item is tagging CRI and Shinobi strings; nobody there is replacing the libraries. Its findings are real and useful as pointers: a combat script interpreter with a 120-entry opcode table, packed animation rotations, and 148 `GEO` model files. **It states no licence**, so its code and tables are off limits here ([AGENTS.md](../AGENTS.md#clean-room)); we confirm anything it found against the binary ourselves, and credit it where it led us.
- **ZKaiMods**, a modder known for Mortal Kombat Gold skins and a texture replacement tool (MKGE, April 2026, on [Mortal Kombat Secrets](https://www.mksecrets.net/forums/eng/viewtopic.php?t=51449)), [posted a video](https://www.youtube.com/watch?v=kXmmiFPelCc) around 21 November 2026 saying he had started "a recomp" of the game. Its approach was not public in what we could read. Worth a direct message before either project goes far, since a texture-pack format could be shared.
- **Dreamcast recompilers.** sp00nznet/dcrecomp (used for *ChuChu Rocket!*) and bwalsh321/dc-recomp are GPL-2.0 and keep a model of the console's chips under the game; OpenDemolition set them aside for both reasons ([its handoff](https://github.com/CodaLilitari/OpenDemolition/blob/main/docs/handoff.md#the-approach)). Other Dreamcast recomps exist (*Street Fighter Alpha 3*, *Outtrigger*, *Rayman 2*); their licences have not been checked, so treat their code as off limits until someone does.
- Other Mortal Kombat ports: *Mythologies*, *Shaolin Monks*, *Komplete Edition* and the arcade MK1 to UMK3 have recomps; [OpenMKSF](https://github.com/CodaLilitari/OpenMKSF) is ours for *Special Forces*. None that we found covers MK4's engine.

## Which disc

Gold was released twice in North America: the first pressing on a gold-tinted disc, then a re-release on a red-tinted one about a month later that fixed bugs ([Wikipedia](https://en.wikipedia.org/wiki/Mortal_Kombat_Gold), [Giant Bomb](https://www.giantbomb.com/mortal-kombat-gold/61-4652/)). There was also a European release.

**Decided, 16 December 2026: Andrei's disc, US V1.006, first.** Phase 0 found it to be `T-9701N` version 1.006, dated 9 September 1999, the launch day itself. Its files match Redump's `(USA) (Rev 1)` byte for byte, so it is likely the red re-release ([disc notes](disc-notes.md#which-pressing-likely-the-bug-fixed-one)). The red re-release, the PAL release and the [late PAL prototype that Hidden Palace preserves](https://hiddenpalace.org/Mortal_Kombat_Gold_(Aug_28,_1999_prototype)) can follow as variants, named by release the way OpenDemolition names everything.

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

## Phase 0: know the disc

Andrei's image is a CHD, `Mortal Kombat Gold (USA).chd` (596,038,019 bytes), in `E:\OpenMKGold-work` on his PC. Everything here is katana-recomp's tooling; nothing new is needed to start.

- Identify and hash the image and `1ST_READ.BIN`: product number, version, IP.BIN date, volume name (`tools/dcdisc.py identify`). Record them in `data/`.
- The file list with LBAs and sizes, and any archives (the `GEO` files above are a start).
- **The library survey, which decides how much carries over from Demolition.** Which Shinobi version, which graphics library (Kamui, Kamui2 or Ninja; a 1999 launch title may differ from Demolition's 2000 Kamui2), which CRI versions (ADX, Sofdec, AFS), and whether the code is loaded in pieces after boot. Demolition's signature sets are for Shinobi 1.68, Kamui2, ADX/ADXF 5.55 and Sofdec 1.31; any other version gets its own set in katana-recomp.
- The first boundary: which library functions game code calls, and any game code that touches hardware registers itself (`tools/sh4scan.py`, `tools/strxref.py`, `tools/hwscan.py`, `tools/boundary.py`).
- A curiosity, not a goal: whether anything of the cut fighter Belokk survives on the disc. Nothing is known either way.

## Phase 1: the code

- Recompile `1ST_READ.BIN` with katana-recomp and build it headless with every library entry a logged stub, then run it to its first device wait.
- Find any code loaded after boot (overlays or modules) and recompile it too, called while it is the one in memory, as OpenMKSF does for its overlays.
- Start the symbol map under `symbols/`, in the format OpenOutwars and OpenDemolition use, with names from MK4 PC marked as such.

## Phase 2: the baseline

- On katana-recomp's device models, headless: logos, title, attract mode, character select, a fight to its end. Then in a window through katana-recomp's play front end, with sound, controls and saves.
- Scripted runs pinned as references (frames, RAM at safe points, library calls), the same on Windows and Linux, as OpenDemolition's 21 cases are. A fighting game needs at least: a full arcade ladder on a script, every arena loaded, a fatality, a weapon pickup, and two players.

## Phase 3: replacements

Each library family replaced natively and checked against the baseline, in katana-recomp's order. Where Gold uses the same library versions as Demolition, the replacement should work with little more than a signature match; that is the toolkit's real test. Where it does not, the new version goes into katana-recomp for every game after this one.

## Phase 4: goals

**Andrei's goals, set on 16 December 2026**, as for OpenDemolition:

- **SDL3** for the window, input and sound, through katana-recomp's play front end, which already uses it.
- **Modern netcode for online play.** Rollback is what fighting games need most, and katana-recomp already has it: lockstep and rollback over UDP, with whole-machine fingerprints compared as the game runs. Gold is a two-player game, so it fits the existing model directly. Still to do there: a relay for players behind NAT, and a lobby.
- **Higher resolutions, and widescreen** where the camera allows it without showing what the arenas were never built to show.
- **Custom textures**: dump the game's textures and replace them by hash, at any size, with katana-recomp's tools. ZKaiMods' texture work is a possible collaboration.
- **Mouse and keyboard**, with rebinding, alongside any gamepad or arcade stick.
- Save states and shorter loads, both free from katana-recomp.

## Releases

As for OpenDemolition: players bring their own disc image, but a built program still carries the game's recompiled code, so the image requirement covers the data and not that code. Publishing builds is Andrei's decision, and nothing is published until he makes it.
