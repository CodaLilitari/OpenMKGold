#!/usr/bin/env python3
"""Optional NVIDIA VFX and Real-ESRGAN pass for the MK Gold movie recipe.

This module is loaded only to build missing Hybrid movies. Make the local
interpreter, SDK and weights available as described in docs/cinematics.md.
Requires CUDA-enabled PyTorch, NumPy, OpenCV and NVIDIA VFX.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from __future__ import annotations

from contextlib import ExitStack
from hashlib import sha256
import os
from pathlib import Path
import subprocess
import sys
import time

if __name__ == "__main__":
    # The bundled Python can delegate this particular job to an isolated
    # environment. Already verified movies don't require any GPU imports.
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import movie_pack
    raise SystemExit(movie_pack.main(in_studio=True))

import cv2 as cv
import numpy as np
import torch
from torch import nn
from torch.nn import functional as F

TARGET = (960, 720)
SOURCE = (320, 240)
WEIGHTS = {
    "realesr-general-x4v3.pth": "8dc7edb9ac80ccdc30c3a5dca6616509367f05fbc184ad95b731f05bece96292",
    "realesr-general-wdn-x4v3.pth": "1641f8c4464b9f097c9fdda5589273713f67cf59f3d909e0bd688f0cee269dca",
}


class General(nn.Module):
    """Small 4x convolutional network matching the two general-x4v3 state dicts."""
    def __init__(self):
        super().__init__()
        layers = []
        for level in range(33):
            layers.extend([nn.Conv2d(64 if level else 3, 64, 3, padding=1), nn.PReLU(64)])
        self.body = nn.Sequential(*layers, nn.Conv2d(64, 48, 3, padding=1))

    def forward(self, image):
        return F.pixel_shuffle(self.body(image), 4) + F.interpolate(image, scale_factor=4, mode="nearest")


def model():
    base = Path(os.environ.get("MKG_MOVIE_MODELS", ""))
    if not base.is_absolute():
        raise ValueError("Set MKG_MOVIE_MODELS to the directory of both Real-ESRGAN weights")
    states = []
    for filename, expected in WEIGHTS.items():
        path = base / filename
        with path.open("rb") as src:
            if path.stat().st_size > 12 * 1024**2 or sha256(src.read()).hexdigest() != expected:
                raise ValueError(f"Wrong weights for {filename}")
            src.seek(0)
            state = torch.load(src, map_location="cpu", weights_only=True)
            states.append(state.get("params_ema", state.get("params", state)))
    net = General()
    net.load_state_dict({k: torch.lerp(states[1][k], w, 0.70) for k, w in states[0].items()})
    return net.half().eval().to(device="cuda", memory_format=torch.channels_last)


def blur(image, sigma):
    return cv.GaussianBlur(image, (0, 0), sigma)


def mix(a, b, weight):
    mask = cv.resize(weight.astype(np.float32), TARGET, interpolation=cv.INTER_LINEAR)
    return cv.blendLinear(a, b, 1.0 - mask, mask)


def temporal(frame, before, after, flow, grid):
    """Low-contrast cleanup for the intro. Keep new rain, flashes and cuts."""
    base = frame.astype(np.float32)
    gray = cv.cvtColor(frame, cv.COLOR_RGB2GRAY)
    delta = np.zeros_like(base)
    total = np.ones((*gray.shape, 1), np.float32)
    detail = np.abs(gray.astype(np.float32) - blur(gray, 1.25))
    transient = np.zeros_like(detail)
    for other in (before, after):
        if other is None:
            continue
        luma = cv.cvtColor(other, cv.COLOR_RGB2GRAY)
        if cv.absdiff(gray, luma).mean() > 17:
            continue
        displacement = flow.calc(gray, luma, None)
        aligned = cv.remap(other, grid + displacement, None, cv.INTER_LINEAR,
                           borderMode=cv.BORDER_REPLICATE)
        diff = aligned.astype(np.float32) - base
        err = np.max(np.abs(diff), axis=2)
        transient = np.maximum(transient, err)
        weight = (0.77 * np.exp(-((err / 17) ** 2 + (blur(err, 1.5) / 15) ** 2)))[..., None]
        delta += weight * diff
        total += weight
    # Relax temporal correction locally instead of blurring fine, brief highlights.
    change = np.clip((transient - 4) / 13, 0, 1) * np.clip(detail / 9, 0, 1)
    light = np.clip((gray.astype(np.float32) - 184) / 54, 0, 1)
    protect = np.maximum(light, change)
    adjusted = base + (0.45 * (1.0 - protect))[..., None] * delta / total
    return adjusted.round().clip(0, 255).astype(np.uint8), protect


class Studio(ExitStack):
    """One GPU context across films. No temporal state crosses a movie boundary."""
    def __enter__(self):
        super().__enter__()
        try:
            cv.setNumThreads(1)
            torch.set_num_threads(1)
            if not torch.cuda.is_available():
                raise ValueError("This interpreter has no CUDA device")
            sdk = os.environ.get("MKG_MOVIE_VFX")
            if sdk:
                folder = Path(sdk)
                if not folder.is_absolute() or not (folder / "nvvfx").is_dir():
                    raise ValueError("Set MKG_MOVIE_VFX to the directory containing nvvfx")
                sys.path.insert(0, str(folder))
                libs = folder / "nvvfx" / "libs"
                if os.name == "nt" and libs.is_dir():
                    self.enter_context(os.add_dll_directory(str(libs)))
            from nvvfx import VideoSuperRes
            self.net = model()
            self.vsr = self.enter_context(VideoSuperRes(quality=VideoSuperRes.QualityLevel.ULTRA))
            self.vsr.output_width, self.vsr.output_height = TARGET
            self.vsr.load()
            self.flow = cv.DISOpticalFlow_create(cv.DISOPTICAL_FLOW_PRESET_FAST)
            self.grid = np.stack(np.meshgrid(np.arange(320), np.arange(240)), -1).astype(np.float32)
            return self
        except BaseException:
            self.close()
            raise

    @torch.inference_mode()
    def picture(self, name, frame, before, after, last):
        if frame.max() <= 1:
            return cv.resize(frame, TARGET, interpolation=cv.INTER_NEAREST)
        # Static background patches retain the same pixels even under moving text.
        if before is not None and np.array_equal(before, frame):
            return last
        if name == "MVINTRO.SFD":
            clean, preserve = temporal(frame, before, after, self.flow, self.grid)
        else:
            clean, preserve = frame, 0
        rgb = torch.from_numpy(clean.copy()).to("cuda", torch.float32).permute(2, 0, 1).contiguous().div_(255)
        vsr = torch.from_dlpack(self.vsr.run(rgb).image).clone()
        sr = self.net(rgb[None].half().contiguous(memory_format=torch.channels_last))[0]

        def rgb8(x):
            return x.mul(255).round_().clamp_(0, 255).byte().permute(1, 2, 0).contiguous().cpu().numpy()

        large = cv.resize(rgb8(sr), TARGET, interpolation=cv.INTER_AREA)
        luma = cv.cvtColor(clean, cv.COLOR_RGB2GRAY)
        edge = cv.morphologyEx(luma, cv.MORPH_GRADIENT, np.ones((3, 3), np.uint8))
        edges = blur(edge.astype(np.float32), 1.4)
        base, gain = (0.20, 0.23) if name == "MVMIDWAY.SFD" else (0.13, 0.35)
        weight = base + gain * edges / (edges + 24)
        bright = cv.dilate(luma, np.ones((11, 11), np.uint8))
        weight += (0.54 - weight) * blur(np.clip((bright.astype(np.float32) - 202) / 41, 0, 1), 3)
        result = mix(rgb8(vsr), large, weight)
        down = cv.resize(result, SOURCE, interpolation=cv.INTER_AREA)
        bias = blur(cv.subtract(clean, down, dtype=cv.CV_16S), 1.26).clip(-5, 5)
        result = cv.add(result, cv.resize(bias, TARGET), dtype=cv.CV_8U)
        # Original glyphs, not a guessed letter shape. Include their immediate surround.
        reference = cv.resize(frame, TARGET, interpolation=cv.INTER_CUBIC)
        if name.startswith("MVBIO"):
            matte = (frame.min(axis=2) > 141).astype(np.float32)
            matte[:, :79] = 0
            matte = cv.dilate(matte, np.ones((3, 3), np.uint8))
            preserve = np.clip(blur(matte, 0.70) * 1.6, 0, 1)
        if np.isscalar(preserve):
            result = cv.addWeighted(result, 0.86, reference, 0.14, 0)
        else:
            strength = 0.86 if name.startswith("MVBIO") else 0.52
            result = mix(result, reference, 0.14 + strength * preserve)
        if last is not None:
            same = cv.dilate(cv.absdiff(frame, before).max(axis=2), np.ones((5, 5), np.uint8)) == 0
            mask = cv.resize(same.astype(np.uint8), TARGET, interpolation=cv.INTER_NEAREST)
            cv.copyTo(last, mask, result)
        return result

    def convert(self, ff, decode, encode, item, source, stream, work, progress, check):
        read = [*ff, *decode, "-threads", "1", "-fps_mode", "passthrough", "-pix_fmt", "rgb24",
                "-f", "rawvideo", "pipe:1"]
        write = [*ff, "-threads", "1", "-filter_threads", "1", "-f", "rawvideo",
                 "-video_size", "960x720", "-pixel_format", "rgb24", "-framerate", "30",
                 "-i", "pipe:0", "-an", "-vf", "scale=out_color_matrix=bt601:out_range=tv", *encode]
        hidden = getattr(subprocess, "CREATE_NO_WINDOW", 0)
        with ExitStack() as stack:
            log = stack.enter_context((work / "video.log").open("w+b"))

            def start(cmd, inp, out):
                child = subprocess.Popen(cmd, stdin=inp, stdout=out, stderr=log, creationflags=hidden)
                stack.enter_context(child)
                stack.callback(lambda: child.kill() if child.poll() is None else None)
                return child

            source_proc = start(read, source, subprocess.PIPE)
            encoder = start(write, subprocess.PIPE, stream)

            def get_frame():
                data = source_proc.stdout.read(320 * 240 * 3)
                if not data:
                    return None
                return np.frombuffer(data, np.uint8).reshape(240, 320, 3)

            started = last_progress = time.monotonic()
            try:
                last = before = None
                frame = get_frame()
                for index in range(item["frames"]):
                    check()
                    if frame is None:
                        raise RuntimeError(f"Empty input at picture {index}")
                    following = get_frame()
                    last = self.picture(item["movie"], frame, before, following, last)
                    encoder.stdin.write(memoryview(last))
                    before, frame = frame, following
                    now = time.monotonic()
                    if now - last_progress > 1:
                        last_progress = now
                        progress(index + 1, "RTX")
                    if now - started > 7200:
                        raise TimeoutError("Timed out restoring this movie")
                encoder.stdin.close()
                if frame is not None or source_proc.wait(timeout=60) or encoder.wait(timeout=120):
                    raise RuntimeError("Unexpected input or encoder failure")
            except Exception:
                log.seek(0)
                print(log.read(1024).decode(errors="replace"), flush=True)
                raise
