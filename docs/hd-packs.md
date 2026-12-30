# Build HD packs from your disc

[First launch](play.md#one-time-setup) · [Picture and sound](play.md#picture-and-sound) · [Updates](updates.md)

**Choose your own US V1.006 (Rev 1) CHD or GDI.** Both the native port and Recomp can share one build. Setup prepares the art and sound locally, without a network connection, model download, Python installation or compiler.

| Version | Free space for art and sound | Output |
| --- | --- | --- |
| [v1.3.0 downloads](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.3.0) | 210 MB | 164 sheets at 2× and 812 recordings |
| Development build after v1.3.0 | 350 MB | 52 sheets at 4×, 113 at 2× and 812 recordings |

The steps below cover the development build. The released launcher uses the same buttons. For the v1.3.0 command line and original folder layout, see [the v1.3.0 guide](https://github.com/CodaLilitari/OpenMKGold/blob/v1.3.0/docs/hd-packs.md).

## First time

1. Extract the whole OpenMKGold download to a writable folder. Open **OpenMKGold**. For an existing installation, open **OpenMKGold-Setup**.
2. Choose **Browse Disc Image** or drop the image on the window. For a GDI, keep all its track files together.
3. Choose **Build HD Packs** and then **Build Art and Sound**. Wait for the disc check and progress bar. You can skip this step and play with the original assets.
4. When Setup returns to the four Play buttons, **Picture** should read **HD Pack** and **HD Sound** should read **Disc Pack**. Change either setting if you like. Pick **Play Native Enhanced Port** or another Play button to save and start.
5. Keep the original image available. Open **OpenMKGold** next time to go straight into the last mode.

![HD Packs page with separate controls for art and sound and for HD Cinematics](screenshots/setup-hd-v2.png)

![After extraction, the two independently selectable packs and the four Play buttons](screenshots/setup-ready-v2.png)

Use **Back to Setup**, **Esc** or the gamepad’s **B** to return without starting a build. These Windows screenshots show a local development build before disc selection (`--setup-hd-shot`) and after restoring an installation with a verified CHD pack (`--setup-shot`). The preview label identifies this local test.

**For movies**, choose **HD Cinematics** on this same page. [Preview the intro](cinematics.md) before building the full set. Movie builds have their own tools, space requirements and **Playback** setting.

## Choose what you hear and see

| Setting | Result |
| --- | --- |
| Picture → Original | Standard textures and filtering. Resolution, widescreen and MSAA remain independent. |
| Picture → Refined | Smooths magnified effects and text, and improves the presentation of enlarged movies. No pack needed. |
| Picture → HD Pack | Refined plus 4× arena and portrait art and 2× fighter, effect and interface sheets. |
| HD Sound → Off | Original sound path. |
| HD Sound → On (48 kHz) or Filter Only | Reconstruct voices and effects at play time. The stereo mix, including music and movie sound, plays at 48 kHz. |
| HD Sound → Disc Pack | Use the 812 locally prepared 48 kHz recordings. The live filter still covers any missing recording. |
| HD Sound → Local Pack | Appears when a separate [private sound pack](sound.md#local-sound-packs) is available. |

Both settings start at **Original** and **Off**. Building the packs selects both for the next save. To disable them, reopen **OpenMKGold-Setup**, select the settings you want and press **Play**. Switching them off leaves your files intact. To reselect both, choose **HD Packs / Ready → Use Both HD Packs**. They work with all four modes. **Classic** and **Enhanced** control gameplay. You can pick either set of rules with any of these settings. Your opponent can choose different picture and sound options online.

[Compare Original, Refined and HD Pack at the same resolution](screenshots/comparison/README.md#original-vs-refined-picture) on the roster, at the main menu, during Cyrax’s net throw and in The Prison.

## Same frame with and without the HD pack

Open either picture at full size. Both runs used Native Enhanced at 1280×960 with Refined filtering. We kept the scripted inputs, camera and display settings identical. The optional pack replaces textures and recordings. All 3,660 recorded game states matched.

| Refined | Refined with HD Pack |
| --- | --- |
| ![Cyrax and Baraka with the original versus artwork](screenshots/enhanced/versus-standard.png) | ![The same versus portraits with the disc filter](screenshots/enhanced/versus-hd-v2.png) |
| ![The station on the standard 512-pixel page](screenshots/enhanced/drowned-line-standard.png) | ![The station with the 2048-pixel master](screenshots/enhanced/drowned-line.png) |

Look at the edge of Cyrax's visor and the shadows around Baraka's teeth. The filter sharpens details already in Gold. The much bigger change in the clock comes from using our full-size station artwork. See [capture notes and inputs](screenshots/enhanced/README.md#drowned-line-and-cinder-row).

## What gets extracted

The native player verifies the original executable and checks the contents of 149 image containers and 25 sound banks against the [US disc recipe](../recipes/hd-v2.json). It reads one source file at a time and checks it again during conversion. The two packs are prepared together in a temporary folder, then installed as `game/hd-v2` when complete.

- **Textures** go to `game/hd-v2/textures`. The player checks the content key of each [texture](play.md#texture-packs) at draw time. If the pixels change during play, such as a costume recolour or a live effect, it keeps the game image unless a replacement matches. Both scales preserve the silhouette and the colour hidden in transparent padding, which prevents a blue seam in the steam at The Prison.
- **Sound** goes to `game/hd-v2/sounds`. The recipe decodes 798 distinct recordings, assembles 14 extra voice and fight cues from the original banks, and resamples all 812 to mono PCM16 at 48 kHz. Each file keeps its original duration to within half an output sample. The player still handles stereo placement, pitch, and timing.
- **Movies** use the disc by default. Refined improves colour sampling in the native decoder and scales enlarged frames at playback in both engines. The separate [HD Cinematics](cinematics.md) recipe stores 3x video locally. Both options keep the original cadence and aspect ratio. Music and the movie soundtrack always come from the disc.

These enhancements work with detail already present on the disc. The separate [FlashSR sound recipe](../tools/hd_sound/README.md) estimates additional high frequencies on a machine with the required software. It is optional and never runs in Setup.

## How the larger images are made

**Arenas and close-ups.** The [filter](../engine/hd_sample.h) measures contrast around each texel, brings out local detail and interpolates along edges. The change per channel is limited to 15 out of 255. Faces get a lighter setting than floors and walls. The filter leaves isolated flecks and transparent neighbours alone. It cannot recover details absent from the source. The game keeps the original 2× path for the 113 remaining sheets.

**Drowned Line and Cinder Row** share one new painting. Both engines use the same 512×512 drawing page. The optional resource is the 2048×2048 master, keyed to that page. It occupies one of the 52 larger slots. The [generator](../tools/zone_art.py) needs only the original OpenMKGold painting and Python’s standard library when building the player. Players need only their own Gold disc and the launcher.

**How we checked the filter.** A local comparison used 16 corresponding arena tiles in Gold and an earlier Dreamcast build. At the reference size, mean luminance structural similarity rose from 0.86592 to 0.87210, improving on all 16 pairs. These samples helped tune the filter and are not independent validation. No prototype pixels, weights, files or paths are part of the recipe.

## Troubleshooting and updates

- **Verification fails.** Check your disc revision and, for GDI, every track. The full recipe checks more data than **Verify Disc**. Select **Setup Log** for the last attempt. Keep personal paths and game files private.
- **Missing pack.** If `game/hd-v2` is missing, the player uses the disc textures and live sound filter for that session. Your saved settings remain intact. Reopen Setup and choose **Build HD Packs** to recreate the folder.
- **Incomplete pack.** If only part of `game/hd-v2` is missing, close the game and move that folder somewhere safe before rebuilding. Setup leaves existing files alone. A failed or interrupted build does not replace a working installation. If space is tight, you can play without the packs.
- **After an update.** Enabled packs rebuild from your disc in the new installation. Leave space for both installs. Disabled packs stay in the old installation. The v1.3.0 updater expects `game/hd-v1`, so an upgrade through that launcher can have current content in that folder. Check the paths in `game/options.txt` and the first line of `complete.txt`. A current pack says `HD 2`. Keep the actual folder name when using the commands below. See [updates](updates.md).
- **Custom paths.** Setup manages the two paths above. Keep custom textures and recordings in separate folders. If you manually added `--textures` or `--sound-pack` to `game/options.txt`, remove that custom line to return to a fully stock configuration.

## Reproducing and checking a build

The normal GUI and the optional commands below use the same native builder. From an extracted package, `OpenMKGold.exe --configure "PATH-TO-DISC.chd" --hd-packs-v2` verifies the image, builds the packs and saves Native Enhanced without starting the game. On Linux and macOS use `./OpenMKGold`. Add one of `--classic`, `--recomp-enhanced` or `--recomp-original` to choose another mode.

For an independent check, run `python tools/hd_recipes.py "PATH-TO-DISC.chd" --pack game/hd-v2`. Windows packages include `python/python.exe`. Omit `--pack` to check only the source image. The tool compares the disc contents, the exact sets of output names, PNG dimensions and chunk checksums, and WAV headers and durations. It cannot judge how a texture looks or a recording sounds.

Add `--exact` to compare every output byte with the Windows reference build. Run the following in the extracted Windows folder.

```text
python\python.exe -I -B tools\hd_recipes.py "PATH-TO-DISC.chd" --pack game\hd-v2 --exact
```

The new reference includes 165 texture sheets, 812 recordings and `complete.txt`. A different PNG encoder can produce a different file with the same pixels. Omit `--exact` to check the input inventory, texture names, exact 4× subset, dimensions, checksums and sound formats independently.

The [recipe](../recipes/hd-v2.json) contains metadata only. For each input group, sort by uppercase filename, concatenate the binary SHA-256 digests, and take the SHA-256 of that sequence. Output inventories use SHA-256 over the sorted filenames with one LF after every name. The [native builder](../engine/hd_assets.c) uses the [compiled catalog](../engine/hd_catalog.h). See [texture processing](../engine/hd_images.c) and [sound processing](../engine/hd_audio.c) for the actual conversion steps.

The project distributes code, checksums and instructions. Keep generated PNGs and WAVs in your own installation. They contain game data.
