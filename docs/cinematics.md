# HD Cinematics

[One-time setup](play.md#one-time-setup) · [Textures and sound](hd-packs.md) · [Updates](updates.md)

**Available since [OpenMKGold v1.3.0](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.3.0).** You can turn the 46 movies on your own disc into 960×720 videos for all four Play modes. The disc still supplies the audio. Movie building is optional.

Start with **Portable → Preview Intro**. You can compare both pictures while the intro plays. If you like the result, build the remaining movies. Play normally with the disc at any point by setting **Playback** to **Disc**.

![HD Cinematics with Portable selected for the build and Disc selected for playback](screenshots/setup-movies.png)

## Try one movie

1. Open **OpenMKGold-Setup**, or start **OpenMKGold** for the first time. Choose your US V1.006 (Rev 1) image. Keep the tracks with a GDI.
2. Choose **Build HD Packs → HD Cinematics**. You can leave textures and sound alone. For a shortcut directly to this page, start OpenMKGold with `--cinematics`.
3. Leave **Recipe** on **Portable**. If you already have FFmpeg on your PATH, skip **Get FFmpeg**. Otherwise choose **Get FFmpeg**, review the download prompt and accept it if you want the tool. See [Using local tools](#using-local-tools) for offline setup.
4. Choose **Preview Intro**. Setup verifies the original, builds one movie and opens it in the native player. **Hold Space or the bottom face button** to see the disc picture. Release to see HD again. The sound and action keep going. **Enter**, **Start** or **Esc** returns to Setup.
5. **Playback** controls normal play, independently of **Recipe**. The preview alone leaves that setting unchanged. To use the HD intro in the game, choose **Portable** under **Playback**, then **Back to HD Packs → Back to Setup → Play** to save. Any movie you haven’t built yet still plays from the disc.

![The original picture and both recipes during the same frame of the intro](screenshots/comparison/cinematics.png)

For a revealing comparison, watch the rain and the edge of Raiden's hat about 32 seconds into the intro. The picture is still based on the same low-resolution recording. It can look cleaner without recovering all the original detail.

## Build, stop and resume

Choose **Build All 46** or **Resume Build**. When all files are present, **Check and Use All** verifies them and repairs damaged movies it recognizes. The builder reads the two studio logos, intro, 22 bios and 21 endings from your image. It checks each source and existing output, so it can reuse an intro you already tried. **Stop and Keep Progress**, **Esc** or the right face button stops the build. Let Setup finish cleaning up. Only the movie in progress needs to start over.

When the build finishes, Setup selects that recipe for playback. Go **Back to HD Packs → Back to Setup**, then choose any **Play** button to save. Once a movie is built, the native C port and Recomp use the same local file. The computer playing it needs the original disc image but no encoder, model or RTX card. Online opponents can choose their own picture settings.

| Choice | What it does | What the builder needs |
| --- | --- | --- |
| **Disc** | Keeps the disc picture. **Picture → Refined** can still smooth enlarged frames live. | Nothing extra |
| **Portable** | Reduces compression blocks gently and scales edges on the CPU. | Python 3.10+ and FFmpeg |
| **RTX Hybrid** | Combines two upscalers. Uses adjacent frames for subtle cleanup in the intro and blends original lettering back into the bios. Some textures can look different. | The portable tools and a [local GPU environment](#optional-rtx-hybrid) |

Allow **2 GB free per recipe** for the movies, tools and temporary files. These are the measured video sizes from a Windows test with all 46 movies. Your results may vary.

| Recipe | Intro only | All 46 movies |
| --- | ---: | ---: |
| Portable | 41 MB | 822 MB |
| RTX Hybrid | 36 MB | 775 MB |

The Portable test took about 13 minutes, processing one movie at a time. Each recipe has a separate folder. Switching playback or turning HD off keeps completed movies.

## Using local tools

Both Windows packages include Python for the Portable builder. On Linux or macOS use Python 3.10 or later. To supply FFmpeg yourself, put a recent FFmpeg executable on your PATH or set `MKG_FFMPEG` to its full path before opening Setup. The recipe uses the MPEG-1 encoder and the deblock, blend, scale and CAS filters.

**Get FFmpeg** is optional. After confirmation, it downloads the matching [ImageIO FFmpeg 0.8.2 package from PyPI](https://pypi.org/project/imageio-ffmpeg/0.8.2/#files), checks the expected file size and SHA-256, and caches it in `game/movie-tools-v1/`. The download is up to 68 MB. Setup runs only the encoder from a temporary directory. It does not install a Python package system-wide. Setup tries your explicit `MKG_FFMPEG` path first, then the verified download, then FFmpeg on your PATH. The build itself needs no network connection. Your disc path, media and saved games stay local.

### Optional RTX Hybrid

This advanced recipe was tested on Windows x64 with an NVIDIA GeForce RTX 5070 Ti. Try Portable first if you don't already have GPU tools. Setup never installs a GPU driver, Python environment or model for you.

1. Use a separate Python environment with CUDA-enabled [PyTorch](https://pytorch.org/get-started/locally/), NumPy, [OpenCV](https://pypi.org/project/opencv-python/) and [NVIDIA VFX](https://pypi.org/project/nvidia-vfx/0.2.1.0/). The tested VFX bindings provide `nvvfx.VideoSuperRes` with the Ultra quality setting.
2. Set `MKG_MOVIE_PYTHON` to that environment's full Python executable path. If you keep the VFX bindings outside the environment, set `MKG_MOVIE_VFX` to the directory containing `nvvfx`.
3. Obtain the two original general-x4v3 weights from the [Real-ESRGAN release](https://github.com/xinntao/Real-ESRGAN/releases/tag/v0.2.5.0). Set `MKG_MOVIE_MODELS` to the full path of the directory containing both files. The builder checks both digests before loading the weights.
4. Reopen Setup, choose **RTX Hybrid** under **Recipe** and **Preview Intro**. If the tools are unavailable, choose **Portable** or **Disc**. Nothing is silently rebuilt with another recipe.

| Model filename | SHA-256 |
| --- | --- |
| `realesr-general-x4v3.pth` | `8dc7edb9ac80ccdc30c3a5dca6616509367f05fbc184ad95b731f05bece96292` |
| `realesr-general-wdn-x4v3.pth` | `1641f8c4464b9f097c9fdda5589273713f67cf59f3d909e0bd688f0cee269dca` |

## If something goes wrong

- **Movie missing or damaged.** The player uses the disc for that film. Run the same build again. If Setup reports an unrecognized file, move that file aside and retry. Never move the original disc files.
- **Low disk space.** Choose **Stop and Keep Progress**. When there is room, open the same installation and choose **Resume Build**. The local counter counts files present. The builder verifies their contents before reusing them.
- **No video tools.** Try **Get FFmpeg** or supply a local executable. If a tool fails, open **Setup Log** for details. Remove personal paths before sharing any error message.
- **Changing computer or version.** Keep the movie files private. [Updates](updates.md) can carry over verified movies and the playback choice. The tools cache stays in the old folder. To transfer manually, copy only your own `game/movies-v1/` and `game/movie-mode.txt` into a compatible installation with the same original disc.

## How the player keeps time

The [data-only catalog](../recipes/cinematics-v1.json) lists the size, SHA-256 and frame count for every SFD on the [US V1.006 disc](disc-notes.md). All addresses below refer to that release's `1ST_READ.BIN`, SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`, loaded at `0x8C010000`.

The [builder](../tools/movie_pack.py) verifies the boot file and each source before reading only the video packets. The movies stay **4:3 at 30 frames per second**, from 320×240 to 960×720. No frames are interpolated. The **44.1 kHz stereo ADX** track always comes from the disc. [HD Sound](sound.md) remains independent.

- [Native](../engine/movie.c) presents each picture on two consecutive 60 Hz ticks. It keeps the original picture decoder in step with the HD one. If a block fails, the same tick can still draw the disc picture.
- [Recomp](../native/mkg_recomp_movie.c) observes the original movie call at `0x8C05E7E0` and movie-active flag at `0x8C21F048`. The player continues running the disc routines, including the original skip logic. The presentation hook reads the stream at handle offset `+0x30` and its sample counter and rate at `+0x1E4` and `+0x1E8`. In the intro, matching the drawn disc pictures against decoded frames put the displayed picture one frame ahead of the nearest 1,470-sample tick. The hook uses that order and retires the movie when playback ends.
- Both players read `game/movie-mode.txt` and `game/movies-v1/{portable,hybrid}/NAME.SFD.mkgv`. The [shared reader](../native/mkg_cinema.c) checks profile, original digest, picture count, file length, and SHA-256 of the block index. It checks each 64 KiB of video before decoding. The builder runs the same decoder through the complete temporary file before publishing it locally.

A file begins with the eight bytes `MKGV1P\r\n` or `MKGV1H\r\n`, 32 original digest bytes, big-endian 32-bit frame and video byte counts, then the 32-byte index digest. The index contains a 32-byte digest per block of the following MPEG-1 elementary stream, including the sequence end. Treat the checksums as corruption checks. Use only your own locally generated files.

The Windows v1.4.0 launcher captured the Setup page above with `--setup-movies-shot` before selecting a disc. See [how the comparison was captured](screenshots/comparison/README.md#hd-cinematics) for the in-game preview.
