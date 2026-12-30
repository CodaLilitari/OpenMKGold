# Updating OpenMKGold

[Latest release](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [One-time disc setup](play.md#one-time-setup) · [Changelog](../CHANGELOG.md)

**Keep your existing folder and back up `game/saves`.** The updater installs the next version in a new folder beside the old one. You can also move your VMUs by hand. No update needs you to send your disc or saves anywhere.

## Check for updates

1. Open **OpenMKGold-Setup.exe** on Windows or **OpenMKGold-Setup** on Linux or macOS. If the installation has no saved disc yet, [complete setup](play.md) first.
2. Press **Check for Updates** for a single check. This works even when automatic checks are off.
3. To have the launcher check on startup, set **Updates** to **On (Ask)**. The preference takes effect immediately. You can close the window without changing your game settings. Switch it off here whenever you like.

![Native setup with Check for Updates and the opt-in enabled](screenshots/setup-updates.png)

This Windows v1.3.0 screenshot comes from the launcher's `--setup-shot` option after disc verification, with the opt-in file present. A new installation defaults to **Off**.

The Windows downloads include an isolated Python runtime. Linux and macOS use Python 3.10 or newer for optional checks. If Python is unavailable, you can still set up and play, or install a newer download manually.

The launcher checks GitHub's [latest stable OpenMKGold release](https://github.com/CodaLilitari/OpenMKGold/releases/latest) at most once every 24 hours on launch, including after a failed automatic check. Closing the check window skips that check. A manual check bypasses the delay. It sends no disc, settings or VMU files. From any **v1.2.x** release or **v1.3.0**, open **OpenMKGold-Setup → Check for Updates** to install **v1.3.1**. The updater ignores older stable versions.

## Install a newer release

1. Select **Later** to skip the offer or **Install and play** to accept it. Automatic checks never authorize an installation on their own.
2. Keep the image in place and leave enough room for both installations. The [updater](../tools/update_gold.py) checks the release tag, platform, download size and SHA-256 digest from GitHub, then prepares the new folder. The new launcher's disc check runs before settings and saves are moved across.
3. After a successful update, use **OpenMKGold in the new folder** for future launches. If you want a shortcut, point it to the new top-level launcher.

| Carried into the new folder | Stays with the previous installation |
| --- | --- |
| Selected disc **path**, last successful Play choice, `options.txt`, the three built-in controls profiles including your changes, update preference | The original image, any separately located GDI tracks, custom paths and extra profile files |
| Regular `*.bin` VMUs under `game/saves` and your optional `game/skull.bin` import | Quick states, manual snapshots, screenshots and custom texture packs |
| Compatible recordings in [`game/sounds-hd`](sound.md#local-sound-packs) and your Picture and HD Sound preferences | Sound pack build logs, nonstandard or linked files and original sound banks |
| Any verified [HD Cinematics](cinematics.md) movies from either recipe and your Playback choice | Incomplete or damaged movies, temporary files, FFmpeg cache, GPU tools and weights |

**Using HD Cinematics?** Allow space in the new installation for a second copy of the movies you built. Updates copy complete movies without running an encoder. A partial set works. Run **Resume Build** in the new folder when you want to finish it. Older updater versions predate this feature. If necessary, follow the [manual copy instructions](cinematics.md#if-something-goes-wrong).

If **Picture → HD Pack** or **HD Sound → Disc Pack** was active, the new Setup verifies your original disc and rebuilds both [HD packs](hd-packs.md). It restores your picture and sound choices independently. Allow **350 MB** in the new folder for the development build or **210 MB** for v1.3.0. When upgrading from v1.3.0, the new files can be in `game/hd-v1` for compatibility with its updater. Setup checks the completion marker and file counts in either layout. With both disabled, you can rebuild later in Setup.

**Your last Play choice carries over.** Both versions remain available in **OpenMKGold-Setup**. The native C port ships ready to run. If your last choice was Recomp, the updater builds just that mode from your disc with the new tools. Allow a few minutes. If the build fails, your previous installation still works. To update without a compiler, switch to a native mode in Setup before starting the update.

The old folder and its files stay where they were. The two installations have **separate saves**. Review paths you added to `options.txt`. A relative path may need its files copied into the new folder. Absolute paths still refer to the same place. Avoid sharing one writable card between running games. The updater skips symbolic links when copying individual player files.

If the target folder already exists, the updater leaves it alone. Check it before you retry. If verification fails, confirm the disc path and that you have write access to the parent directory. For a failed setup, look for `game/last-update-setup.log` in the old installation. Remove personal paths before sharing an error. Never post full logs, disc images or saves.

## Moving from a v1.1.x installation

The **v1.1.8** updater can install [v1.3.1](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.3.1). Check for updates from your old installation or use the [manual steps](#coming-from-v100) below. The original updater still needs its own tools for the check. The compatibility helper in the new download sends the disc path to the new launcher. For this first migration, it selects Native Enhanced or Native Classic according to your old settings. Use **OpenMKGold-Setup** in the new folder for future changes.

Starting with v1.1.4 an update keeps the Windows package variant. Earlier Windows updaters select the smaller ZIP. To switch variants or move from an installation that will no longer launch, use the manual steps below. Both native Windows packages play the same game and include an updater.

## Coming from v1.0.0

The same manual process works when automatic updating is unavailable.

1. Download the [current package](https://github.com/CodaLilitari/OpenMKGold/releases/latest) for your computer. Extract it to a **new writable folder outside Git**.
2. Start the new launcher, select your own US V1.006 CHD or GDI and [complete setup](play.md). Close both games.
3. Back up both `game/saves` folders. Copy your previous VMUs, such as `A1.bin`, to the new folder's `game/saves`. Keep quick states with the build that wrote them.
4. Open the new launcher, confirm your progress and review your controls. Keep your original installation until you are satisfied.

## Matching versions for online play

For online matches, update both computers to v1.3.1. Pick **Play Native Enhanced Port** on both computers or **Play Enhanced Recomp** on both. Each player can set movie playback independently. See [online play](online.md) for direct connections, relay rooms and troubleshooting.
