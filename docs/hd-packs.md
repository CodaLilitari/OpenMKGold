# Build HD packs from your disc

[First launch](play.md#one-time-setup) · [Picture and sound](play.md#picture-and-sound) · [Updates](updates.md)

**Bring your own US V1.006 (Rev 1) CHD or GDI.** All four [v1.3.0 downloads](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.3.0) include the recipes. Both the native C port and Recomp can use the same packs. The game makes its own textures and sound files on your computer. Allow **210 MB of free space** on the drive containing the game. No network, model download, Python installation or compiler is needed for this step.

## First time

1. Extract the whole OpenMKGold download to a writable folder. Open **OpenMKGold**. For an existing installation, open **OpenMKGold-Setup**.
2. Choose **Browse Disc Image** or drop the image on the window. For a GDI, keep all its track files together.
3. Choose **Build HD Packs** and then **Build Art and Sound**. Wait for the disc check and progress bar. You can skip this step and play with the original assets.
4. When Setup returns to the four Play buttons, **Picture** should read **HD Pack** and **HD Sound** should read **Disc Pack**. Change either setting if you like. Pick **Play Native Enhanced Port** or another Play button to save and start.
5. Keep the original image available. Open **OpenMKGold** next time to go straight into the last mode.

![HD Packs page with separate controls for art and sound and for HD Cinematics](screenshots/setup-hd.png)

![After extraction, the two independently selectable packs and the four Play buttons](screenshots/setup-ready.png)

Use **Back to Setup**, **Esc** or the gamepad’s **B** to return without starting a build. The Windows v1.3.0 screenshots show Setup before choosing a disc (`--setup-hd-shot`) and after building from a CHD (`--setup-shot`).

**For movies**, choose **HD Cinematics** on this same page. [Preview the intro](cinematics.md) before building the full set. Movie builds have their own tools, space requirements and **Playback** setting.

## Choose what you hear and see

| Setting | Result |
| --- | --- |
| Picture → Original | Standard textures and filtering. Resolution, widescreen and MSAA remain independent. |
| Picture → Refined | Smooths magnified effects and text, and improves the presentation of enlarged movies. No pack needed. |
| Picture → HD Pack | Refined plus 164 double-size texture sheets. Includes the original and extended HUD variants. |
| HD Sound → Off | Original sound path. |
| HD Sound → On (48 kHz) or Filter Only | Reconstruct voices and effects at play time. The stereo mix, including music and movie sound, plays at 48 kHz. |
| HD Sound → Disc Pack | Use the 812 locally prepared 48 kHz recordings. The live filter still covers any missing recording. |
| HD Sound → Local Pack | Appears when a separate [private sound pack](sound.md#local-sound-packs) is available. |

Both settings start at **Original** and **Off**. Building the packs selects both for the next save. To disable them, reopen **OpenMKGold-Setup**, select the settings you want and press **Play**. Switching them off leaves your files intact. To reselect both, choose **HD Packs / Ready → Use Both HD Packs**. They work with all four modes. **Classic** and **Enhanced** control gameplay. You can pick either set of rules with any of these settings. Your opponent can choose different picture and sound options online.

[Compare Original, Refined and HD Pack at the same resolution](screenshots/comparison/README.md#original-vs-refined-picture) on the roster, at the main menu, during Cyrax’s net throw and in The Prison.

## What gets extracted

The native player verifies the original executable and checks the contents of 149 image containers and 25 sound banks against the [US disc recipe](../recipes/hd-v1.json). It reads one source file at a time and checks it again during conversion. The two packs are prepared together in a temporary folder, then installed as `game/hd-v1` when complete.

- **Textures** go to `game/hd-v1/textures`. The player converts the original colour data and reconstructs a 2× image along edges. It preserves transparent cutouts and uses the same content keys as [custom textures](play.md#texture-packs). The player uses the original when a page has no matching key, including some changing colours and live effects. The [2× filter](../engine/hd_sample.h) preserves the colour of transparent spacing between effects. This prevents a blue line appearing at the edge of the steam in The Prison.
- **Sound** goes to `game/hd-v1/sounds`. The recipe decodes 798 distinct recordings, assembles 14 extra voice and fight cues from the original banks, and resamples all 812 to mono PCM16 at 48 kHz. Each file keeps its original duration to within half an output sample. The player still handles stereo placement, pitch, and timing.
- **Movies** use the disc by default. Refined improves colour sampling in the native decoder and scales enlarged frames at playback in both engines. The separate [HD Cinematics](cinematics.md) recipe stores 3x video locally. Both options keep the original cadence and aspect ratio. Music and the movie soundtrack always come from the disc.

These enhancements work with detail already present on the disc. The separate [FlashSR sound recipe](../tools/hd_sound/README.md) estimates additional high frequencies on a machine with the required software. It is optional and never runs in Setup.

## Troubleshooting and updates

- **Verification fails.** Check your disc revision and, for GDI, every track. The full recipe checks more data than **Verify Disc**. Select **Setup Log** for the last attempt. Keep personal paths and game files private.
- **Missing pack.** If `game/hd-v1` is missing, the player uses the disc textures and live sound filter for that session. Your saved settings remain intact. Reopen Setup and choose **Build HD Packs** to recreate the folder.
- **Incomplete pack.** If only part of `game/hd-v1` is missing, close the game and move that folder somewhere safe before rebuilding. Setup leaves existing files alone. A failed or interrupted build does not replace a working installation. If space is tight, you can play without the packs.
- **After an update.** Enabled disc packs are rebuilt from the original in the new installation. Reserve space for both folders. Disabled packs stay in the old installation. See [updates](updates.md).
- **Custom paths.** Setup manages the two paths above. Keep custom textures and recordings in separate folders. If you manually added `--textures` or `--sound-pack` to `game/options.txt`, remove that custom line to return to a fully stock configuration.

## Reproducing and checking a build

The normal GUI and the optional commands below use the same native builder. From an extracted package, `OpenMKGold.exe --configure "PATH-TO-DISC.chd" --hd-packs` verifies the image, builds the packs and saves Native Enhanced without starting the game. On Linux and macOS use `./OpenMKGold`. Add one of `--classic`, `--recomp-enhanced` or `--recomp-original` to choose another mode.

For an independent check, run `python tools/hd_recipes.py "PATH-TO-DISC.chd" --pack game/hd-v1`. Windows packages include `python/python.exe`. Omit `--pack` to check only the source image. The tool compares the disc contents, the exact sets of output names, PNG dimensions and chunk checksums, and WAV headers and durations. It cannot judge how a texture looks or a recording sounds.

Add `--exact` to compare every output byte with the Windows and Linux reference builds. For example, from the extracted Windows folder run

```text
python\python.exe -I -B tools\hd_recipes.py "PATH-TO-DISC.chd" --pack game\hd-v1 --exact
```

This stricter check covers the 164 texture sheets, 812 recordings and `complete.txt`. A difference means that at least one file differs from the reference. It can also reflect a different PNG encoder on another platform. Omit `--exact` to check the source and file formats independently.

The [recipe](../recipes/hd-v1.json) contains metadata only. For each input group, sort by uppercase filename, concatenate the binary SHA-256 digests, and take the SHA-256 of that sequence. Output inventories use SHA-256 over the sorted filenames with one LF after every name. The [native builder](../engine/hd_assets.c) uses the [compiled catalog](../engine/hd_catalog.h). See [texture processing](../engine/hd_images.c) and [sound processing](../engine/hd_audio.c) for the actual conversion steps.

The project distributes code, checksums and instructions. Keep generated PNGs and WAVs in your own installation. They contain game data.
