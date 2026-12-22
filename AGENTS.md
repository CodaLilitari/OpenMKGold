# Working on OpenMKGold

These rules apply to human contributors and AI agents alike.

Where the work stands and what to pick up next: [docs/handoff.md](docs/handoff.md). The plan: [docs/game-plan.md](docs/game-plan.md).

## Direction: a port, not an emulation

Andrei set this for OpenDemolition ("not a glorified emulation") and asked for OpenMKGold to follow the same path. OpenMKGold replaces the Katana SDK and CRI libraries with native code at the functions the game calls. The first build to boot will run those libraries recompiled over katana-recomp's models of the Dreamcast's devices. That build is the baseline and the reference to check native code against. It is not the product, and work that makes the device models more faithful is off the path unless a fault in the baseline stops it serving as a reference. The rules are katana-recomp's ([its AGENTS.md](https://github.com/CodaLilitari/katana-recomp/blob/main/AGENTS.md)).

Register-level handling belongs in the product only where the game's own code bypasses the libraries, one documented case at a time, with the game function named in the commit.

## Generic or game-specific

Andrei decided on 16 December 2026 that work for Gold may change katana-recomp directly, as long as katana-recomp's own tests and OpenDemolition's pinned reference cases still pass.

Anything every Katana game can use goes to [katana-recomp](https://github.com/CodaLilitari/katana-recomp), a submodule here: the recompiler, the runtime, the baseline's device models, the library replacements and the generic tools. Its own rules are in `katana-recomp/AGENTS.md`. This repository keeps what is Mortal Kombat Gold's own: hashes, notes, config, symbol names, patches and feature glue. Change the toolkit in its own repository, then update the submodule here.

## Never commit game files

No retail game data: no disc images, no files extracted from the disc (executables, models, textures, sound banks, movies, streams, drivers), no CDDA audio, and nothing converted from them (a texture saved as a PNG is still the texture). **Recompiler output is derived from the game's code: generate it locally under `generated/` and never commit it.**

The same goes for **MK4 PC** and the **MK4 arcade ROMs**, which this project uses as references: no installer, no executable, no ROM images, no data files, and nothing converted from them, program listings included. The one exception is the comparison clip in the README, which shows the arcade game running. Andrei chose to include it on 21 December 2026. Findings from them (addresses, formats, behaviour, names) go in `docs/` like any other evidence.

Screenshots of our build running are documentation, not game data, and are welcome; keep them in `docs/screenshots/` with a note of how each was made. Code, documentation, hashes, addresses, sizes and short identifying strings are fine. `.gitignore` blocks the common extensions, but check what you stage anyway.

## Clean room

The project is Apache-2.0 with an attribution addendum.

- **No GPL code.** Do not copy, translate or closely paraphrase code from Flycast, Reicast, redream, lxdream, nullDC, sp00nznet/dcrecomp or bwalsh321/dc-recomp (the last two are GPL-2.0 Dreamcast recompilers).
- **No code from unlicensed projects.** [MaryNCRT/MORTAL-KOMBAT-GOLD-DECOMPILED](https://github.com/MaryNCRT/MORTAL-KOMBAT-GOLD-DECOMPILED) states no licence, so its code and data tables are not ours to use. Its published findings can tell us where to look; confirm every one against the binary before writing it down here, and credit it when it led us somewhere.
- **No SDK code.** Nothing from Sega's Katana kits or CRI's middleware, decompiled library code included.
- Work from hardware documentation, the game binary itself and MK4 PC, and cite what you used in `docs/`. Permissively licensed code (BSD, MIT, zlib, public domain) can be vendored with its licence kept intact.

## Addresses

Settled on 16 December 2026: Andrei chose the US V1.006 disc (`T-9701N`, IP.BIN date 19990909) as the project's first release ([disc notes](docs/disc-notes.md)).

- Plain addresses are SH-4 virtual addresses in that release's `1ST_READ.BIN` (SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`, loaded at `0x8C010000`). Name the hash the first time a document uses them.
- Addresses in any other release get its version as a prefix (`v1.xxx:0x8C010000`), once we have one.
- Addresses inside other files get the file as a prefix (`FILE.EXT+0x1234`, a file offset) until we know how and where the file is loaded.
- Addresses in MK4 PC are always prefixed with the file and marked as PC: `MK4.EXE 0x00401000 (PC)`. Never leave a PC address bare.
- Addresses in the MK4 arcade program are word addresses and are always marked as arcade: `0x1D5EE (arcade)`, or in a table column that says so. The version is in [arcade effects](docs/arcade-effects.md#where-they-come-from).
- Disc positions are LBAs of the V1.006 GD-ROM.

## Evidence

Every claim in `docs/` should point at something checkable: an address, a string, a hash, a file, or a source link. Mark guesses as guesses. When something turns out wrong, correct the doc rather than adding a contradicting note.

## Code

- Python tools target Python 3.10+ and prefer the standard library; name any extra dependency at the top of the script.
- Tools that read game files must be read-only.
- Game-specific code (config, patches, feature glue) is C11, built against katana-recomp.

## Changelog

Add what a player would notice to [CHANGELOG.md](CHANGELOG.md) under **Unreleased**, in plain words. A release moves that section under its version number.

## Credits

Add yourself to the Credits section of `README.md` when you contribute. AI collaborators also go in `NOTICE`, whose credits the license addendum protects (`LICENSE-ADDENDUM.md`).
