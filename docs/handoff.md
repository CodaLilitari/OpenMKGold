# OpenMKGold handoff, December 2026

Andrei started OpenMKGold on 16 December 2026. Read [AGENTS.md](../AGENTS.md) before contributing, and [Direction](../AGENTS.md#direction-a-port-not-an-emulation) before anything else. The plan is in [game-plan.md](game-plan.md).

## Why this project

Andrei asked whether anyone had already made a "true" recomp of Mortal Kombat Gold, meaning the same thing he asked of OpenDemolition and OpenMKSF: the game's own code recompiled and the console's libraries replaced natively, not "a glorified emulation". Nobody had. The nearest project has chosen a reconstructed decompilation with no recompiled code and no library replacement, and a modder's announced "recomp" has no public details yet ([prior art](game-plan.md#prior-art)). Andrei asked for the same setup as his other two ports, starting with just the repository, the game plan and this handoff.

## The approach

- **Recompile Eurocom's game code, replace the Katana SDK and CRI libraries natively**, with katana-recomp's device models as the reference and not the product ([game plan](game-plan.md#the-direction)).
- **Two repositories, as OpenDemolition has.** [katana-recomp](https://github.com/CodaLilitari/katana-recomp) holds everything generic and is a submodule here (`.gitmodules` uses `../katana-recomp.git`, pinned at `74b664a`, the commit OpenDemolition uses today). This repository holds what is Gold's own.
- **Licence:** the OpenOutwars arrangement, as for OpenDemolition and OpenMKSF: Apache-2.0 plus the AI Attribution Addendum, with the AI collaborators credited in `NOTICE`.
- **MK4 PC as a reference.** Same engine, same studio's Windows port. Studied, never copied in ([game plan](game-plan.md#mk4-pc-as-a-reference)).

## Where things stand

- **The repository**: README, rules, licence, `.gitignore` (Dreamcast file types, plus MK4 PC's installer and executables), the submodule, the [game plan](game-plan.md) and this note. No tools, data or code of Gold's own yet.
- **The disc image is on Andrei's PC but not yet read**: `E:\OpenMKGold-work\Mortal Kombat Gold (USA).chd`, 596,038,019 bytes (16 December). Nothing about Gold's executable, library versions or file layout is known here beyond what other projects published, and none of that has been checked.
- **MK4 PC:** Andrei has the 1998 PC CD and GOG's release (bought 16 December), both in `E:\OpenMK4-work`, for [OpenMK4](https://github.com/CodaLilitari/OpenMK4), our own reimplementation of the PC game, started the same day. Its handoff lists them. Nothing from either is in any repository.

## Open questions for Andrei

1. **The release.** Proposed: the US red re-release. Phase 0's hashes will say which pressing the CHD in `E:\OpenMKGold-work` is; if it is the gold first pressing, decide whether to start with it or find the re-release.
2. **Goals: set.** Andrei set them on 16 December 2026: SDL3, modern netcode for online play, higher resolutions and widescreen, custom textures, mouse and keyboard ([game plan](game-plan.md#phase-4-goals)).
3. **ZKaiMods.** Whether to send him a direct message about his announced recomp and his texture work (Andrei prefers a direct message to an unsolicited GitHub issue).

## Next, in order

Steps 1 and 2, and the wrapper below, are handed to Muse Code in [handoff-muse-2026-12-16.md](handoff-muse-2026-12-16.md).

1. **Phase 0 on the disc** ([game plan](game-plan.md#phase-0-know-the-disc)), all with katana-recomp's tools, outputs outside the checkout:
   ```sh
   python -B katana-recomp/tools/dcdisc.py identify "../dc-work/Mortal Kombat Gold (USA).chd"
   python -B katana-recomp/tools/dcdisc.py extract "../dc-work/Mortal Kombat Gold (USA).chd" ../dc-work/boot /1ST_READ.BIN
   python -B katana-recomp/tools/sh4scan.py ../dc-work/boot/1ST_READ.BIN --json ../dc-work/functions.json
   python -B katana-recomp/tools/strxref.py ../dc-work/boot/1ST_READ.BIN --names ../dc-work/names.csv
   python -B katana-recomp/tools/hwscan.py ../dc-work/boot/1ST_READ.BIN --names ../dc-work/names.csv --tsv ../dc-work/hardware.tsv
   ```
   Then `data/known-files.json` with the hashes, `docs/disc-notes.md`, and a game-specific `tools/mkg_disc.py identify` wrapper like OpenDemolition's `tools/swd_disc.py`.
2. **The library survey.** Which Shinobi, graphics library (Kamui, Kamui2 or Ninja) and CRI versions Gold links. This decides whether katana-recomp's Demolition signature sets match or new ones are needed, and so how fast the rest goes.
3. **MK4 PC, side by side.** Use the reference executable OpenMK4 chooses, and mk4decomp's names for it, to name what Gold shares with the PC game. Credit mk4decomp in `NOTICE` when its names are used.
4. **Phase 1**: recompile, build headless with logged library stubs, run to the first device wait.

## Publishing

Published on 16 December 2026: [CodaLilitari/OpenMKGold](https://github.com/CodaLilitari/OpenMKGold), public. Red created the repository through Andrei's browser and pushed from the cloud workspace; a fresh `git clone --recurse-submodules` brings in katana-recomp at `74b664a`. No GitLab mirror yet; add one as OpenDemolition and katana-recomp have, if wanted.

## Setting up

- Clone with `--recurse-submodules`, or run `git submodule update --init`, to get `katana-recomp/`.
- Keep the disc image, MK4 PC and everything extracted from them outside the checkout.
- `python -B -m unittest discover katana-recomp/tests` and `python -B katana-recomp/tools/test_runtime.py` check the toolkit without a disc.
