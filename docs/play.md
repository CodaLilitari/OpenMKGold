# Playing OpenMKGold

**[Download the latest release](https://github.com/CodaLilitari/OpenMKGold/releases/latest)** · [Controls](controls.md) · [Host or join a match](../README.md#play-online) · [Updates and save transfers](updates.md)

## One-time setup

You need your own Dreamcast **Mortal Kombat Gold** US V1.006 disc image (Redump Rev 1, `T-9701N`) in CHD or GDI format. The graphical launcher checks the SHA-256 of `1ST_READ.BIN` against the [supported build](../tools/build_gold.py) and compiles the player automatically. This takes several minutes the first time. No Dreamcast BIOS is required.

[![Windows setup with Check Tools, Browse for Python and Open Setup Log](screenshots/setup-gui.png)](screenshots/setup-gui.png)

You can check your tools before choosing a disc. Setup also runs the checks automatically when you click **Extract Assets & Complete One-Time Setup**.

### Choose your package

Under **Assets** on the [release page](https://github.com/CodaLilitari/OpenMKGold/releases/latest), choose the package for your computer. The **Source code** archives omit the launcher executable. The platform packages include SDL3 and Katana. All require an OpenGL 3.3 graphics driver.

**Windows Full** is the recommended choice. It includes a private [Python 3.14.11 runtime](https://www.python.org/downloads/release/python-31411/) and the [LLVM-MinGW C compiler and linker](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215). Keep the `python`, `sdl3` and `toolchain` folders beside `OpenMKGold.exe`. Setup uses these tools offline, without changing your system Python or PATH. The smaller ZIP omits only the compiler bundle and its package marker. Both build the same game and support the same features.

| Platform | v1.1.7 download | What to install before opening the launcher |
| --- | --- | --- |
| Windows x64 **Full** | [Download Full ZIP](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.7/openmkgold-v1.1.7-windows-x64-full.zip) | Both Python and the C compiler are included. |
| Windows x64 **Smaller** | [Download Smaller ZIP](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.7/openmkgold-v1.1.7-windows-x64.zip) | Python is included. Install x64 MinGW-w64 GCC and put its `bin` folder on `PATH`. |
| Linux x64 | [Download linux-x64.tar.gz](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.7/openmkgold-v1.1.7-linux-x64.tar.gz) | A system with glibc 2.43 or newer, such as Ubuntu 26.04. Python 3.10+ (`python3`) and the development tools for GCC or Clang. The launcher uses `cc` by default. |
| Apple silicon Mac | [Download macos-arm64.tar.gz](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.7/openmkgold-v1.1.7-macos-arm64.tar.gz) | Python 3.10+ (`python3`) and Xcode Command Line Tools, which provide Clang. |

### Set up and play

1. **Extract the whole package** to a fresh, writable folder outside Git. Keep the `sdl3` directory beside the launcher. If you are upgrading, keep the old folder until you have [transferred your saves](updates.md#coming-from-v100).
2. Open **OpenMKGold.exe** on Windows or **OpenMKGold** on Linux or macOS. Choose the launcher at the top of the unpacked folder. On Linux and macOS you can also run `./OpenMKGold` from that folder.
3. Select **Check Tools**. A successful check shows the Python version and confirms the compiler is ready. If a check fails, see the troubleshooting steps below.
4. Click **Browse Disc Image** and choose your image, or drag the file onto the window. For GDI, choose the `.gdi` file and keep all its tracks in their original locations.
5. Choose **Resolution Scale**, **Anti-Aliasing** and **16:9 Widescreen**, or leave the defaults. Keep **Online & Extra Fighters** on for the expanded roster and online menu. Turn it off for the classic 1999 menu and roster. [Auto Update Checks](updates.md#check-for-updates) starts off.
6. Click **Extract Assets & Complete One-Time Setup** and leave the window open. The launcher builds the player under `game/` and starts the game.

You can use **Up** and **Down** to move between controls, **Left** and **Right** to change options, and **Enter** or **Space** to activate the selected control.

**On later launches**, start the same top-level launcher. It opens the game directly. Keep the original disc image available at the same path.

### Reopen the setup window

Run `.\OpenMKGold.exe --setup` in Windows PowerShell or `./OpenMKGold --setup` on Linux or macOS from the extracted package folder.

- **To change automatic updates**, toggle [Auto Update Checks](updates.md#check-for-updates) and close the window. This preference is saved immediately.
- **To change the disc or rebuild**, back up custom settings first. When you complete setup again, the [build tool](../tools/build_gold.py) rewrites `game/options.txt`, `game/controls.txt`, `game/controls-2p.txt` and `game/controls-2pads.txt`. Reapply any customizations afterward.

### If setup stops

- **The disc does not verify.** Check the region and revision. A different release of the game can have a similar filename. For GDI, make sure none of the referenced track files moved.
- **Python is missing, too old, or opens the Microsoft Store.** On Windows, unpack the entire v1.1.7 ZIP into a fresh folder. If the bundled runtime is unavailable, the launcher checks for Python on `PATH`, the `py` launcher, registered installations and common locations. If needed, install [Python 3.10 or newer](https://www.python.org/downloads/). Use **Browse for Python** to select the installed `python.exe` on Windows or `python3` on Linux or macOS. Then click **Check Tools**. This selection lasts for this setup session. To restore automatic detection, focus **Browse for Python** and press **Delete**.
- **On Linux, the launcher does not open.** If a terminal says that `GLIBC_2.43` was not found, your system is older than this package’s SDL3. This affects v1.1.6 and v1.1.7. Use a newer system such as Ubuntu 26.04, or [build from source](#build-from-source) with your own SDL3.
- **Compiler check failed.** For Windows Full, check that `WINDOWS_FULL.txt` and `toolchain` are beside the launcher. Re-extract the entire ZIP in a new folder if any files are missing. For the smaller ZIP, switch to Full or install the 64-bit MinGW-w64 GCC toolchain. Its `bin` folder should come before any 32-bit compiler on `PATH`. Reopen the launcher after changing it. On Linux install GCC or Clang with the system development tools. On macOS install Xcode Command Line Tools. Run **Check Tools** again.
- **Setup stopped or shows a syntax error.** Click **Open Setup Log** before retrying. The latest check or setup replaces `game/setup.log` with tool details and the full build output. If the button fails, open that file in a text editor. [Report the first error](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml) with your operating system, release and tool versions. Remove private paths and omit the full log and game files.
- **Antivirus alert or a comment offering a fix.** Keep flagged files quarantined and include the detection name and affected filename in your report. Use [official releases](https://github.com/CodaLilitari/OpenMKGold/releases/latest). Never paste scripts or commands from unsolicited replies into a terminal or disable protection to run them.
- **Windows reports a missing `libiconv-2.dll` before the disc picker opens.** This affects the old v1.0.0 archive ([issue #4](https://github.com/CodaLilitari/OpenMKGold/issues/4)). Unpack the [latest Windows package](https://github.com/CodaLilitari/OpenMKGold/releases/latest) into a new folder and use its launcher. Keep the old folder for your saves.

## While playing

- The [controls guide](controls.md) covers keyboard and gamepad settings. Use **F11** for full screen, **F12** to save a screenshot (`katana-frame-NNN.ppm`) and **Esc** to quit.
- The [enhanced roster](screenshots/enhanced/roster.png) adds a fifth row to character select. See the [fighter guide](local-robots.md) for character options and ladder portraits. Select **Online** below **Tournament** to open [Online Kombat](online.md).
- **[Meat](meat.md)** is the last costume on each visible fighter with **Online & Extra Fighters** enabled, locally or online. Flip the portrait with Start + Low Punch, release both and wait. Repeat until you see the red skull, then confirm with Low Punch alone. The original 20-win Group unlock also works.
- Use **Options → Blood** to change [cyborg blood](local-robots.md#cyborg-blood). For online play, Player 1 sets this for both sides after connecting and before starting Arcade.
- Enhanced play has the [arcade's effects](arcade-effects.md) on by default, such as the flash when a fighter explodes. It blinks quickly. **Options → Arcade Effects** turns them off. For online play, Player 1 sets this for both sides after connecting.
- In enhanced local and online play, to switch [Smoke's costume](local-robots.md#smokes-costumes), hold Start and tap Low Punch, release both, then confirm after the portrait flips.
- The game stores [VMU saves](saves.md) in `game/saves`. For a quick state, press **F5** to save and **F9** to reload offline. Quick states can depend on the build that created them.

## Developer setup

The packaged launcher above handles compilation automatically. For development, the [source checkout instructions](../README.md#developer-setup) use a recursive clone with the Katana submodule. Install SDL3 development files separately and keep build output outside Git. The [native setup launcher](../launcher/mkg_setup.c) and the [Python desktop launcher](../tools/gold_launcher.py) are separate programs.

### Build from source

Use your US V1.006 image with [the local builder](../tools/build_gold.py) or the Python desktop launcher.

```sh
# Check the local Python and compiler without reading the disc
python3 -B tools/build_gold.py --check-tools

# Start the Python desktop launcher
python3 -B tools/gold_launcher.py

# Build directly with 16:9 widescreen and 4x anti-aliasing
python3 -B tools/build_gold.py "/path/to/Mortal Kombat Gold (USA).chd" --out /tmp/openmkgold-dist --scale 2 --msaa 4 --wide
```

The builder extracts `1ST_READ.BIN`, verifies its SHA-256 (`0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`) and builds OpenMKGold with native files, VMU saves and controller support. It copies the solo, keyboard versus gamepad and two-gamepad profiles and writes `options.txt` beside the executable.

### Windows setup

Install Python 3.10 or newer and x64 MinGW-w64 GCC. Put `python` and `gcc` on `PATH`. For a build from source, unpack the [SDL3 3.4.22 MinGW development archive](https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-devel-3.4.22-mingw.tar.gz). Point `--sdl` to the directory containing `x86_64-w64-mingw32`. The [release workflow](../.github/workflows/release.yml) bundles this SDK in the Windows package.

Start PowerShell at the repository root and replace the example paths with yours.

```powershell
git submodule update --init --recursive
python -B tools/build_gold.py "D:\Discs\Mortal Kombat Gold (USA).chd" --out "D:\Games\OpenMKGold" --windows --cc gcc --sdl "D:\SDKs\SDL3-3.4.22"
& "D:\Games\OpenMKGold\OpenMKGold.exe"
```

### Running directly from a CHD or GDI image

The player uses [Katana's SDL3 and OpenGL front end](https://github.com/CodaLilitari/katana-recomp/blob/main/docs/play.md). The [file library](files.md), [VMU saves](saves.md), [controllers](controls.md) and [audio mixer](sound.md) run natively. For two-player rollback settings, see the [online guide](online.md).

```sh
/tmp/openmkgold-dist/OpenMKGold "/path/to/Mortal Kombat Gold (USA).chd" \
    --bindings play/controls.txt --memory /tmp/openmkgold-saves --scale 2 --msaa 4 --wide
```

- **Resolution.** The default `--scale 2` renders at 1280×960 in 4:3 or 1708×960 with `--wide`. At `--scale 3` those sizes become 1920×1440 and 2562×1440.
- **Anti-aliasing.** Set `--msaa` to `0`, `2`, `4` or `8`. The renderer resolves the multisampled framebuffer with `glBlitFramebuffer`.
- **Widescreen.** The `--wide` option expands the 3D view to 854×480 before scaling. The HUD, menus and movies retain their original proportions.
- **VMU saves.** Use `--memory FOLDER` to store `A1.bin` there. The [native backup library](saves.md) writes `MKGOLD___SYS` in five blocks.
- **Controls.** From the player folder use `--bindings controls-2p.txt` for keyboard versus gamepad or `--bindings controls-2pads.txt` for two gamepads.
- **Save states.** The quick state is `states/quick.state`. Use `--save-state N:FILE` or `--load-state FILE` for a named file.
- **Classic mode.** Use `--classic` to restore the original menu and roster in an enhanced build.

### Texture packs

Dump textures as the game draws them. The accompanying `textures.tsv` records format, wrapping, alpha and filtering metadata.

```sh
OpenMKGold "Mortal Kombat Gold (USA).chd" --dump-textures /tmp/mkg-dump
```

Keep the 16-digit hexadecimal digest suffix on each replacement PNG and launch with `--textures`.

```sh
OpenMKGold "Mortal Kombat Gold (USA).chd" --textures /tmp/mkg-pack
```

## Measured verification (Linux, GCC, Mesa OpenGL 4.6 llvmpipe under Xvfb)

Verified on MK Gold US V1.006 (`Mortal Kombat Gold (USA).chd`) with native `gdFs` + native `bu*`:

- **Direct `.chd` player mode (`--scale 2`, 1280×960):** 6,000 frames, 5,159/5,159 render requests drawn, 19,765,475 triangles, 0 unsupported, 23 textures dumped with `textures.tsv`, exact boot SHA-256 verified from IP.BIN.
- **2-Player Local Versus (`--scale 2`, 1280×960):** 6,900 frames (Cyrax vs Baraka in The Church), 6,024/6,024 render requests drawn, 20,044,843 triangles, 0 unsupported.
- **Custom 2× texture pack round-trip:** 16 pack images indexed, 4 title textures replaced (226,358 / 307,200 pixels visibly altered), 100% identical `KR_STATE_HASHES` across all 2,250 frames.
- **Save states & dirty-page rewind:** `KR_STATE_TEST=5300:5800` passed across 500 live fighting frames; `KR_STATE_REWIND=500:8` with `KR_STATE_VERIFY_PAGES=1` completed 5 rewinds of 8 safe points (40 replayed safe points, all bit-identical, **0 unmarked dirty pages**).
- **True 16:9 Widescreen + MSAA 4× (`--scale 2 --msaa 4 --wide`, 1708×960):** Verified across Versus (`docs/screenshots/versus-wide-msaa4.png`), live Combat (`docs/screenshots/combat-wide-msaa4.png`), Arcade Ice Pit (`docs/screenshots/arcade-wide-msaa4.png`), Practice Mode (`docs/screenshots/practice-wide-msaa4.png`), Character Select (`docs/screenshots/charsel-wide-msaa4.png`), and Title (`docs/screenshots/title-wide-msaa4.png`) with edge-to-edge 3D arena geometry, unstretched 2D HUD/menus, and **100% bit-identical `KR_STATE_HASHES`** against 4:3 `--scale 1`.
- **Automated check.** Run `python3 -B tools/check_play.py PATH/kr_play PATH/1ST_READ.BIN PATH/disc.chd` for the player checks. The optional `--online` exercises rollback. See the [v1.1.2 fix](online.md#rollback-in-v112) and [v1.1.1 limitation](online.md#measured-verification-on-mortal-kombat-gold).

## Local automation

The [MCP guide](agent.md) covers running the player in a separate hidden session, inspecting the roster, stepping two virtual controllers and capturing game frames.
