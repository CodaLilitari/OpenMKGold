#!/usr/bin/env python3
"""Make an optional, private, 48 kHz pack for the recordings on your disc.

For a high-band pass, point this at a trusted local FlashSR checkout and
weights. Never downloads models, reads tracks or modifies the disc. Use a
separate output directory outside the checkout. Dependencies for this
offline tool only: numpy, scipy, soxr and the upstream model's environment.

SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from __future__ import annotations

import argparse
import functools
from hashlib import sha256
import io
import json
from pathlib import Path
import sys
import time
import wave

import numpy as np
from scipy import ndimage, signal
import soxr

from inventory import inventory, Recording

RATE = 48000
WINDOW = 245760
HANDLE = 9600
MODELS = {
    "student_ldm.pth": "f5c373b8748327d69b923c3f2de802a2f5b07f3ede01a1c528a4e5f92ce34ff3",
    "sr_vocoder.pth": "3c3f030afc1cbf5d6c555cb5b895fdf61806e1237da19318f3d6a846943c0af3",
    "vae.pth": "7dbbea1f52832625a899344bfa91d48e7fd9499db95cf0b8e6d1ee065c3f4e09",
}


def decode(rec: Recording):
    """Yamaha ADPCM, matching kr_mixer_decode_adpcm, or a game-built cue."""
    if rec.pcm:
        return np.frombuffer(rec.data, dtype="<i2")
    scales = (230, 230, 230, 230, 307, 409, 512, 614)
    x, step = 0, 127
    pcm = np.empty(rec.samples, dtype=np.int16)
    j = 0
    for byte in rec.data:
        for c in (byte & 15, byte >> 4):
            change = (2 * (c & 7) + 1) * step // 8
            x = max(-32768, min(32767, x - change if c & 8 else x + change))
            step = max(127, min(24576, step * scales[c & 7] // 256))
            pcm[j] = x
            j += 1
    return pcm


def base_signal(pcm, rate, frames):
    dry = soxr.resample(pcm.astype(np.float64) / 32768.0, rate, RATE, quality="VHQ")
    if abs(len(dry) - frames) > 1:
        raise ValueError("Unexpected output duration")
    return np.pad(dry[:frames], (0, max(0, frames - len(dry))))


def digest(path):
    h = sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def load_model(repo, weights, device):
    paths = [weights / name for name in MODELS]
    for path in paths:
        if digest(path) != MODELS[path.name]:
            raise ValueError(f"Unexpected model digest for {path.name}")
    sys.path.insert(0, str(repo.resolve()))
    import torch
    from FlashSR.FlashSR import FlashSR

    torch.set_num_threads(1)
    if device == "cuda" and not torch.cuda.is_available():
        raise RuntimeError("CUDA is unavailable. Specify --device cpu for a slower offline run.")
    print(f"Loading local weights on {device}, torch {torch.__version__}", flush=True)
    original_load = torch.load
    try:
        # Keep the original files mapped read-only and never deserialize arbitrary objects.
        torch.load = functools.partial(original_load, map_location="cpu", weights_only=True, mmap=True)
        model = FlashSR(*map(str, paths)).eval().to(device)
    finally:
        torch.load = original_load

    @torch.inference_mode()
    def predict(window, cutoff, seed):
        torch.manual_seed(seed)
        x = torch.from_numpy(window.astype(np.float32))[None].to(device)
        y = model(x, lowpass_input=True, lowpass_cutoff_freq=cutoff)[0].float().cpu().numpy()
        if y.shape != (WINDOW,) or not np.isfinite(y).all():
            raise ValueError("Unexpected model output")
        return y.astype(np.float64)

    return predict


def rms(x):
    return float(np.sqrt(np.mean(x * x)))


def db(ratio):
    return round(20.0 * np.log10(max(float(ratio), 1e-9)), 3)


def estimate(dry, rate, seed, predict):
    """One centred call per clip, or overlapping calls for long clips."""
    peak = float(np.max(np.abs(dry)))
    if peak < 1e-4:
        return np.zeros_like(dry)
    size = WINDOW - 2 * HANDLE
    count = 1 + max(0, (len(dry) - size + size // 2 - 1) // (size // 2))
    starts = np.linspace(0, max(0, len(dry) - size), count).round().astype(int)
    total = np.zeros_like(dry)
    weights = np.zeros_like(dry)
    cutoff = round(rate * 0.46)
    for i, start in enumerate(starts):
        length = min(len(dry), size)
        pad = (WINDOW - length) // 2
        x = np.zeros(WINDOW)
        x[pad:pad + length] = dry[start:start + length] * (0.68 / peak)
        y = predict(x, cutoff, seed + i)[pad:pad + length] * (peak / 0.68)
        # Taper only where there is another prediction to blend with.
        w = np.ones(length)
        fade = min(2 * HANDLE, length // 4)
        if i:
            w[:fade] = np.sin(np.linspace(0, np.pi / 2, fade)) ** 2
        if i + 1 < count:
            w[-fade:] = np.cos(np.linspace(0, np.pi / 2, fade)) ** 2
        total[start:start + length] += w * y
        weights[start:start + length] += w
    return total / weights


@functools.lru_cache(None)
def high_band(rate):
    # The native 11,025 Hz clips contain useful detail up to 5.5 kHz.
    # Leave that region to the original. The passband tapers out below 20 kHz.
    return signal.firwin(513, (rate * 0.5 + 195, 18200), window=("kaiser", 9),
                         pass_zero=False, fs=RATE)


def envelope(x):
    p = ndimage.uniform_filter1d(x * x, 385, mode="constant")
    return np.sqrt(np.maximum(ndimage.uniform_filter1d(p, 193, mode="constant"), 0))


def enhance(dry, pred, rate):
    """Add estimated detail only, keeping the original timing, tone and dynamics."""
    high = signal.fftconvolve(pred, high_band(rate), mode="same")
    base = max(rms(dry), 1e-10)
    match = min(4.0, base / max(rms(pred), 1e-10))
    high *= min(0.78 * match, 0.16 * base / max(rms(high), 1e-10))
    env = envelope(dry)
    gain = np.minimum(1.0, 0.36 * env / (envelope(high) + 1e-8))
    # Never let flat model noise fill a pause or start the sample early.
    gain *= np.clip((env / base - 0.006) / 0.044, 0, 1)
    gain = ndimage.uniform_filter1d(gain, 145, mode="constant")
    edge = min(144, len(dry) // 2)
    ramp = np.sin(np.linspace(0, np.pi / 2, edge)) ** 2
    gain[:edge] *= ramp
    gain[-edge:] *= ramp[::-1]
    return dry + high * gain


def protect(x):
    """Transparent below -1.4 dBFS. Smooth, short gain dips at intersample peaks."""
    peak = ndimage.maximum_filter1d(abs(x), 241, mode="constant")
    exceed = np.maximum(0, peak - 0.85)
    ceiling = 0.85 + 0.135 * exceed / (0.135 + exceed)
    mult = np.minimum(1.0, ceiling / np.maximum(peak, 1.0e-9))
    return x * ndimage.uniform_filter1d(mult, 235, mode="nearest")


def encode(audio):
    if not np.isfinite(audio).all() or np.max(abs(audio)) >= 1.0:
        raise ValueError("Clipping or invalid output")
    buffer = io.BytesIO()
    with wave.open(buffer, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(np.rint(audio * 32768.0).clip(-32768, 32767).astype("<i2").tobytes())
    return buffer.getvalue()


def make(rec, predict, earlier):
    pcm = decode(rec)
    digest_pcm = sha256(pcm.astype("<i2", copy=False).tobytes()).hexdigest()
    similar = earlier.get((digest_pcm, rec.rate))
    if similar:
        output, metrics = similar
        return output, dict(metrics, reused=True)
    dry = base_signal(pcm, rec.rate, rec.frames)
    pred = estimate(dry, rec.rate, int(digest_pcm[:8], 16), predict)
    enhanced = enhance(dry, pred, rec.rate)
    result = protect(enhanced)
    base = max(rms(dry), 1e-9)
    metrics = {"source_pcm_sha256": digest_pcm, "src_frames": rec.samples, "rate": rec.rate,
               "frames": len(result), "level_change_db": db(rms(result) / base),
               "peak_dbfs": db(max(abs(result))), "new_band_db": db(rms(enhanced - dry) / base),
               "input_dbfs": db(base), "reused": False}
    output = encode(result)
    if not rec.pcm:
        earlier[digest_pcm, rec.rate] = (output, metrics)
    return output, metrics


def check_folder(folder):
    folder = folder.resolve()
    if any((p / ".git").exists() for p in (folder, *folder.parents)):
        raise ValueError("Choose a private output directory outside of source control")
    folder.mkdir(parents=True, exist_ok=True)
    return folder


def run(args):
    records = inventory(args.disc, args.cues)
    if args.only:
        choices = set(args.only.split(","))
        unknown = choices.difference(n for r in records for n in r.names)
        if unknown:
            raise ValueError(f"Unknown recordings: {sorted(unknown)}")
        records = [r for r in records if choices.intersection(r.names)]
    folder = check_folder(args.out)
    destination = folder / "sounds-hd"
    if destination.is_symlink() or destination.resolve().parent != folder:
        raise ValueError("Use a real output directory")
    destination.mkdir(exist_ok=True)
    manifest = folder / "pack.jsonl"
    if manifest.is_symlink() or manifest.resolve().parent != folder:
        raise ValueError("Unexpected manifest path")
    script = Path(__file__).resolve()
    revision = sha256("".join(digest(path) for path in (
        script, script.with_name("inventory.py"), script.parents[1] / "check_sound_pack.py"
    )).encode("ascii")).hexdigest()
    done = {}
    if manifest.exists():
        for line in manifest.read_text(encoding="utf-8").splitlines():
            item = json.loads(line)
            if item["builder"] != revision:
                raise ValueError("Builder has changed. Use a new output folder.")
            done[item["key"]] = item
    pending = []
    for r in records:
        target = destination / f"{r.key}.wav"
        if target.is_symlink() or target.resolve().parent != destination:
            raise ValueError("Unexpected pack path")
        if target.exists():
            if (r.key not in done or target.stat().st_size != 44 + 2 * r.frames
                    or digest(target) != done[r.key]["wav_sha256"]):
                raise ValueError(f"Unrecognized existing recording {target.name}")
        else:
            pending.append(r)
    if args.verify:
        if pending:
            raise ValueError(f"{len(pending)} recordings missing")
        print(f"Verified {len(records)} clip hashes and sizes")
        return
    print(f"{len(pending)} of {len(records)} files to process", flush=True)
    if not pending:
        return
    predict = load_model(args.flashsr, args.weights, args.device)
    earlier = {}
    start = time.monotonic()
    with manifest.open("a", encoding="utf-8") as f:
        for i, rec in enumerate(pending, 1):
            audio, numbers = make(rec, predict, earlier)
            target = destination / f"{rec.key}.wav"
            item = dict(numbers, names=rec.names, key=rec.key, wav_sha256=sha256(audio).hexdigest(),
                        builder=revision)
            f.write(json.dumps(item, sort_keys=True) + "\n")
            f.flush()
            with target.open("xb") as out:
                out.write(audio)
            if i <= 4 or i % 25 == 0 or i == len(pending):
                print(f"{i}/{len(pending)} after {time.monotonic()-start:.1f}s, {rec.names[0]}, "
                      f"{rec.frames} frames, added detail {item['new_band_db']:.1f} dB", flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("disc", type=Path)
    p.add_argument("--cues", type=Path, help="Path to local compiled cues.c")
    p.add_argument("--flashsr", type=Path, help="Local FlashSR_Inference checkout")
    p.add_argument("--weights", type=Path, help="Folder with three official checkpoints")
    p.add_argument("--out", type=Path, required=True, help="Private working folder outside any checkout")
    p.add_argument("--device", choices=("cuda", "cpu"), default="cuda")
    p.add_argument("--only", help="Comma-separated bank/index labels for testing")
    p.add_argument("--verify", action="store_true", help="Verify file hashes without loading the model")
    args = p.parse_args()
    if not args.verify and (not args.flashsr or not args.weights):
        p.error("Both --flashsr and --weights are required to produce a pack")
    run(args)


if __name__ == "__main__":
    main()
