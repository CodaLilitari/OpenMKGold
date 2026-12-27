# Optional high-frequency sound reconstruction

For the regular **Disc Pack**, use [Build HD Packs in Setup](../../docs/hd-packs.md). It works offline without a model or compiler. This separate recipe is for people who want to experiment with estimated detail above the source band. Use **HD Sound → Local Pack** to listen to its output.

## Before you begin

Use your own US V1.006 CHD or GDI with all tracks. The builder checks the 25 original sound banks, assembles 14 extra cues from those banks with the game's C code and verifies the cue hashes. You should see **1,510 entries** including the extra cues, **812 distinct recordings** and **41,782,968 output frames**.

Build in a private folder outside any Git checkout. Keep the generated files on your own computer. The download includes no recordings, inference software or model weights. This script does not fetch them or send anything to a server.

For the optional model step you need a C11 compiler, your own Python environment with NumPy, SciPy, python-soxr and the upstream inference dependencies, and local copies of the following files. Check upstream usage terms before using the model.

- [FlashSR inference source at the tested revision](https://github.com/jakeoneijk/FlashSR_Inference/tree/2292814a7ef74f61a5479c8d96e653d2f90f369d)
- [The matching three checkpoints](https://huggingface.co/datasets/jakeoneijk/FlashSR_weights/tree/5701dea5f6a45ed964f5cb5b9280b3a1f9b39882) together in one directory. Use `student_ldm.pth`, `sr_vocoder.pth` and `vae.pth`. The builder checks their SHA-256 values before loading weights.

The test environment used Linux, CUDA, Python 3.14, PyTorch 2.15.0+cu132, SciPy 1.18.1 and python-soxr 1.2.0. Use a full Python environment for this experiment. The Windows updater's embedded interpreter is meant for the updater and the dependency-free disc checks.

## Build and verify

The example below uses a POSIX shell and paths to the source tree or extracted package (`ROOT`), disc image (`DISC`), trusted FlashSR checkout (`FLASH`), weights directory (`WEIGHTS`) and a writable private directory (`WORK`). Set them to absolute paths. Activate the Python environment first. The C helper reads the four original speech banks through standard input and emits length-prefixed mono buffers to the builder.

```sh
mkdir -p "$WORK"
cd "$WORK"
export PYTHONDONTWRITEBYTECODE=1 HF_HUB_OFFLINE=1 TRANSFORMERS_OFFLINE=1
export OMP_NUM_THREADS=1 MKL_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
TOOLS="$ROOT/tools/hd_sound"
cc -std=c11 -O2 -I"$ROOT/native" -I"$ROOT/katana-recomp/runtime/include" "$TOOLS/cues.c" -o cues
python "$TOOLS/inventory.py" "$DISC" --cues ./cues
python "$TOOLS/upscale.py" "$DISC" --cues ./cues --flashsr "$FLASH" --weights "$WEIGHTS" --out private
python "$TOOLS/upscale.py" "$DISC" --cues ./cues --out private --verify
python "$ROOT/tools/check_sound_pack.py" "$DISC" --pack private/sounds-hd --complete
```

Start with a few samples by adding `--only MENU/16,MENU/76,FX/30,ROBOT/0,ROBOT/1` to the generation command. Rerun without that argument to finish the inventory. Use `--device cpu` for a slower CPU pass. Use one worker per output directory. On restart the script checks each completed file against its local receipt in `pack.jsonl`. A changed builder needs a new folder.

With the game closed, copy the finished `private/sounds-hd` folder into the installation's `game` directory. Keep any existing private pack somewhere safe first. Open **OpenMKGold-Setup**, select **HD Sound → Local Pack** and press **Play**. **Filter Only** uses the live filter. **Disc Pack** uses the standard offline result. **Off** restores original playback.

## How it works

Original ADPCM or assembled PCM supplies the low band. The base signal uses SoXR VHQ at 48 kHz. Each recording keeps its duration rounded once to the nearest frame. A centred 513-tap filter keeps the model's contribution above the input Nyquist frequency. The recipe limits it to 16% of dry RMS before local fades, suppresses noise in pauses, overlaps long segments and protects peaks. The result is an estimate of missing high frequencies. It cannot recover the studio master. Seeds come from the original PCM. Different hardware and libraries may produce different file hashes.

Music and movie streams stay on the disc. The game resamples the final stereo mix at playback. Neither enters the model.
