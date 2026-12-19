# Playing OpenMKGold (SDL3 / OpenGL GPU Front End)

OpenMKGold builds into a standalone native SDL3 + OpenGL 3.3 window (`OpenMKGold` / `kr_play`) using Katana's play front end (`katana-recomp/tools/play.py`), with native `gdFs` disc reads (`native/files-us-v1.006.csv`), native VMU saves (`native/backup-us-v1.006.csv`), native Shinobi `pd*` controllers (`native/pad-us-v1.006.csv`), 3-layer native audio mixing (`MANATEE.DRV` stereo movie PCM, `AUDIO64.DRV` fight SFX/voices, and Red Book CD-DA music tracks), HD internal resolution scaling (`--scale`), hardware MSAA (`--msaa 2|4|8`), true unstretched 16:9 widescreen (`--wide`), save states (`F5`/`F9`), texture packs (`--dump-textures` / `--textures`), and 2-player online rollback netplay (`--host` / `--join` / `--rollback`).

## One-command local build & desktop GUI launcher

Use your US V1.006 / Redump Rev 1 (`T-9701N`) CHD or GDI with [`tools/build_gold.py`](../tools/build_gold.py) or the [desktop launcher](../tools/gold_launcher.py). Keep the output outside any Git checkout.

```sh
# Desktop GUI launcher (disc picker, build button, HD/MSAA/16:9, texture packs, 2P online rollback):
python3 -B tools/gold_launcher.py

# Or build directly from CLI (add --wide --msaa 4 for 16:9 MSAA; --windows --sdl PATH for Windows .exe):
python3 -B tools/build_gold.py "/path/to/Mortal Kombat Gold (USA).chd" --out /tmp/openmkgold-dist --scale 2 --msaa 4 --wide
```

That extracts `1ST_READ.BIN`, verifies its SHA-256 (`0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`), builds `OpenMKGold` with native files, native VMU saves, and native controllers, copies the solo, keyboard versus gamepad and two-gamepad profiles, and writes a ready-to-launch `options.txt` beside the binary. All generated C and binaries stay outside the Git checkout.

## Windows setup

**If v1.0.0 reports `libiconv-2.dll` before the disc picker opens**, see [issue #4](https://github.com/CodaLilitari/OpenMKGold/issues/4). The published ZIP contains an SDL3 build that requires that missing library. The [updated packaging workflow](../.github/workflows/release.yml) uses the standalone x64 SDL3 MinGW SDK for the launcher and player. The existing v1.0.0 download has not changed.

To build from source now, install Python 3.10 or later and x64 MinGW-w64 GCC. Put `python` and `gcc` on `PATH`. Unpack the [SDL3 3.4.22 MinGW development archive](https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-devel-3.4.22-mingw.tar.gz). Point `--sdl` to the directory containing `x86_64-w64-mingw32`. In PowerShell, start at the repository root and replace the example paths with yours.

```powershell
git submodule update --init --recursive
python -B tools/build_gold.py "D:\Discs\Mortal Kombat Gold (USA).chd" --out "D:\Games\OpenMKGold" --windows --cc gcc --sdl "D:\SDKs\SDL3-3.4.22"
& "D:\Games\OpenMKGold\OpenMKGold.exe"
```

For packages produced by the updated workflow, unzip the whole archive before starting the launcher. Keep the supplied `sdl3` directory beside it. The first launch builds a local player under `game`. Use `--setup` to reopen the wizard. Keep any existing saves and customized profiles backed up before switching folders.

## Running directly from a `.chd` or `.gdi` (Player mode)

```sh
/tmp/openmkgold-dist/OpenMKGold "/path/to/Mortal Kombat Gold (USA).chd" \
    --bindings play/controls.txt --memory /tmp/openmkgold-saves --scale 2 --msaa 4 --wide
```

- **HD internal scaling (`--scale N`):** Default `--scale 2` renders at 1280×960 in 4:3 or **1708×960** in `--wide`; `--scale 3` renders at 1920×1440 (4:3) or **2562×1440** (`--wide`).
- **Hardware MSAA (`--msaa 0|2|4|8`):** Multisampled offscreen FBO resolved cleanly via `glBlitFramebuffer`, smoothing 3D fighter and arena polygon edges without affecting deterministic state hashes.
- **True unstretched 16:9 widescreen (`--wide`):** Widens the OpenGL render frustum to `854×480 × scale` around the centered `[0..640]` coordinate space so 3D arenas (The Church, Ice Pit, etc.) fill edge-to-edge in 16:9 while 2D HUD, health bars, menus, and FMVs remain crisp and unstretched. Verified bit-for-bit identical `KR_STATE_HASHES` against 4:3 (fully compatible with save states and cross-aspect online rollback).
- **VMU saves (`--memory FOLDER`):** Stores `A1.bin` directly via Katana's native backup library (`MKGOLD___SYS`, 5 blocks, byte-identical to Dreamcast VMU hardware).
- **Controls** are listed in the [controls guide](controls.md). Use `--bindings controls-2p.txt` for keyboard versus gamepad or `--bindings controls-2pads.txt` for two pads from the player folder.
- **Save states:** Press `F5` to quick-save (`states/quick.state`), `F9` to quick-load, or pass `--save-state N:FILE` / `--load-state FILE`.
- **One-time setup** uses the [native launcher](../launcher/mkg_setup.c). Choose a CHD or GDI for the supported US release.
- **Enhanced play** adds [Online Kombat](online.md) below Tournament and a fifth row on [character select](screenshots/enhanced/roster.png). The [offline fighter guide](local-robots.md) covers the alternate suit, oil setting and ladder portraits. Use `--classic` for the original menu and roster.
- **Full screen & screenshots:** `F11` toggles fullscreen; `F12` saves a screenshot (`katana-frame-NNN.ppm`); `Esc` exits.

## Texture packs

Dump textures as MK Gold draws them (with `textures.tsv` format/wrap/alpha/filter metadata):

```sh
OpenMKGold "Mortal Kombat Gold (USA).chd" --dump-textures /tmp/mkg-dump
```

Place upscaled or custom PNGs (matching the 16-hex-digit digest suffix) in a folder and launch with `--textures`:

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
- **Automated check:** `python3 -B tools/check_play.py PATH/kr_play PATH/1ST_READ.BIN PATH/disc.chd --online` runs all of the above end-to-end.

## Local automation

The [MCP guide](agent.md) covers running the player in a separate hidden session, inspecting the roster, stepping two virtual controllers and capturing game frames.
