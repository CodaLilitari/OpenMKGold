"""Find a local encoder or explicitly fetch one private, pinned ImageIO wheel.

No code from the wheel is installed into Python. Retain just the verified
archive so future builds can extract one tool offline, under the game folder.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from __future__ import annotations

from contextlib import contextmanager
from hashlib import sha256
import os
from pathlib import Path
import platform
import shutil
import stat
import subprocess
import sys
import tempfile
import zipfile

HIDDEN = getattr(subprocess, "CREATE_NO_WINDOW", 0)
# Published sizes and digests at https://pypi.org/project/imageio-ffmpeg/0.8.2/#files
# Pin each filename, exact origin path, size and SHA-256 in the shipped source.
WHEELS = {
    ("darwin", "x64"): (
        26974745, "f9cbd6416cf0238f0e94167d91b3326b22d4588eeae1fd788c2e7cac9fc0c7c5",
        "9a/ba/3fec33193ac1ac28eb1a096d753955fa1db6cb09affc9eb935f3f6abbb2f/"
        "imageio_ffmpeg-0.8.2-py3-none-macosx_10_13_x86_64.whl",
    ),
    ("darwin", "arm64"): (
        22625837, "113f7c0b6ea4bbc67005ddb0d8b63ed27a35b01c13c79ea9c459442f627aa4f3",
        "dc/4d/6dd3d55215c69761ffcdd5042ac761cc8b70f2777f363e0e7850336523d0/"
        "imageio_ffmpeg-0.8.2-py3-none-macosx_12_0_arm64.whl",
    ),
    ("linux", "arm64"): (
        60956994, "adc2265a001ea60b92b11898c01e47a4d1f3ff8443d7d5992c8e907dbfe8da92",
        "1f/bb/215ed2738b3bc7ecfd2021d6017fcecfdd596615ff2ee4316e04ddd34868/"
        "imageio_ffmpeg-0.8.2-py3-none-manylinux_2_28_aarch64.whl",
    ),
    ("linux", "x64"): (
        67998765, "4749aa8d7c46c0c194373e97d0dba0b8cee66cd1c4fcea84a91ac37d46f79dc1",
        "5d/14/3b70aad546d18016d41ab45f41046ea0ab857a9b353fdf12f3f07a7a6f15/"
        "imageio_ffmpeg-0.8.2-py3-none-manylinux_2_28_x86_64.whl",
    ),
    ("win32", "x64"): (
        38893844, "c5d528e1daa9c17c71d7a600c31e1a0983ca739a20dd014159b2b7431b0b1ea7",
        "d9/07/73b19acba7237928a8199c5526d9370b842bf51db457c4cbe835d7d2b9cd/"
        "imageio_ffmpeg-0.8.2-py3-none-win_amd64.whl",
    ),
    ("win32", "arm64"): (
        37500044, "bfff5584740caa1e84375f53d3e7dc2dd12051d5c56e3bc3611c76c6e2300c76",
        "7f/d3/577da0f5ad1f7baec1e7c2052bf6a837de4799b634754a36374348da0184/"
        "imageio_ffmpeg-0.8.2-py3-none-win_arm64.whl",
    ),
}


def plain(path: Path) -> bool:
    return not path.is_symlink() and not (
        getattr(path.lstat(), "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT
    )


def subdir(root: Path, name: str) -> Path:
    path = root / name
    path.mkdir(exist_ok=True)
    if not plain(path) or not path.is_dir():
        raise ValueError(f"Expected a local directory for {name}")
    return path


def wheel():
    cpu = platform.machine().lower()
    arch = {"arm64": "arm64", "aarch64": "arm64",
            "amd64": "x64", "x86_64": "x64"}.get(cpu)
    return WHEELS.get((sys.platform, arch))


def valid_archive(path, spec):
    if not spec or not path.is_file() or not plain(path) or path.stat().st_size != spec[0]:
        return False
    digest = sha256()
    with path.open("rb") as src:
        for block in iter(lambda: src.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest() == spec[1]


def fetch(game, tick):
    """Only --get-ffmpeg calls this path. Never include the disc or a local path."""
    import urllib.request
    spec = wheel()
    if not spec:
        raise ValueError("No pinned encoder for this platform. Set MKG_FFMPEG instead.")
    size, digest, suffix = spec
    folder = subdir(game, "movie-tools-v1")
    target = folder / Path(suffix).name
    if valid_archive(target, spec):
        return
    if os.path.lexists(target):
        raise ValueError(f"Move the incomplete {target.name} aside before retrying")
    if shutil.disk_usage(folder).free < 320 * 1024**2:
        raise OSError("Allow 320 MiB of free space for FFmpeg")
    with tempfile.TemporaryDirectory(dir=folder) as scratch:
        tmp = Path(scratch) / "download"
        url = "https://files.pythonhosted.org/packages/" + suffix
        with urllib.request.urlopen(url, timeout=25) as src, tmp.open("xb") as dst:
            if src.geturl() != url:
                raise ValueError("Unexpected encoder download location")
            n = 0
            while chunk := src.read(256 * 1024):
                n += len(chunk)
                if n > size:
                    raise ValueError("Encoder download larger than expected")
                dst.write(chunk)
                tick(n, size)
        if not valid_archive(tmp, spec):
            raise ValueError(f"Incomplete or incorrect encoder. Expected SHA-256 {digest}")
        os.replace(tmp, target)


def installed():
    """Use an explicit tool or a normal PATH entry. Never search the current directory."""
    override = os.environ.get("MKG_FFMPEG")
    if override:
        tool = Path(override)
        if (not tool.is_absolute() or not tool.is_file() or not os.access(tool, os.X_OK) or
                (os.name == "nt" and tool.suffix.lower() != ".exe")):
            raise ValueError("Set MKG_FFMPEG to the full path to the FFmpeg executable")
        return tool
    filename = "ffmpeg.exe" if os.name == "nt" else "ffmpeg"
    for parent in os.get_exec_path():
        path = Path(parent) / filename
        if (path.is_absolute() and path.is_file() and os.access(path, os.X_OK) and
                path.parent.resolve() != Path.cwd().resolve()):
            return path
    return None


@contextmanager
def encoder(game):
    # Explicit overrides win. Choosing Get FFmpeg must also let a player
    # recover from an outdated or incompatible copy already on PATH.
    if os.environ.get("MKG_FFMPEG"):
        yield installed()
        return
    spec = wheel()
    folder = game / "movie-tools-v1"
    archive = folder / Path(spec[2]).name if spec else None
    if not archive or not folder.is_dir() or not plain(folder) or not valid_archive(archive, spec):
        tool = installed()
        if not tool:
            raise FileNotFoundError("Choose Get FFmpeg or set MKG_FFMPEG")
        yield tool
        return
    with tempfile.TemporaryDirectory(dir=folder) as work:
        tool = Path(work) / ("ffmpeg.exe" if os.name == "nt" else "ffmpeg")
        with zipfile.ZipFile(archive) as z:
            binary, = [entry for entry in z.infolist()
                       if entry.filename.startswith("imageio_ffmpeg/binaries/ffmpeg-")
                       and 1024**2 < entry.file_size < 240 * 1024**2]
            with z.open(binary) as src, tool.open("xb") as dst:
                shutil.copyfileobj(src, dst)
        tool.chmod(0o700)
        yield tool
