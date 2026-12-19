# Updating OpenMKGold

Use the **top-level launcher** in an unpacked [Windows, Linux or macOS release](https://github.com/CodaLilitari/OpenMKGold/releases/latest). The locally compiled player in `game/`, the Python source launcher and MCP sessions run independently of this feature.

## Coming from v1.0.0

Install v1.1.0 or newer manually the first time. Unpack the package into a **fresh, writable folder outside Git**. Open the launcher and complete setup with your US V1.006 CHD or GDI. Installing over an older folder can leave the launcher running the earlier player.

To transfer progress, close both games. Keep backups of the old and new `game/saves` folders, then copy your old VMU files such as `A1.bin` into the new `game/saves` folder. Review custom controls and paths before transferring any settings. Quick states can depend on the build that created them.

## Check for updates

**Auto Update Checks** starts off. Choose it in the setup window with the mouse or keyboard to turn it on or off. The preference takes effect immediately. If you reopened setup just to change this setting, close the window without starting another build.

![The setup launcher showing Auto Update Checks off](screenshots/setup-gui.png)

| From the unpacked folder | Windows PowerShell | Linux or macOS |
| --- | --- | --- |
| Open setup | `.\OpenMKGold.exe --setup` | `./OpenMKGold --setup` |
| Check once after setup | `.\OpenMKGold.exe --check-updates` | `./OpenMKGold --check-updates` |

With automatic checks enabled, the launcher checks GitHub on startup and waits 24 hours after a successful check before checking again. A manual check bypasses this delay. These checks contact the public GitHub Releases API. The helper keeps your disc path, settings and saves local. If an automatic check fails, the current player still starts.

## Install a newer release

Choose **Play current** to skip the update. Choose **Install and play** to download the stable package for your platform. Keep the original disc image available and leave room for a second installation and the local compile. You still need Python 3.10+ and the [build prerequisites](../README.md#quick-start-build-from-your-own-disc).

The [updater](../tools/update_gold.py) checks the download size and SHA-256 against GitHub's release metadata. It unpacks into a new folder beside the existing one and rebuilds the player from your disc. It copies the standard control profiles, `options.txt`, the automatic check preference and VMU files in `game/saves/*.bin`. It leaves quick states, custom packs and external paths where they were. Review any custom relative paths in your copied settings.

**Open the new folder's launcher for future sessions.** The two installations have independent saves. To return to the previous version, run the launcher in the original folder. If a folder with the target name already exists, the updater leaves it alone. Check that folder before trying again. If the local compile fails, look for `game/last-update-build.log` in the old installation. This log may contain local paths.
