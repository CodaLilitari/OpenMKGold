# OpenMKGold

OpenMKGold is a native PC port in the making of **Mortal Kombat Gold** (Eurocom and Midway, 1999) for the Sega Dreamcast. You will build it locally from your own disc image. [katana-recomp](https://github.com/CodaLilitari/katana-recomp) will translate the game's SH-4 code into C ahead of time and replace Sega's and CRI's libraries with native code.

**A port, not an emulator.** The game's own code is recompiled. Calls into the Dreamcast's libraries (graphics, files, input, sound, saves, movies) land in native code. No BIOS, and no model of the console's chips in the product. Andrei set this direction for [OpenDemolition](https://github.com/CodaLilitari/OpenDemolition) and [OpenMKSF](https://github.com/CodaLilitari/OpenMKSF), and this project follows it.

**Can I play it yet?** Almost — the baseline runs in a window, built locally from your own disc. Phase 0 (know the disc) is done (16 December 2026): Andrei's US CHD is identified as V1.006 (`T-9701N`, 19990909) with all 375 files hashed, and `1ST_READ.BIN` surveyed in [disc notes](docs/disc-notes.md) — check your own image with `python tools/mkg_disc.py identify <image.chd>`. Headline findings: no library version matches OpenDemolition's (Shinobi 1.43, original Kamui 1.10 plus Ninja 01000086, ADXF 5.52, Sofdec 1.28). That matters for the native library replacements later, not for the baseline, which runs the libraries recompiled over katana-recomp's device models. Phases 1 and 2 landed the same day (milestones M1–M5, progress log in the [Phase 1 handoff](docs/handoff-muse-2026-12-16-phase1.md#progress-log-claude-code-16-december-2026)): 8,019 functions recompiled; the game **boots through the logos to the title and attract** ([title](docs/screenshots/title.png), [attract](docs/screenshots/attract.png)), runs **scripted arcade and two-player fights** headless ([arcade](docs/screenshots/arcade-fight.png), [versus](docs/screenshots/versus.png)) pinned as repeatable reference cases (`tools/check_startup.py`, Windows clang and WSL gcc agreeing bit for bit), and **plays in katana-recomp's SDL3/OpenGL window** on Linux and Windows ([play title](docs/screenshots/play-title.png)), including texture dumping for the future custom-texture work. Sound starts from the AUDIO64 v1.80c.2 driver model; the movie/fight audio start path is still unmodelled. Andrei chose this disc as the first release; its files match Redump's `(USA) (Rev 1)` byte for byte, so it is likely the red bug-fix release (see disc notes). As far as we found, nobody has made a true recomp of this game ([prior art](docs/game-plan.md#prior-art)).

[Game plan](docs/game-plan.md) · [Developer handoff](docs/handoff.md) · [Disc notes](docs/disc-notes.md) · [Rules for contributors](AGENTS.md)

## Why this game, and why it should go quickly

- **It was never released again.** Mortal Kombat Gold is MK4 with six returning fighters, new arenas and a weapon selection system, and it has only ever been on the Dreamcast.
- **The toolkit already exists.** katana-recomp brought *Star Wars: Demolition* from disc to a playable window with sound, saves, two-player split screen and online play with rollback. A second Katana game is the test of how much of that carries over.
- **There is a reference on the PC.** Gold runs on MK4's engine, and Eurocom also made MK4's Windows port. That port has a complete matching decompilation, [mk4decomp](https://github.com/nathan-casabieille/mk4decomp), and our own reimplementation of it, [OpenMK4](https://github.com/CodaLilitari/OpenMK4), started the same day ([game plan](docs/game-plan.md#mk4-pc-as-a-reference)).

## Goals

- A native build for Windows and Linux (macOS later), made from your own disc image, on **SDL3**.
- **Online play** with modern netcode: rollback, as katana-recomp already does for OpenDemolition.
- **Higher resolutions** and, where the camera allows it, **widescreen**.
- **Custom textures**: dump the game's textures and replace them by hash.
- **Mouse and keyboard** with rebinding, as well as gamepads and arcade sticks.

## No game data in this repository

No disc images, no files from the disc, nothing converted from them, no recompiled code, and nothing from MK4 PC either. Hashes, addresses, sizes and short identifying strings are fine. Screenshots of the port running will be welcome once there is something to show. Details in [AGENTS.md](AGENTS.md).

## Getting the code

```sh
git clone --recurse-submodules https://github.com/CodaLilitari/OpenMKGold.git
```

The toolkit comes in as the `katana-recomp` submodule. The one game-specific tool so far is the read-only disc checker: `python tools/mkg_disc.py identify <image.chd>` (also `ls` / `hashes`); the [handoff](docs/handoff.md) says what comes next.

## Credits

- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): game plan, prior-art survey, repository setup and documentation
- **Muse Code** (muse-wonder-full-1.0, by Meta): Phase 0 disc survey (identification and file hashes, library survey, [disc notes](docs/disc-notes.md), `tools/mkg_disc.py`); Phases 1–2 baseline — headless boot, AUDIO64 v1.80c.2 driver model and menu-dispatch analysis in katana-recomp, scripted fights, `tools/check_startup.py` reference cases, window builds and screenshots

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. Dreamcast is a trademark of Sega. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway, Eurocom or Sega, and it contains no game data.
