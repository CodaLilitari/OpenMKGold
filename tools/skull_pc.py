# SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""Read the unused PC Skull arena from the player's MK4 FILESYS.DAT.

Python 3.10+, standard library only. Verified against the US CD and GOG
data. No output files are created. The first texture sample is top left.
The PC room faces +Z with -Y up. Positions use original integral units.
"""
from hashlib import sha256
from pathlib import Path
from struct import iter_unpack, unpack_from


_DAT_SHA = "5c35fe36267039f5fc3aec4f52a8160f62e62f6dc289704174ff62f59c976d4f"
_GEO_SHA = "f1fe5e305bc37c18b312e1c72c575ead89a593d62e7152943e2daee0bb9288f2"
_MESH_COUNT = 31
# Alternative frames occupy identical positions. Draw one frame per group.
STATIC_BLOCKS = (0, 1, 8, 9, 10, 11, 22, 23, 24, 25, 26, 27, 28, 29, 30)


def _require(ok, detail):
    if not ok:
        raise ValueError("MK4 Skull: " + detail)


def _read_geo(path):
    with Path(path).open("rb") as src:
        archive = src.read(24_099_408 + 1)
    _require(len(archive) == 24_099_408 and sha256(archive).hexdigest() == _DAT_SHA,
             "expected the unmodified US CD or GOG FILESYS.DAT")
    # The FSYS key for C:\SOURCE\MK4\WIN\GEOGFX\SKULL_GE.GEO.
    matches = [(offset, n) for key, offset, n in iter_unpack("<III", archive[:12288])
               if key == 0xAAD2BA09]
    _require(len(matches) == 1, "missing or ambiguous SKULL_GE.GEO")
    start, length = matches[0]
    geo = archive[start:start + length]
    _require(sha256(geo).hexdigest() == _GEO_SHA, "unexpected SKULL_GE.GEO")
    return geo


def _page(payload):
    pixels = []
    cursor = 0
    for row in range(1, 257):
        while len(pixels) < row*256:
            _require(cursor + 2 <= len(payload), "truncated texture")
            color = payload[cursor] + 256*payload[cursor + 1]
            cursor += 2
            repeat = 1
            if color >= 32768:
                _require(cursor < len(payload), "truncated run")
                repeat = payload[cursor]
                cursor += 1
                color -= 32768
            _require(0 < repeat <= row*256 - len(pixels), "invalid run")
            pixels.extend([color]*repeat)
    _require(cursor == len(payload), "extra texture bytes")
    return pixels


def _pages(geo, pos):
    _require(unpack_from("<I", geo, pos) == (3,), "expected three pages")
    pos += 4
    pages = []
    for index in range(3):
        w, h, size = unpack_from("<HHI", geo, pos)
        _require((w, h) == (256, 256), "unexpected page dimensions")
        pos += 8
        # The last page's length includes one alignment byte omitted at EOF.
        stop = pos + size - (index == 2)
        pages.append(_page(geo[pos:stop]))
        pos = stop
    _require(pos == len(geo), "texture payload size mismatch")
    return pages


def _mesh(geo, index, end):
    at = 12 + 16*index
    flags, count, *relative = unpack_from("<HHiii", geo, at)
    vertices, strips, faces = [at + 4*n + delta for n, delta in enumerate(relative, 1)]
    _require(count > 0 and flags == (256 if 1 <= index <= 7 else 0),
             "unexpected mesh descriptor")
    _require(508 <= strips < vertices < faces < end and faces + 8*count == end,
             "invalid mesh offsets")
    xyz = list(iter_unpack("<hhh6x", geo[vertices:faces]))
    descriptors = list(iter_unpack("<HH", geo[strips:vertices]))
    _require(descriptors.pop() == (65535, 65535), "missing strip terminator")
    triangles = []
    base = 0
    for orientation, extra in descriptors:
        _require(orientation in (0, 1, 256) and base + extra + 3 <= len(xyz),
                 "invalid strip")
        for step in range(extra + 1):
            page, material, *uv = unpack_from("<8B", geo, faces + 8*len(triangles))
            _require(page < 3 and material <= 26, "invalid surface")
            first = base + step
            points = [(*xyz[first+k], uv[2*k], uv[2*k+1]) for k in range(3)]
            if (step + orientation) % 2:
                points[0], points[1] = points[1], points[0]
            triangles.append((page, material, points))
        base += extra + 3
    _require(len(triangles) == count and base == len(xyz), "strip size mismatch")
    return flags, triangles


def load_skull(path):
    """Return (meshes, textures) from one verified FILESYS.DAT path.

    meshes[i] = (flags, [(page, material, [(x, y, z, u, v), ...]), ...]).
    Vertex order already compensates for strip parity. UVs are integer texel
    indices on the selected page, not normalized fractions. textures[page]
    is a flat list of 65536 RGB555 integers. Zero is transparent.
    """
    geo = _read_geo(path)
    magic, offset, size = unpack_from("<III", geo)
    _require((magic, size) == (0x76312E30, len(geo)), "invalid GEO header")
    pages = _pages(geo, offset + 4)
    meshes = []
    for i in range(_MESH_COUNT):
        following = 12 + 16*(i+1) + 8
        limit = (following + unpack_from("<i", geo, following)[0]
                 if i+1 < _MESH_COUNT else offset + 4)
        meshes.append(_mesh(geo, i, limit))
    return meshes, pages


def packed_atlas(meshes, pages, top=128):
    """Return new meshes and flat 512² RGB555 pixels, reserving the first
    'top' rows for a host floor. All animation frames retain their UV regions.
    """
    _require(0 <= top < 512, "invalid floor reservation")
    regions = {}
    for _, triangles in meshes:
        for page, material, vertices in triangles:
            region = regions.setdefault((page, material), [])
            region.extend(v[-2:] for v in vertices)
    rects = []
    for key, samples in regions.items():
        u, v = zip(*samples)
        # Leave one source texel on each edge for bilinear sampling.
        rects.append((max(v)-min(v)+3, max(u)-min(u)+3, min(u)-1, min(v)-1, key))
    columns = [top]*512
    pixels = [0]*(512*512)
    offsets = {}
    for height, width, u, v, key in sorted(rects, key=lambda r: -r[0]):
        y, x = min((max(columns[i:i+width]), i) for i in range(513-width))
        _require(y + height <= 512 and 0 <= u <= 256-width and 0 <= v <= 256-height,
                 "material does not fit atlas")
        columns[x:x+width] = [y+height]*width
        offsets[key] = (x-u, y-v)
        for row in range(height):
            src = (v+row)*256+u
            dst = (y+row)*512+x
            pixels[dst:dst+width] = pages[key[0]][src:src+width]
    result = []
    for flags, triangles in meshes:
        remapped = []
        for page, material, vertices in triangles:
            du, dv = offsets[page, material]
            remapped.append((0, material, [(x,y,z,u+du,v+dv) for x,y,z,u,v in vertices]))
        result.append((flags, remapped))
    return result, pixels
