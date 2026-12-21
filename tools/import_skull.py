# SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""Import The Skull from a local MK4 PC archive and a configured US Gold
installation. Python 3.10+, standard library and the bundled disc reader.
Source games are opened read-only. The local cache is for personal use only.
"""
import argparse
import sys
from hashlib import sha256
from math import isfinite, sqrt
from pathlib import Path
from struct import pack, pack_into, unpack_from
# Windows Full uses isolated embedded Python, without the script directory.
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from skull_pc import STATIC_BLOCKS, load_skull, packed_atlas  # noqa: E402


_GEO_SHA = "56be44050e46500982ed5fa588836088229ec5645927a859543da29da6b6f267"
_IMG_SHA = "36ad9b003588aeb08e284df3d360eac813934eff236c1cac7a70d9f557c9cf1b"
PACK_SHA = "3a2c19104665a3d0a2fb4616a4f25b166ce4ac683e8d4c05e6bea1acb25fd276"
_MAGIC = 0x76312E30
_GROUPS = {1: ("torches", range(1, 8)), 11: ("eyes", range(11, 22))}


def _require(condition, message):
    if not condition:
        raise ValueError(message)


def read_geo(geo):
    """Read the contiguous NIGHTS layout into per-part lists of strip bytes."""
    _require(len(geo) >= 32, "Missing Gold header")
    magic, size, count = unpack_from("<III", geo)
    _require(magic == _MAGIC and size == len(geo) and count == 10,
             "Expected the 10-part NIGHTS layout")
    cursor = 32 * (1 + count)
    parts = []
    for i in range(count):
        record = 32 * (1 + i)
        _require(record + 32 <= size, "Truncated part table")
        flags, n, relative = unpack_from("<HHI", geo, record)
        _require(not flags and n and record + 4 + relative == cursor, "Invalid part record")
        strips = []
        for _ in range(n):
            _require(cursor + 32 <= size, "Missing strip")
            vertices = unpack_from("<H", geo, cursor + 6)[0]
            end = cursor + 32 * (vertices + 1)
            _require(vertices >= 3 and end <= size, "Invalid strip length")
            strips.append(geo[cursor:end])
            cursor = end
        parts.append(strips)
    _require(cursor == size, "Trailing GEO data")
    return parts


def write_geo(parts):
    """Serialize local part records. Offsets are relative to each offset word."""
    geo = bytearray(32 * (1 + len(parts)))
    for index, strips in enumerate(parts):
        entry = 32 * (index + 1)
        _require(0 < len(strips) <= 65535, "Invalid strip count")
        pack_into("<HHI", geo, entry, 0, len(strips), len(geo) - entry - 4)
        for strip in strips:
            geo.extend(strip)
    pack_into("<III", geo, 0, _MAGIC, len(geo), len(parts))
    return bytes(geo)


def _atlas(img, pixels):
    # Keep the original NIGHTS header and all four 128x128 floor tiles.
    out = bytearray(img[:64 + 128 * 1024])
    for row in range(128, 512):
        line = pixels[row*512:(row+1)*512]
        out += pack("<512H", *(v | 0x8000 if v else 0 for v in line))
    _require(len(out) == len(img), "Incorrect texture size")
    return bytes(out)


def _uv(page, x, y):
    _require(page == 0 and 0 <= x < 512 and 128 <= y < 512, "UV outside packed atlas")
    return (x + 0.5) / 512, (y + 0.5) / 512


def _runs(triangles):
    # Undo the PC reader's alternating strip orientation. Preserve all faces
    # in order, including zero-area joins. Split at a material or UV seam.
    run = []
    previous = None
    for page, material, points in triangles:
        face = tuple(points)
        swapped = face[1], face[0], face[2]
        if run and previous == (page, material) and len(run) < 66:
            if len(run) == 3 and [run[0], run[2]] == list(face[:2]):
                run[0], run[1] = run[1], run[0]
                parity = 1
            candidate = swapped if (len(run) + parity) & 1 else face
            if run[-2:] == list(candidate[:2]):
                run.append(candidate[2])
                continue
        if run:
            yield previous[0], parity, run
        previous = page, material
        parity = 0
        run = list(face)
    if run:
        yield previous[0], parity, run


def _strip(page, parity, vertices, transparent, scale):
    # NIGHTS stores normal, XYZ and normalized UV as 8 little-endian floats.
    # Low bit of word 1 is 1 for cross(AB,AC) aligned with the first normal,
    # 0 for opposite. PC faces point outward, so use inward-facing normals.
    sums = [[0, 0, 0] for _ in vertices]
    for step, (a, b, c) in enumerate(zip(vertices, vertices[1:], vertices[2:])):
        x, y, z = (b[i] - a[i] for i in range(3))
        u, v, w = (c[i] - a[i] for i in range(3))
        cross = y*w - z*v, z*u - x*w, x*v - y*u
        length = sqrt(sum(n*n for n in cross))
        if not length:
            continue
        sign = 1 if (step + parity) & 1 else -1
        for target in sums[step:step + 3]:
            for i in range(3):
                target[i] += sign * cross[i] / length
    mode = 0x10000 if transparent else 0
    result = bytearray(pack("<IHHI20x", mode, parity, len(vertices), mode))
    for (x, y, z, u, v), normal in zip(vertices, sums):
        length = sqrt(sum(n*n for n in normal))
        n = tuple(k/length for k in normal) if length else (0, -1, 0)
        result += pack("<8f", *n, x*scale, y*scale, z*scale, *_uv(page, u, v))
    return bytes(result)


def _animation(meshes, blocks, cursor):
    # Vertices are 32 bytes each, with a 32-byte strip header. Each group
    # translates all UVs by one common integer pair per frame. Reject any
    # different mesh order, orientation, size or required deformation.
    flags, first = meshes[blocks[0]]
    runs = list(_runs(first))
    offsets, base, delta = [], [], []
    for _, _, vertices in runs:
        cursor += 32
        for x, y, z, u, v in vertices:
            offsets.append(cursor + 24)
            base.append([u, v])
            cursor += 32
    for block in blocks:
        mode, triangles = meshes[block]
        _require(mode == flags, "Animated part changed blend mode")
        moves = set()
        for (p, parity, a), (q, winding, b) in zip(runs, _runs(triangles), strict=True):
            _require((p, parity) == (q, winding), "Animated strip changed orientation")
            for v0, v1 in zip(a, b, strict=True):
                _require(v0[:3] == v1[:3], "Animated vertex moved")
                moves.add((v1[3] - v0[3], v1[4] - v0[4]))
        _require(len(moves) == 1, "Nonuniform animation UV delta")
        delta.append(list(moves.pop()))
    return dict(blocks=list(blocks), offsets=offsets, base=base, delta=delta)


def patch_frame(geo, group, frame):
    """Write a frame into a GEO bytearray using absolute, drift-free UVs."""
    du, dv = group["delta"][frame]
    for offset, (u, v) in zip(group["offsets"], group["base"], strict=True):
        pack_into("<ff", geo, offset, *_uv(0, u + du, v + dv))


def convert(geo, img, meshes, pages, scale=1/256):
    """Return the room, its texture page and the animation tracks."""
    _require(isfinite(scale) and 0 < scale <= 1, "Invalid scale")
    _require(sha256(geo).hexdigest() == _GEO_SHA and sha256(img).hexdigest() == _IMG_SHA,
             "Expected unmodified NIGHTS_G.GEO and NIGHTS_G.IMG from Gold US V1.006")
    parts = read_geo(geo)
    _require(write_geo(parts) == geo, "Gold GEO round trip failed")
    meshes, pixels = packed_atlas(meshes, pages)
    # Existing objects still reference parts 0..8. Give each a zero-area
    # triangle instead of changing any scene object or deleting its record.
    invisible = pack("<IHHI20x", 0x10000, 0, 3, 0x10000) + pack("<8f", 0, 0, -1, 0, 0, 0, 0, 0) * 3
    for index in range(9):
        parts[index] = [invisible]
    # Scene record 0x8C5767DC places part 9 at the origin, without rotation.
    # The original 16 floor strips remain byte-identical. Draw flames last.
    groups = {}
    for index in sorted(STATIC_BLOCKS, key=lambda i: bool(meshes[i][0])):
        if index in _GROUPS:
            name, blocks = _GROUPS[index]
            groups[name] = _animation(meshes, blocks, len(write_geo(parts)))
        flags, triangles = meshes[index]
        for page, parity, vertices in _runs(triangles):
            parts[9].append(_strip(page, parity, vertices, flags, scale))
    converted = write_geo(parts)
    _require(read_geo(converted) == parts, "Converted GEO failed validation")
    texture = _atlas(img, pixels)
    for group in groups.values():
        reset = bytearray(converted)
        patch_frame(reset, group, 0)
        _require(reset == converted, "First frame UV mismatch")
    return converted, texture, groups



def build_pack(filesys, gold_geo, gold_img):
    meshes, pages = load_skull(filesys)
    geo, texture, groups = convert(gold_geo, gold_img, meshes, pages)
    # Fixed layout. Each animated vertex stores its GEO offset and a pair
    # of normalized floats for each frame. Skip the repeated standby pose.
    result = bytearray(geo + texture[64:])
    for name, count, frames in (("eyes", 8, 10), ("torches", 48, 6)):
        group = groups[name]
        _require(len(group["offsets"]) == count and len(group["delta"]) == frames + 1,
                 "Unexpected animation layout")
        for pos, (x, y) in zip(group["offsets"], group["base"], strict=True):
            result.extend(pack("<I", pos))
            for du, dv in group["delta"][1:]:
                result.extend(pack("<ff", *_uv(0, x + du, y + dv)))
    return bytes(result)


def import_skull(filesys, game):
    tools = HERE.parent / "katana-recomp" / "tools"
    sys.path.insert(0, str(tools))
    from chd import ChdError
    from gdrom import GdRomError, open_image

    game = Path(game).resolve()
    if any((p / ".git").exists() for p in (game, *game.parents)):
        raise ValueError("Choose an installed game folder outside a Git checkout")
    image = Path((game / "disc.txt").read_text(encoding="utf-8-sig").strip())
    if not image.is_absolute():
        image = game / image
    try:
        with open_image(str(image)) as disc:
            pack_data = build_pack(filesys, disc.read_file("NIGHTS_G.GEO"), disc.read_file("NIGHTS_G.IMG"))
    except (ChdError, GdRomError) as exc:
        raise ValueError(f"Could not read the configured Gold disc ({exc})") from exc
    _require(sha256(pack_data).hexdigest() == PACK_SHA, "Unexpected Skull build")
    path = game / "skull.bin"
    if path.is_file() and path.stat().st_size == len(pack_data) and path.read_bytes() == pack_data:
        return path
    # Never overwrite a pre-existing mod, the archive or the disc.
    with path.open("xb") as stream:
        stream.write(pack_data)
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("filesys", type=Path, help="MK4 PC FILESYS.DAT")
    parser.add_argument("--game", type=Path, default=HERE.parent / "game",
                        help="installed OpenMKGold game folder containing disc.txt")
    args = parser.parse_args()
    try:
        path = import_skull(args.filesys, args.game)
    except (OSError, ValueError, RuntimeError, ImportError) as exc:
        parser.error(str(exc))
    print("The Skull is ready. Restart OpenMKGold. Online play requires a verified import on both PCs.")
    print("Local data only. Do not share", path)


if __name__ == "__main__":
    main()
