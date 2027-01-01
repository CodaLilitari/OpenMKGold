# Changelog

What changed for players, newest first. Downloads and full notes are on the [releases page](https://github.com/CodaLilitari/OpenMKGold/releases).

## v1.4.1

1 January 2027 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.4.1)

- Uppercuts from Drowned Line to Cinder Row now have a distinct ceiling crash. The station music fades on the punch, the deck breaks on contact and you hear rubble land before the fighter does. The other fighter follows through the hatch as the rooftop theme starts. Both Enhanced modes use sounds from your Gold disc, with or without the HD pack.
- For [online play](docs/online.md), update both copies to v1.4.1. The new sounds change the order in which the game uses its audio channels, so older builds cannot join.

## v1.4.0

30 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.4.0)

- Added [Drowned Line and Cinder Row](docs/arenas.md#from-drowned-line-to-cinder-row) to Enhanced Versus and Practice. Land an uppercut at the station to send your opponent through the ceiling, then follow them onto the roof. Both stages work online.
- Fixed the red landing mark left by Cyrax and other cyborgs when oil is selected. Human fighters still bleed red and disabling blood removes the mark.
- [Build Art and Sound](docs/hd-packs.md) now prepares 52 texture sheets at 4× and 113 at 2×, with all 812 recordings at 48 kHz. The installer uses your US V1.006 disc. Allow 350 MB for the new packs.
- Both Enhanced modes have [30 extra costumes](docs/prototype-costumes.md), including lime Cyrax, MK4 Kitana and looks based on early PlayStation MK4 designs. Your Gold disc supplies all the models and textures. Pick them with Start + Low Punch after the retail outfits and before Meat.
- The roster and arcade ladder now show all 34 retail alternates and 30 new outfits. In a shared tile, P1 and P2 can preview different looks. Online players need the same build. Classic keeps the original selections.
- [Versus cards](docs/prototype-costumes.md#how-the-portraits-work) now recolor Gold’s original poses for palette swaps, including red Quan Chi, yellow Kung Lao and lime Cyrax. Goro and Noob Saibot have their own cards. The first Sonya and Liu Kang outfits now match their fight models.
- Holding Low Punch to confirm a fifth-row fighter no longer enters an accidental Kombat Kode. Release and press again on the versus screen to enter a code.

## v1.3.1

29 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.3.1)

- **2 on 2 works in the native modes.** Play Native Enhanced Port and Play Native Classic Port stopped with an error as soon as the first partner stepped in. This was so in v1.2.0, v1.2.1 and v1.3.0. The two Recomp modes were never affected.
- Nothing else has changed since v1.3.0. For online play, update both computers.

## v1.3.0

29 December 2026 · [Download](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.3.0) · [See the intro comparison](docs/screenshots/comparison/README.md#hd-cinematics)

- **[HD Cinematics](docs/cinematics.md)** adds an optional 3× movie build to One-Time Disc Setup. Compare the intro against the disc while it plays, then build or resume all 46 videos. Choose Portable or RTX Hybrid independently of the active playback setting. The original image supplies the sound.
- Both Native modes and both Recomp modes can read the same private movies. Missing or damaged movies fall back to the disc. The updater preserves completed files and the selected playback setting.
- **Build Art and Sound** is the new name for **Extract and Build HD Packs**. Those two offline packs still need only the supplied player and your disc. Movie processing is separate. **Get FFmpeg** asks before downloading anything.

## v1.2.1

- **[Native online play](docs/online.md)** now uses the same sine and cosine calculations on Windows, Linux and macOS. This removes a source of rounding differences in the camera and flying debris during finishers. Update both computers and choose the same Enhanced mode.
- **[Choosing a version](docs/play.md#choose-how-to-play)** is clearer in the setup guide and the quick start included with each download. The true native C port runs immediately. Recomp builds a separate player locally from the program on your disc.

## v1.2.0

### Start playing

- **[One-Time Disc Setup](docs/play.md)** now ships with a native C player. Choose your US V1.006 image and click **Play Native Enhanced Port**. **Play Native Classic Port** keeps the original menus and roster. Neither native mode requires a local build.
- **Four Play buttons.** **Play Enhanced Recomp** and **Play Original Recomp** still build separate players from your disc on first use. Windows Full includes the compiler. OpenMKGold starts your last successful choice. Open **OpenMKGold-Setup** to switch.
- **[Updates](docs/updates.md)** can check on request or once a day if enabled. You approve the installation in a separate folder. VMU cards and controls carry over. Keep quick states with their original release and mode.

### Picture and sound

- **[Build HD Packs](docs/hd-packs.md)** checks your original files and makes 164 double-size texture sheets and 812 recordings at 48 kHz offline. Select either pack or both. An update rebuilds enabled packs from the disc.
- **[Refined picture](docs/screenshots/comparison/README.md#original-vs-refined-picture)** smooths lettering, effects and movies during play. Native playback also improves color detail. No extra movie files are needed.
- **[HD Sound](docs/sound.md)** reconstructs low-rate voices and effects and plays the stereo mix at 48 kHz. The menu sound fades as fighter sounds load, even with HD Sound off. Recomp logs show the number of recordings loaded and clips reconstructed when you quit normally.
- [Compare Classic and Enhanced](docs/screenshots/comparison/README.md) in six scenes. Four additional comparisons show the same frames with Original, Refined and HD Pack picture settings.

### Fighters and online play

- Both players can flip the same portrait together. All [57 original outfits](docs/costumes.md) are selectable. Different outfits stay selected in a mirror match, including Raiden’s third.
- Cyborg Smoke cycles through charcoal, dark purple, silver, violet and Meat. Matching picks give P2 the other shade of gray or purple. Cyber Sub-Zero has an ice blue option and Human Smoke has silver gloves and leggings.
- Raiden’s second fatality now hides the defeated fighter correctly in native play.
- [Online matches](docs/online.md) require matching versions and the same Enhanced mode. Fixes to fog depth and rotation keep native Windows and Linux players in sync as the camera turns. Each player chooses their own picture and sound settings.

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
