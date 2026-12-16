# OpenMKGold

OpenMKGold is a native PC port in the making of **Mortal Kombat Gold** (Eurocom and Midway, 1999) for the Sega Dreamcast. You will build it locally from your own disc image. [katana-recomp](https://github.com/CodaLilitari/katana-recomp) will translate the game's SH-4 code into C ahead of time and replace Sega's and CRI's libraries with native code.

**A port, not an emulator.** The game's own code is recompiled. Calls into the Dreamcast's libraries (graphics, files, input, sound, saves, movies) land in native code. No BIOS, and no model of the console's chips in the product. Andrei set this direction for [OpenDemolition](https://github.com/CodaLilitari/OpenDemolition) and [OpenMKSF](https://github.com/CodaLilitari/OpenMKSF), and this project follows it.

**Can I play it yet?** Almost — the baseline runs in a window with full audio, built locally from your own disc. Phase 0 (know the disc) is done (16 December 2026): Andrei's US CHD is identified as V1.006 (`T-9701N`, 19990909) with all 375 files hashed, and `1ST_READ.BIN` surveyed in [disc notes](docs/disc-notes.md) — check your own image with `python tools/mkg_disc.py identify <image.chd>`. Phases 1 and 2 landed the same day: 8,019 functions recompiled; the game **boots through the logos to the title and attract** ([title](docs/screenshots/title.png), [attract](docs/screenshots/attract.png)), runs **scripted arcade and two-player fights** headless ([arcade](docs/screenshots/arcade-fight.png), [versus](docs/screenshots/versus.png)) pinned as repeatable reference cases (`tools/check_startup.py`, identical on both `tracks/` and direct `.chd`), and **plays in katana-recomp's SDL3/OpenGL window** on Linux and Windows ([play title](docs/screenshots/play-title.png)), including texture dumping. **All three audio layers now work with zero runtime warnings** ([sound notes](docs/sound.md)): `MANATEE.DRV` (1999.03.18) stereo PCM16 movie soundtracks, `AUDIO64.DRV` v1.80c.2 ADPCM gameplay SFX & voice IRQs, and all 50 Red Book CD-DA music tracks directly from the CHD. Phase 3 groundwork is underway: the exact game-code boundary (`0x8C05D6A0`–`0x8C16E76C`) is mapped and profiled ([library boundary](docs/library-boundary.md), confirming **Kamui 1.10.0.1** is the live renderer and `gdFs` is a 10-function files-first replacement target) and initial shared Eurocom symbols are seeded from [OpenMK4](https://github.com/CodaLilitari/OpenMK4) (`symbols/mkg_us_v1.006.csv`). Andrei chose this disc as the first release; its files match Redump's `(USA) (Rev 1)` byte for byte, so it is likely the red bug-fix release (see disc notes). As far as we found, nobody has made a true recomp of this game ([prior art](docs/game-plan.md#prior-art)).

[Game plan](docs/game-plan.md) · [Developer handoff](docs/handoff.md) · [Disc notes](docs/disc-notes.md) · [Sound](docs/sound.md) · [Library boundary](docs/library-boundary.md) · [Rules for contributors](AGENTS.md)

## Screenshots

| Title (SDL3 / OpenGL window) | Sofdec intro FMV (Shinnok & Quan Chi) |
| :---: | :---: |
| ![Mortal Kombat Gold title screen in katana-recomp's SDL3/OpenGL window](docs/screenshots/play-title.png) | ![Sofdec intro FMV showing Shinnok and Quan Chi](docs/screenshots/attract.png) |
| **Arcade fight (Cyrax vs Tanya)** | **2P Versus fight (Cyrax vs Baraka)** |
| ![Scripted Arcade fight: Cyrax vs Tanya in the snowy arena](docs/screenshots/arcade-fight.png) | ![Scripted 2P Versus fight: Cyrax vs Baraka in the church arena](docs/screenshots/versus.png) |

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

The toolkit comes in as the `katana-recomp` submodule. Game-specific tools so far:
- `python tools/mkg_disc.py identify <image.chd>` (also `ls` / `hashes`): read-only disc identification and SHA-256 verification.
- `python tools/check_startup.py <runner> <1ST_READ.BIN> <tracks-or-chd> --suite all`: deterministic headless verification of `logos`, `title`, `arcade`, `versus` and `nodisc`.

See the [handoff](docs/handoff.md) and [Phase 3 handoff](docs/handoff-2026-12-16-phase3.md) for what comes next.

## Credits

- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): game plan, prior-art survey, repository setup and documentation
- **Muse Code** (muse-wonder-full-1.0, by Meta): Phase 0 disc survey (identification and file hashes, library survey, [disc notes](docs/disc-notes.md), `tools/mkg_disc.py`); Phases 1–2 baseline — headless boot, AUDIO64 v1.80c.2 driver model and menu-dispatch analysis in katana-recomp, scripted fights, `tools/check_startup.py` reference cases, window builds and screenshots
- **Vespera** (Antigravity, Google DeepMind): full three-layer baseline audio (`AUDIO64.DRV` v1.80c.2 reload/direct-send/CD-DA `0x3E`, `MANATEE.DRV` 1999.03.18 PCM streaming & verified sample-indexed voice structs, CD-DA `-1` repeat, GD-ROM `CMD_GETVER` 40 and AICA DSP MPRO zero-init in `katana-recomp` `4c2c799`), audio-synced reference cases and [sound notes](docs/sound.md), exact Phase 3 [library boundary](docs/library-boundary.md) static + runtime profile (`0x8C05D6A0`–`0x8C16E76C`), and initial symbol map (`symbols/mkg_us_v1.006.csv`) cross-named with OpenMK4 / `mk4decomp`

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. Dreamcast is a trademark of Sega. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway, Eurocom or Sega, and it contains no game data.
