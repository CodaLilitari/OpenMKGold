# Updating OpenMKGold

**[Download the latest release](https://github.com/CodaLilitari/OpenMKGold/releases/latest)** · [Choose your package and set up the game](play.md#one-time-setup)

Use the **top-level launcher** in your unpacked release for updates. It can check for new versions starting with v1.1.0. Automatic checks are off by default and you approve each download. The player inside `game/`, the Python desktop launcher and MCP sessions do not run the updater.

## Matching versions for online play

Released v1.1.7 and v1.1.8 players can play each other. The [new costumes](costumes.md) and [C port](port.md#online-play) are in development. To test them online, both players need the same development build with **Online & Extra Fighters** enabled. When the first release with these changes arrives, update both machines before hosting.

## Moving to v1.1.8

**Windows users who want the bundled compiler** should [download the Full ZIP](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-windows-x64-full.zip) and [install it in a fresh folder](#coming-from-v100). Updaters from v1.1.0 through v1.1.3 look for the smaller Windows package, which still requires a local x64 MinGW-w64 GCC installation.

From v1.1.4 onward the updater keeps your current choice. Full downloads Full, and Smaller downloads Smaller. Keep `WINDOWS_FULL.txt` with the full installation. To switch packages, follow the manual steps below. Both include Python. **Browse for Python** changes the interpreter for the current setup session only.

For a regular upgrade, [check for updates](#check-for-updates) from your current launcher. If setup never finished, use the manual steps instead.

**On Linux, versions up to v1.1.7 may not open at all**, so they cannot update themselves. [Install v1.1.8 by hand](#coming-from-v100). It runs on Ubuntu 22.04 and newer.

Use v1.1.7 or v1.1.8 on **both PCs** before playing online, so both players see the [arcade effects](arcade-effects.md). If either of you has v1.1.5 or older, you also need to update for the [roster and stage rules](online.md#extra-fighters). Since v1.1.6, the updater also copies your optional [Skull import](arenas.md#import-the-skull-from-mk4-pc). When installing manually, import it again from your own MK4 PC copy. Keep quick states with the player that created them. [Rollback data](online.md#rollback-in-v112) changed in v1.1.2. Standard VMU saves still work. If you once saved Gold's settings with **Jump Pack** off, loading them turns the arcade effects off, because [their switch took its place](arcade-effects.md#turning-them-off).

## Coming from v1.0.0

The v1.0.0 launcher predates update checks. You can also use these steps to install a new version manually.

1. [Download your platform package](https://github.com/CodaLilitari/OpenMKGold/releases/latest) and unpack it into a **new, writable folder outside Git**. Keep the old installation. Unpacking over it can leave the old player in use.
2. Open the new folder's launcher and [complete one-time setup](play.md#one-time-setup) with your US V1.006 CHD or GDI image. Windows Full includes both setup tools. For the other packages, check [the prerequisites](play.md#choose-your-package).
3. Close both games and back up both `game/saves` folders. To carry over progress, copy your old VMU files, such as `A1.bin`, into the new `game/saves` folder.
4. Open the new launcher and check your progress. Review custom controls and paths before copying settings. Quick states can depend on the build that created them.

## Check for updates

In the setup window, select **Auto Update Checks** with the mouse or keyboard to turn it on or off. The launcher saves this preference immediately. If you reopened setup just to change this setting, close the window without starting another build.

[![Setup with Auto Update Checks set to On and confirmation required before installing](screenshots/setup-updates.png)](screenshots/setup-updates.png)

**On (ask before installing)** means the launcher checks for a new version and asks before downloading it. Leave this off to check manually. Choosing **Extract Assets & Complete One-Time Setup** starts another build and [replaces the standard settings files](play.md#reopen-the-setup-window).

To reopen setup or check once, run the appropriate command from the unpacked folder.

| Action | Windows PowerShell | Linux or macOS |
| --- | --- | --- |
| Open setup | `.\OpenMKGold.exe --setup` | `./OpenMKGold --setup` |
| Check once after setup | `.\OpenMKGold.exe --check-updates` | `./OpenMKGold --check-updates` |

With automatic checks enabled, the launcher checks GitHub on startup and waits 24 hours after a successful check before checking again. A manual check bypasses that delay. The checks contact the public GitHub Releases API. Your disc path, settings and saves stay local. If an automatic check fails, the current player still starts.

## Install a newer release

1. Choose **Play current** to skip the update or **Install and play** to download the newer stable package for your platform.
2. Keep the disc image available and allow space for a second installation. Leave the window open while the [updater](../tools/update_gold.py) checks the download size and SHA-256 against GitHub's release metadata. It unpacks the new version beside the old folder and rebuilds the player from your disc.
3. **Use the new folder's launcher for future sessions.** The updater copies the three standard control profiles, `options.txt`, the update preference and VMU files in `game/saves/*.bin`. Quick states, custom texture packs and files stored elsewhere stay in their original locations. Check any relative paths in the copied settings.

The two installations now keep separate saves. To go back, open the original folder's launcher. If the target folder already exists, the updater leaves it alone. Check that folder before trying again. If compilation fails, look for `game/last-update-build.log` in the old installation. The log may contain local paths.
