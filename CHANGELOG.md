# Changelog

What changed for players, newest first. Downloads and full notes are on the [releases page](https://github.com/CodaLilitari/OpenMKGold/releases).

## Unreleased

- **[Build HD Packs](docs/hd-packs.md)** in One-Time Disc Setup. Both Windows packages and the Linux and macOS builds can create 164 double-size texture sheets and 812 sound recordings offline from a verified original disc. Choose each pack separately. Enabled packs rebuild on update.
- **Refined movies** use bounded interpolation at playback. Native also improves chroma reconstruction. No pre-rendered replacements or extra movie storage are needed.

- **[Optional picture and sound settings](docs/play.md#picture-and-sound)** work in all four modes. **Refined** smooths effects and small text and improves scaling. **HD Sound** filters low-rate voices and effects and plays the full stereo mix at 48 kHz. Both start off and work without a download. A private [sound pack](docs/sound.md#local-sound-packs) also unlocks separate **Local Pack** and **Filter Only** choices.
- The last menu sound now fades out cleanly when the fighter sounds load. This fix also works with HD Sound off.
- **Play Native Enhanced Port** is the default. Choose your own US V1.006 image, adjust the display and press that button to start. Both native modes use the included C player. **Play Native Classic Port** keeps the original roster and menus.
- **[See Classic and Enhanced side by side](docs/screenshots/comparison/README.md).** Six matched pairs show the roster, the main menu, Options, Cyrax’s net launcher, cyborg oil and steam in The Prison.
- **Choose an engine in OpenMKGold-Setup.** The other two buttons, **Play Enhanced Recomp** and **Play Original Recomp**, build separate players locally from your disc. Windows Full includes a compiler. The normal launcher remembers your last successful choice. Modes share VMU cards and controls.
- **Optional updates** check once a day on launch or on request. New versions go in a separate folder after you approve them. Updating in a native mode requires no local build. Updating a recomp rebuilds only that choice.
- **Match release and engine for online play.** Both players should choose the same Enhanced button. Keep quick states with their original mode and release. You can bring VMU saves forward from an older installation.
- **Choose either color in a mirror match.** Both players can flip the same portrait together. If you pick the same fighter in different outfits, both choices stick in one-on-one play. This fixes cases like Raiden’s third outfit being replaced by the second.
- **Smoke has two more colors.** Flip through charcoal, dark purple, silver and violet, then Meat. If both players choose the same color, P2 gets the other shade of gray or purple. Either player can also pick Cyber Sub-Zero’s ice blue or Human Smoke’s silver gloves and leggings. See [all 57 retail outfits and the new colors](docs/costumes.md).
- **Native online matches.** Two fixes to fog depth and rotation math keep Windows and Linux players in sync when the camera turns. The [native player](docs/native.md) runs the game from C, including [4,691 game routines](docs/port.md) and the startup and platform services they use.
- **Raiden’s second fatality.** The native scene now hides the defeated fighter using the same object state as the original game.

## v1.1.8

21 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.8)

- **Fixed the Linux download.** Up to v1.1.7 the launcher needed glibc 2.43, so it did not open on Ubuntu 24.04 or any other system with an older one. It now runs on Ubuntu 22.04 and newer, or any Linux with glibc 2.35 or newer.
- **The Linux launcher looks for SDL3 only in its own folder.** Earlier versions also tried `/tmp/sdl3-install`, which another user of the same computer could have filled.
- **The game itself is unchanged.** v1.1.7 and v1.1.8 can play each other online.

## v1.1.7

21 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.7)

- **[Arcade effects](docs/arcade-effects.md), on by default.** Seven effects from the arcade's Mortal Kombat 4 are back in enhanced play: the explosion flash, the organs, the winner blown off his feet, blood on the lens, Raiden's lightning, steam in The Prison and the glitter on Sub-Zero's ice clone. [Watch them beside the arcade](README.md#arcade-effects)
- **Options → Arcade Effects** turns them off and on. Do this if flashing pictures can harm you or someone watching. The row takes the place of Jump Pack, which had nothing to switch in this port.
- **Online**, the effects show when both players have them. Against v1.1.6 you can still play, and they stay off for both.
- **In the log**, the online `features` numbers now add 2 for the arcade effects, next to 1 for The Skull. [How to read them](docs/arenas.md#online-availability)

## v1.1.6

20 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.6)

- **All 25 portraits work online.** Smoke and Cyber Sub-Zero join the fifth row in direct and relay matches, along with purple Smoke, Human Smoke and Meat.
- **[Kombat Zones](docs/arenas.md):** pick the arena with Start + Left or Right, or in Practice. The Ladder and Wind World with red rain or no rain are new choices.
- **[The Skull](docs/arenas.md#import-the-skull-from-mk4-pc)** can be imported from your own MK4 PC copy.
- **[New special moves](docs/local-robots.md#special-moves):** invisibility and a rope harpoon for Smoke, a freeze bomb for Cyber Sub-Zero, a teleport uppercut for both, and an air throw shared by all four cyborgs.
- **[Chest armor opens](docs/local-robots.md#chest-launchers)** for missiles, nets, bombs and harpoons.
- Upgrades of the smaller Windows package use the new package's build tools and keep your Skull import.

## v1.1.5

20 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.5)

- **[Play as Meat](docs/meat.md)** on any portrait, offline and online, by flipping it with Start + Low Punch.
- **Cyborg blood works online.** Player 1 picks oil, red or none for both players in **Options → Blood**.

## v1.1.4

20 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.4)

- **Windows Full ZIP:** Python and a C compiler are included, so setup works offline with nothing else installed. The smaller ZIP stays available, and updates keep your choice.

## v1.1.3

20 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.3)

- **Windows packages include Python.**
- Setup gains **Check Tools**, **Browse for Python** and **Open Setup Log**.

## v1.1.2

19 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.2)

- **Fixed online play stopping at the main menu** with `no rollback checkpoint` when Online & Extra Fighters was on.
- Illustrated guides to hosting and joining a match, in four languages.

## v1.1.1

19 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.1)

- **Options → Blood** offers cyborg oil, cyborg red or no blood in offline play.
- **Smoke's purple costume** uses the normal portrait flip, Start + Low Punch.
- Both of cyborg Smoke's costumes now face the opposite way from Cyrax at character select and on the ladder.

## v1.1.0

19 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.0)

- **New offline fighters:** cyborg Smoke in charcoal and purple, Cyber Sub-Zero, and a [hidden Human Smoke](docs/local-robots.md#human-smoke).
- **Online Kombat** adds lobby chat, room browsing, and direct and relay play.
- New keyboard, gamepad and two-player control profiles.
- Optional update checks, off by default.

## v1.0.0

17 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.0.0)

- First release: one-time setup from your own US V1.006 disc image, online play with rollback, Goro, Noob Saibot and Sektor on the select screen, 16:9 widescreen, anti-aliasing, texture packs and save states.
