#!/usr/bin/env python3
"""Exercise the real updater and launcher on your own trusted native package.

No network requests. The fixture substitutes the release metadata and byte stream.
Use only a locally built archive and trusted updater; both execute programs.
Everything goes into a new directory outside Git, including a throwaway VMU.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
import argparse
import hashlib
import wave
import importlib.util
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import zipfile


def digest(path):
    with path.open("rb") as f:
        result = hashlib.sha256()
        for chunk in iter(lambda: f.read(262144), b""):
            result.update(chunk)
        return result.hexdigest()


def require(condition, msg):
    if not condition:
        raise ValueError(msg)


def check_upgraded_packs(update, game):
    """Check the new recipe even when the old updater keeps its directory name."""
    # The v1.3.x helper passes --hd-packs and copies options verbatim.
    # Newer helpers use --hd-packs-v2 and rewrite the managed paths.
    folder = "hd-v2" if hasattr(update, "updated_options") else "hd-v1"
    root = game / folder
    stamp = root / "complete.txt"
    require(stamp.is_file() and stamp.read_bytes() == b"OpenMKGold US V1.006 HD 2\n165 textures\n812 sounds\n",
            f"Missing or outdated disc packs in {folder}")
    require(len(list((root / "textures").glob("*.png"))) == 165
            and len(list((root / "sounds").glob("*.wav"))) == 812,
            f"Incomplete disc packs in {folder}")
    return folder.encode("ascii") + b"/"


def bridge_test(driver, package, current, helper, metadata, update, recomp):
    """Make a private test installation for the C launcher's subprocess calls."""
    exe = current / driver.name
    shutil.copy2(driver, exe)
    if os.name == "nt":
        # The installed release normally carries both of these. Use the very
        # same DLL and interpreter that have just been packaged.
        with zipfile.ZipFile(package) as z:
            for name in z.namelist():
                path = name.partition("/")[2]
                if (path == "SDL3.dll" or path.startswith("python/")) and not path.endswith("/"):
                    target = (current / path).resolve()
                    require(target.is_relative_to(current), "Unexpected runtime path")
                    target.parent.mkdir(exist_ok=True, parents=True)
                    with z.open(name) as source, target.open("xb") as out:
                        shutil.copyfileobj(source, out)
    (current / ".fixture").touch()
    tools = current / "tools"
    tools.mkdir()
    shutil.copyfile(helper, tools / "client.py")
    if (current / "game/movie-mode.txt").is_file():
        for name in ("movie_store.py", "movie_tools.py"):
            shutil.copyfile(helper.with_name(name), tools / name)
        (current / "recipes").mkdir()
        shutil.copyfile(helper.parent.parent / "recipes/cinematics-v1.json",
                        current / "recipes/cinematics-v1.json")
    (current / "fixture.json").write_text(json.dumps([str(package), metadata]), encoding="utf-8")
    (tools / "update_gold.py").write_text(LOCAL_HELPER, encoding="utf-8")
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    env["MKG_EXPECT_MODE"] = "recomp-" + recomp if recomp else "native"
    subprocess.run([exe, "--test-local-update", metadata["tag_name"]], cwd=current, env=env,
                   timeout=3000 if recomp else 840, check=True)
    requests = (current / "calls.txt").read_text(encoding="utf-8").splitlines()
    expected = [update.API] * 3 + [f"{update.DOWNLOAD}/{metadata['tag_name']}/{package.name}"]
    require(requests == expected, "Unexpected requests from the launcher's helper")
    return requests


LOCAL_HELPER = r"""
import importlib.util
import io
import json
from pathlib import Path
import sys

spec = importlib.util.spec_from_file_location("client", Path(__file__).with_name("client.py"))
client = importlib.util.module_from_spec(spec)
spec.loader.exec_module(client)
package, metadata = json.loads((client.ROOT / "fixture.json").read_text(encoding="utf-8"))

def fixture(url, timeout):
    with (client.ROOT / "calls.txt").open("a", encoding="utf-8") as f:
        print(url, file=f)
    if url == client.API:
        return io.BytesIO(json.dumps(metadata).encode("utf-8"))
    if url != f"{client.DOWNLOAD}/{metadata['tag_name']}/{Path(package).name}":
        raise ValueError("Unexpected request")
    return open(package, "rb")

client.fetch = fixture
sys.exit(client.main())
"""


def exercise(package, disc, work, helper, classic=False, card=None, bridge=None, recomp=None,
             hd_packs=False, portable_intro=None):
    spec = importlib.util.spec_from_file_location("updater_test", helper)
    update = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(update)
    work = work.resolve()
    require(not any((p / ".git").exists() for p in (work, *work.parents)), "Choose a directory outside Git")
    package = package.resolve(strict=True)
    disc = disc.resolve(strict=True)
    match = re.fullmatch(r"openmkgold-(v[0-9]+\.[0-9]+\.[0-9]+)-(.+)", package.name)
    require(match is not None, "Use a stable version in the local test archive name")
    tag, platform = match.groups()
    work.mkdir(parents=True)
    current = work / "OpenMKGold previous"
    old = current / "game"
    (old / "saves").mkdir(parents=True)
    (old / "states").mkdir()
    if platform == update.FULL_TARGET:
        (current / "WINDOWS_FULL.txt").write_text("full")
    require(platform == update.target(current), "Use a package for this platform and CPU")
    (current / "VERSION.txt").write_text("v1.1.8\n", encoding="ascii")
    (old / update.PLAYER).write_bytes(b"leave the previous installation intact")
    marker = ""
    if recomp:
        classic = recomp == "original"
        marker = f"mode=recomp-{recomp}\n"
    (old / "setup_complete.txt").write_text(
        f"version=v1.1.8\nenhanced={int(not classic)}\n{marker}", encoding="ascii")
    (old / "disc.txt").write_text(str(disc) + "\n", encoding="utf-8")
    # Older published updaters predate local packs. Exercise file carry
    # and the saved picture/sound choices with the current helper.
    output_settings = ""
    if helper.resolve() == Path(__file__).resolve().with_name("update_gold.py"):
        pack = old / "sounds-hd"
        pack.mkdir()
        with wave.open(str(pack / ("a" * 64 + ".wav")), "wb") as wav:
            wav.setparams((1, 2, 48000, 0, "NONE", "not compressed"))
            wav.writeframes(bytes(960))
        output_settings = "--refined\n" + ("--filter-sound\n" if classic else "--hd-sound\n")
    if hd_packs:
        output_settings = "--refined\n--textures hd-v1/textures\n--sound-pack hd-v1/sounds\n"
    (old / "options.txt").write_text(
        "# Previous preferences\n--scale 1\n--msaa 2\n--bindings controls.txt\n--memory saves\n--mute\n"
        + output_settings,
        encoding="ascii")
    for controls in ("controls.txt", "controls-2p.txt", "controls-2pads.txt"):
        data = (Path(__file__).resolve().parents[1] / "play" / controls).read_bytes()
        (old / controls).write_bytes(data + b"\n# player profile\n")
    if card:
        shutil.copyfile(card, old / "saves/A1.bin")
    else:
        (old / "saves/A1.bin").write_bytes(bytes(131072))
    (old / "skull.bin").write_bytes(b"copy the local optional import")
    (old / "states/quick-native.state").write_bytes(b"old build only")
    if portable_intro:
        if __package__:
            from . import movie_store
        else:
            import movie_store
        intro = movie_store.catalog()["MVINTRO.SFD"]
        require(movie_store.valid(portable_intro, "portable", intro), "Supply a verified Portable intro")
        shutil.copyfile(portable_intro, movie_store.pack_path(old, "portable", intro))
        (old / movie_store.MODE).write_bytes(b"portable\n")
    before = {f: digest(f) for f in old.rglob("*") if f.is_file()}

    asset = dict(name=package.name, size=package.stat().st_size, state="uploaded",
                 digest="sha256:" + digest(package))
    metadata = dict(tag_name=tag, draft=False, prerelease=False, assets=[asset])
    calls = []

    def fixture(url, timeout):
        calls.append(url)
        if url == update.API:
            return io.BytesIO(json.dumps(metadata).encode("utf-8"))
        require(url == f"{update.DOWNLOAD}/{tag}/{package.name}", "Unexpected request")
        return package.open("rb")

    update.fetch = fixture
    if bridge:
        calls = bridge_test(bridge.resolve(strict=True), package, current, helper, metadata, update, recomp)
        dest = update.destination(current, tag)
    else:
        require(update.check(current) == "" and not calls, "Default check should be offline")
        require(update.check(current, True) == tag, "Manual check failed")
        (current / "auto-update.txt").touch()
        require(update.check(current) == tag, "Automatic check failed")
        require(update.check(current) == "" and len(calls) == 2, "Check frequency not respected")
        dest = update.install(current, tag)
    new = dest / "game"
    require((dest / "auto-update.txt").exists(), "Missing opt-in")
    require((new / "last-update-check").exists(), "Missing check timestamp")
    require(not (new / "states/quick-native.state").exists(), "Copied an incompatible state")
    if hd_packs:
        pack_prefix = check_upgraded_packs(update, new)
    else:
        require(not any(new.glob("hd-v*")), "Built HD packs without an opt-in")
    for f, expected in before.items():
        require(digest(f) == expected, "Old installation modified")
        if f.name == "options.txt" and hd_packs:
            wanted = f.read_bytes().replace(b"hd-v1/", pack_prefix)
            require((new / f.name).read_bytes() == wanted, "Lost the disc pack choices")
        elif f.name not in (update.PLAYER, "setup_complete.txt", "quick-native.state", "disc.txt"):
            require(digest(new / f.relative_to(old)) == expected, "Lost settings or saves")
    if portable_intro:
        video = new / "movies-v1/portable/MVINTRO.SFD.mkgv"
        require(not (new / "movie-tools-v1").exists(), "Redownloaded a movie tool")
        subprocess.run([new / update.PLAYER, "--check-movie", "MVINTRO.SFD", video, "portable"],
                       cwd=new, check=True, timeout=90)
    require((new / "disc.txt").read_text(encoding="utf-8").strip() == str(disc), "Wrong disc")
    require(digest(new / update.PLAYER) == digest(dest / "sdl3" / update.PLAYER), "Different player")
    settings = (new / "setup_complete.txt").read_text(encoding="utf-8").splitlines()
    require("version=" + tag in settings and f"enhanced={int(not classic)}" in settings, "Wrong mode or version")
    if recomp:
        executable = new / ("OpenMKGold-" + recomp.title() + "-Recomp" + Path(update.PLAYER).suffix)
        require(marker.strip() in settings and executable.is_file(), "Did not preserve the selected recomp")
        # Windows also matches the lowercase states-recomp-* directory.
        players = {p for p in new.glob("OpenMKGold-*-Recomp" + executable.suffix) if p.is_file()}
        require(players == {executable}, "Built an unselected player")
    # The next ordinary launch must pass straight through to the saved
    # player. Keep even a broken frequency check offline in this fixture.
    auto = dest / "auto-update.txt"
    auto.unlink()
    try:
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
        result = subprocess.run([dest / update.EXE, "--print-bindings"], cwd=dest,
                                env=env, check=True, timeout=30, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
    finally:
        auto.touch()
    require(b"start =" in result.stdout, "Launcher did not start the installed player")
    require((b"katana-recomp: options from " in result.stdout) == bool(recomp),
            "Launcher selected the wrong engine")
    label = f"{recomp.title()} Recomp" if recomp else "Native Classic" if classic else "Native Enhanced"
    print(f"Passed {platform}, {label}, {len(calls)} local requests, "
          f"player {digest(new / update.PLAYER)}")
    return dest


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("package", type=Path)
    p.add_argument("disc", type=Path)
    p.add_argument("--work", type=Path, required=True, help="new directory outside Git")
    p.add_argument("--updater", type=Path, default=Path(__file__).with_name("update_gold.py"))
    p.add_argument("--bridge", type=Path, help="also use a local build of tests/test_setup_tools.c")
    p.add_argument("--card", type=Path)
    p.add_argument("--portable-intro", type=Path, help="also carry a locally built Portable MVINTRO.SFD.mkgv")
    p.add_argument("--hd-packs", action="store_true", help="rebuild enabled HD packs from original inputs")
    mode = p.add_mutually_exclusive_group()
    mode.add_argument("--classic", action="store_true")
    mode.add_argument("--recomp", choices=("original", "enhanced"), help="exercise a local recomp rebuild")
    args = p.parse_args()
    try:
        exercise(args.package, args.disc, args.work, args.updater, args.classic, args.card, args.bridge,
                 args.recomp, args.hd_packs, args.portable_intro)
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        p.exit(1, f"{exc}\n")


if __name__ == "__main__":
    main()
