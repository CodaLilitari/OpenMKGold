# Playing OpenMKGold v1.4.1

[Latest downloads](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [Controls](controls.md) · [Play online](online.md) · [Updates](updates.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Français](README.fr.md)

Every download supports **two versions of Mortal Kombat Gold**. The **true native C port** is ready to play. The separate **Recomp** version uses static recompilation to build a player from the Dreamcast program on your disc. Both let you choose between Enhanced and the original game rules.

## One-time setup

You need your own **Mortal Kombat Gold** US V1.006 Dreamcast image (Redump Rev 1, `T-9701N`). Both native modes run without Python, a compiler or a Dreamcast BIOS. Keep your CHD or the GDI and its original track files available.

Moving from an older version? [Keep your saves when you upgrade](updates.md#moving-from-a-v11x-installation).

If your setup window mentions **Check Tools** or **Extract Assets**, use the [earlier setup guide](https://github.com/CodaLilitari/OpenMKGold/blob/v1.1.8/docs/play.md). Those downloads build a player locally. The instructions below apply to packages with **Verify Disc** and four **Play** buttons.

### Choose your package

Expand **Assets** on the [v1.4.1 release page](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.4.1). Download the file with the suffix below. GitHub's source archives are for developers.

| Computer | File suffix | Launcher |
| --- | --- | --- |
| Windows x64 | `windows-x64.zip` | `OpenMKGold.exe` |
| Windows x64 with compiler | `windows-x64-full.zip` | `OpenMKGold.exe` |
| Linux x64 | `linux-x64.tar.gz` | `OpenMKGold` |
| Apple silicon Mac | `macos-arm64.tar.gz` | `OpenMKGold` |

**All four downloads are 64-bit.** Choose `x64` for an Intel or AMD PC running Windows or Linux and `arm64` for a Mac with Apple silicon.

Choose the smaller Windows ZIP for native play. For the two recomp choices, Windows Full includes the compiler. Both ZIPs contain the same native player, launcher and private Python runtime. Linux and macOS use Python 3.10 or newer for optional updates. See [updates](updates.md) if you already have an installation.

### Set up and play

1. Extract **all** files to a new folder you can write to. Leave the subfolders together. Keep your own disc image outside the release folder so you can reuse it for the next version.
2. Open the launcher. Click **Browse Disc Image** or drop your `.chd` or `.gdi` on the window. If there are multiple track files, choose the `.gdi` descriptor.
3. **Verify Disc** checks the image without installing the player or changing your preferences. Each Play button also checks the image.
4. Optionally, open **Build HD Packs**. Choose **Build Art and Sound** for [textures and 48 kHz sound](hd-packs.md) (350 MB) or **HD Cinematics** to [preview the intro](cinematics.md#try-one-movie). Both are available after first setup.
5. Choose **Resolution Scale**, **Anti-Aliasing** and **Screen**. Defaults are 2×, 4× MSAA and 16:9 Wide. [Picture and sound](#picture-and-sound) are independent.
6. Automatic checks under **Updates** start off. You can change this at any time. The preference saves immediately. An update always requires your approval.
7. Click **Play Native Enhanced Port** to save your choices and start immediately, or pick another mode below. Opening **OpenMKGold** again starts the last mode you successfully set up.

![One-Time Disc Setup on first launch](screenshots/setup-gui.png)

The Windows v1.4.0 launcher captured this first launch at 960×600 with `--setup-shot`. The setup window uses your disc's filename. The full path stays in the installation.

Use the mouse, **Tab** or **Up/Down** to select an option, **Left/Right** to change it and **Enter** to confirm. After choosing the disc, a gamepad can use the D-pad and the bottom face button to navigate. **Start** saves and plays on the main page. **Escape** or the right face button goes back or closes Setup.

**[HD Cinematics](cinematics.md)** has its own settings. Choose **Build HD Packs → HD Cinematics → Preview Intro**. Hold **Space** or the bottom gamepad button to see the original while the intro plays. **Recipe** chooses what you build. **Playback** chooses what the game uses. Select a built recipe or **Disc**, go back to Setup and choose **Play** to save. These choices work independently of Picture and HD Sound.

### Picture and sound

Open **OpenMKGold-Setup**, make your changes and use any **Play** button to save them. The same settings work in all four modes. You can leave the gameplay rules on Classic and still use either option.

| Setting | What to try |
| --- | --- |
| **Picture → Refined** | Smooths enlarged effects, movie frames and the edges of small letters. It also keeps more detail when the game draws at a higher resolution than your window. The Prison’s steam is a good place to compare. Pick **Original** for the previous picture. |
| **HD Sound → On (48 kHz)** | Listen to a menu voice and the first few hits of a fight. The player uses a higher-quality filter for low-rate effects and speech, softens loud peaks and sends the whole stereo mix to the audio device at 48 kHz. Music and movies keep their original recordings. Pick **Off** for the original sound. With a [local sound pack](sound.md#local-sound-packs), choose **Local Pack** or **Filter Only** instead of On. |
| **Picture → HD Pack** | Combines Refined with the locally built [texture pack](hd-packs.md). |
| **HD Sound → Disc Pack** | Plays all 812 locally prepared recordings and filters the stereo mix at 48 kHz. **Filter Only** skips the recordings. |

Original picture and sound are the defaults. Refined and the live audio filter work without installing packs. If the picture slows down, try a lower **Resolution Scale** before changing anti-aliasing. Your opponent can use different picture and sound settings.

For a private set of reconstructed effects, see [Local sound packs](sound.md#local-sound-packs). The built-in filter works on its own.

Compare [Original and Refined picture](screenshots/comparison/README.md#original-vs-refined-picture) or [Original and HD Pack](screenshots/comparison/README.md#original-vs-hd-pack) at the same resolution in Native Enhanced. Look at the steam above the grate in The Prison and the edges of the menu letters.

### Choose how to play

**Choose a column for the engine.** On the left, **Native** runs OpenMKGold’s own C code and reads the disc for game data. It never runs or recompiles the Dreamcast program. On the right, **Recomp** translates that program from SH-4 to C and compiles the selected mode locally on first use.

**Choose a row for the rules.** The top row adds online play, extra fighters and expanded options. The bottom row keeps the original menus and rules. [Compare the roster, menus and in-game effects](screenshots/comparison/README.md).

| Button | What runs | First use |
| --- | --- | --- |
| **Play Native Enhanced Port** | Native C with the additions. This is the default. | Verify the disc and play. |
| **Play Native Classic Port** | Native C with the original roster and menus. | Verify the disc and play. |
| **Play Enhanced Recomp** | Locally recompiled game with the additions. | Verify and build once. |
| **Play Original Recomp** | Locally recompiled game without the additional menus or fighters. | Verify and build once. |

**Recomp only.** Allow a few minutes per build. Windows Full includes all the tools. The smaller ZIP needs x64 MinGW-w64 GCC available on PATH for these two choices. Linux needs Python 3.10+ and GCC or Clang. On macOS use Python 3.10+ and the Command Line Tools for Xcode. The builds stay in this installation. If a build fails, you can pick either native mode immediately. Open **Setup Log** for the cause.

The modes share regular VMU saves and controls. Saving configuration in Enhanced mode can also save the hidden fighter unlocks on the card. Each Recomp mode has its own quick-state folder. Resume a quick state using the same mode and release that saved it. For [online play](online.md), both players should choose the same Enhanced button and version. [Check which version you selected](native.md#how-to-tell-which-version-is-running).

### Reopen the setup window

Open **OpenMKGold-Setup.exe** on Windows or **OpenMKGold-Setup** on Linux or macOS. The regular launcher also accepts `--setup`. If you move the disc, the regular launcher will ask for it again. Changing settings keeps your VMUs, modified control profiles and unrelated options. [Check for Updates](updates.md#check-for-updates) appears once you have a working setup.

### If setup stops

- **Wrong or unreadable disc** — verify the [US revision](disc-notes.md) and make sure all tracks are accessible. A GDI needs the filenames listed inside it. Selecting a track or an extracted boot file will not work.
- **Missing player or SDL3** — extract the complete download again to a fresh writable folder. Keep `sdl3` in place. Never use an unsolicited script or disable antivirus.
- **Window or display error** — use a graphics driver with OpenGL 3.3 support. If setup opens, try 1× scale with anti-aliasing off.
- **Cannot write the settings** — close any running copy of the game and check write access and free space. An unsuccessful disc check leaves the previous player in place.
- **Need help?** Choose **Setup Log**. Each attempt replaces `game/setup.log`. In a [setup report](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml), give the download filename, OS and the first relevant error with personal paths removed. Keep your image, extracted data, full logs and saves private.

## While playing

- The [controls guide](controls.md) covers keyboard and gamepad settings. Use **F11** for full screen, **F12** to save a screenshot (`OpenMKGold-NNN.ppm`) and **Esc** to quit.
- The [enhanced roster](screenshots/enhanced/roster.png) adds a fifth row to character select. See the [fighter guide](local-robots.md) for character options and ladder portraits. Select **Online** below **Tournament** to open [Online Kombat](online.md).
- In either Enhanced mode, land a nonlethal **Down + High Punch** at [Drowned Line](arenas.md#from-drowned-line-to-cinder-row). The music fades on the hit, then the ceiling cracks and debris lands on the roof. Both original and HD sound work.
- **[Prototype costumes](prototype-costumes.md)** are available in both Enhanced modes. Flip twice on Cyrax or Kitana in an Enhanced build to try them. Your Gold disc supplies everything.
- **[Meat](meat.md)** is the last costume on each visible fighter in both Enhanced modes, locally or online. Flip the portrait with Start + Low Punch, release both and wait. Repeat until you see the red skull, then confirm with Low Punch alone. The original 20-win Group unlock also works.
- Use **Options → Blood** to change [cyborg blood](local-robots.md#cyborg-blood). For online play, Player 1 sets this for both sides after connecting and before starting Arcade.
- Enhanced play has the [arcade's effects](arcade-effects.md) on by default, such as the flash when a fighter explodes. It blinks quickly. **Options → Arcade Effects** turns them off. For online play, Player 1 sets this for both sides after connecting.
- In enhanced local and online play, to switch [Smoke's costume](local-robots.md#smokes-costumes), hold Start and tap Low Punch, release both, then confirm after the portrait flips.
- The game stores [VMU saves](saves.md) in `game/saves`. For a quick state, press **F5** to save and **F9** to reload offline. Quick states can depend on the build that created them.

## Developer setup

### Build from source

Use the [native build and testing guide](native.md). The two native choices in the release do not invoke the compiler.

### Windows setup

The native Windows package contains SDL3. Run the top-level launcher for normal play. The executable in `game/` reads the settings saved beside it. Paths containing spaces work when quoted in a shell.

### Running directly from a CHD or GDI image

A source build accepts a CHD or GDI as its first argument. From the repository root, with a player built in a sibling folder, you could run the following.

```sh
../mkg-player/OpenMKGold-native "/path/to/Mortal Kombat Gold (USA).chd" \
    --bindings play/controls.txt --memory ../mkg-saves --scale 2 --msaa 4 --wide
```

- **Resolution.** The default `--scale 2` renders at 1280×960 in 4:3 or 1708×960 with `--wide`. At `--scale 3` those sizes become 1920×1440 and 2562×1440.
- **Anti-aliasing.** Set `--msaa` to `0`, `2`, `4` or `8`. The renderer resolves the multisampled framebuffer with `glBlitFramebuffer`.
- **Widescreen.** The `--wide` option expands the 3D view to 854×480 before scaling. The HUD, menus and movies retain their original proportions.
- **VMU saves.** Use `--memory FOLDER` to store `A1.bin` there. The [native backup library](saves.md) writes `MKGOLD___SYS` in five blocks.
- **Controls.** From the player folder use `--bindings controls-2p.txt` for keyboard versus gamepad or `--bindings controls-2pads.txt` for two gamepads.
- **Save states.** The quick state is `states/quick-native.state`. Use `--save-state N:FILE` or `--load-state FILE` for a named file.
- **Classic mode.** Use `--classic` to restore the original menu and roster in an enhanced build.

### Texture packs

Dump textures as the game draws them. The accompanying `textures.tsv` records format, wrapping, alpha and filtering metadata.

```sh
../mkg-player/OpenMKGold-native "Mortal Kombat Gold (USA).chd" --dump-textures ../mkg-dump
```

Keep the 16-digit hexadecimal digest suffix on each replacement PNG and launch with `--textures`.

```sh
../mkg-player/OpenMKGold-native "Mortal Kombat Gold (USA).chd" --textures ../mkg-pack
```

## Earlier reference build measurements

The following figures belong to the former hybrid player on Linux with GCC, Mesa OpenGL 4.6 llvmpipe and Xvfb. See [native testing](native.md) for the current checks.

Verified on MK Gold US V1.006 (`Mortal Kombat Gold (USA).chd`) with native `gdFs` + native `bu*`:

- **Direct `.chd` player mode (`--scale 2`, 1280×960):** 6,000 frames, 5,159/5,159 render requests drawn, 19,765,475 triangles, 0 unsupported, 23 textures dumped with `textures.tsv`, exact boot SHA-256 verified from IP.BIN.
- **2-Player Local Versus (`--scale 2`, 1280×960):** 6,900 frames (Cyrax vs Baraka in The Church), 6,024/6,024 render requests drawn, 20,044,843 triangles, 0 unsupported.
- **Custom 2× texture pack round-trip:** 16 pack images indexed, 4 title textures replaced (226,358 / 307,200 pixels visibly altered), 100% identical `KR_STATE_HASHES` across all 2,250 frames.
- **Save states & dirty-page rewind:** `KR_STATE_TEST=5300:5800` passed across 500 live fighting frames; `KR_STATE_REWIND=500:8` with `KR_STATE_VERIFY_PAGES=1` completed 5 rewinds of 8 safe points (40 replayed safe points, all bit-identical, **0 unmarked dirty pages**).
- **True 16:9 Widescreen + MSAA 4× (`--scale 2 --msaa 4 --wide`, 1708×960):** Verified across Versus (`docs/screenshots/versus-wide-msaa4.png`), live Combat (`docs/screenshots/combat-wide-msaa4.png`), Arcade Ice Pit (`docs/screenshots/arcade-wide-msaa4.png`), Practice Mode (`docs/screenshots/practice-wide-msaa4.png`), Character Select (`docs/screenshots/charsel-wide-msaa4.png`), and Title (`docs/screenshots/title-wide-msaa4.png`) with edge-to-edge 3D arena geometry, unstretched 2D HUD/menus, and **100% bit-identical `KR_STATE_HASHES`** against 4:3 `--scale 1`.
- **Automated check.** Run `python3 -B tools/check_play.py PATH/kr_play PATH/1ST_READ.BIN PATH/disc.chd` for the player checks. The optional `--online` exercises rollback. See the [v1.1.2 fix](online.md#rollback-in-v112) and [v1.1.1 limitation](online.md#measured-verification-on-mortal-kombat-gold).

## Local automation

The [MCP guide](agent.md) covers running the player in a separate hidden session, inspecting the roster, stepping two virtual controllers and capturing game frames.
