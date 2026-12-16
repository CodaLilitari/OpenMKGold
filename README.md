# OpenMKGold

OpenMKGold is a native PC port in the making of **Mortal Kombat Gold** (Eurocom and Midway, 1999) for the Sega Dreamcast. You will build it locally from your own disc image. [katana-recomp](https://github.com/CodaLilitari/katana-recomp) will translate the game's SH-4 code into C ahead of time and replace Sega's and CRI's libraries with native code.

**A port, not an emulator.** The game's own code is recompiled. Calls into the Dreamcast's libraries (graphics, files, input, sound, saves, movies) land in native code. No BIOS, and no model of the console's chips in the product. Andrei set this direction for [OpenDemolition](https://github.com/CodaLilitari/OpenDemolition) and [OpenMKSF](https://github.com/CodaLilitari/OpenMKSF), and this project follows it.

**Can I play it yet?** No. This is day one (16 December 2026): the repository, the [game plan](docs/game-plan.md) and the [handoff](docs/handoff.md) exist, and nothing has been read from a disc yet. As far as we found, nobody has made a true recomp of this game. The closest project is a reverse-engineering effort that has chosen a reconstructed decompilation and no recompiled code ([prior art](docs/game-plan.md#prior-art)).

[Game plan](docs/game-plan.md) · [Developer handoff](docs/handoff.md) · [Rules for contributors](AGENTS.md)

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

The toolkit comes in as the `katana-recomp` submodule. There are no game-specific tools yet; the [handoff](docs/handoff.md) says what comes first.

## Credits

- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): game plan, prior-art survey, repository setup and documentation

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. Dreamcast is a trademark of Sega. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway, Eurocom or Sega, and it contains no game data.
