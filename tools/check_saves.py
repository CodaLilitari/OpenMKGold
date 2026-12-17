#!/usr/bin/env python3
"""Check VMU saving, loading, and erasing for OpenMKGold (US V1.006).

Runs three scripted sessions on a fresh VMU image (`A1.bin`) in a temporary
folder outside the checkout (`KR_MAPLE_MEMORY`):
  1. Options -> Memory Card -> Save Configuration Data: creates `MKGOLD___SYS`
     (5 blocks) and compares both the file payload and full 128 KiB VMU image
     byte-for-byte against `data/saves-us-v1.006.json`.
  2. Options -> Memory Card -> Load Configuration Data: loads `MKGOLD___SYS`
     without modifying the VMU image.
  3. Options -> Memory Card -> Erase Configuration Data: deletes `MKGOLD___SYS`
     and verifies all 200 user blocks are free again.

With `--native` (runner built with `native/backup-us-v1.006.csv` and
`native/mkg_backup.c`), verifies that zero Maple storage commands (`0A`/`0B`/
`0C`/`0D`) cross the bus while producing the exact same VMU image byte for byte.
"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
REFERENCE = ROOT / "data" / "saves-us-v1.006.json"
BASE = 0x8C010000
FILE_NAME_ADDR = 0x8C17A3F4  # "MKGOLD___SYS"
BLOCK = 512
RUN_CYCLES = 14_000_000_000  # frame 4200

# Main Menu -> UP (Options) -> A -> UP, UP (Memory Card) -> A
TO_MEMCARD = (
    "2200:0008,2212:0000,"
    "2550:0010,2562:0000,2620:0004,2632:0000,"
    "2950:0010,2962:0000,3010:0010,3022:0000,3080:0004,3092:0000"
)
# From Memory Card (cursor starts on EXIT):
#   UP, UP, A (Save Configuration Data) + A confirm
SAVE_SCRIPT = TO_MEMCARD + ",3350:0010,3362:0000,3410:0010,3422:0000,3480:0004,3492:0000,3750:0004,3762:0000"
#   UP, UP, UP, A (Load Configuration Data)
LOAD_SCRIPT = TO_MEMCARD + ",3350:0010,3362:0000,3410:0010,3422:0000,3470:0010,3482:0000,3540:0004,3552:0000"
#   UP, A (Erase Configuration Data) + A confirm
ERASE_SCRIPT = TO_MEMCARD + ",3350:0010,3362:0000,3420:0004,3432:0000,3680:0004,3692:0000"

BACKUP_RE = re.compile(
    r"^backup: drive (\d) (\w+)(?: (\S+) (\d+) blocks)? -> ([0-9a-f]{8})$",
    re.MULTILINE,
)
MAPLE_RE = re.compile(
    r"^maple: frame (\d+) to (\w\w) command (\w\w) words (\d+)(?: (\w{8}))?(?: (\w{8}))? -> (\w\w|none)",
    re.MULTILINE,
)


def text_at(boot_bytes, address):
    data = boot_bytes[address - BASE : address - BASE + 64]
    return data.split(b"\0", 1)[0].decode("ascii")


def storage_frames(log):
    """Frames targeting any VMU storage function (Get Media Info / Read / Write / Get Last Error)."""
    return [
        frame
        for frame, to, cmd, *_ in MAPLE_RE.findall(log)
        if (int(to, 16) & 0x3F) in (1, 2) and cmd in ("0A", "0B", "0C", "0D")
    ]


def unit_requests(log):
    """Port A socket 1 block read/write/sync requests: (frame, cmd, block, phase, reply)."""
    out = []
    for frame, to, cmd, _words, _fn, loc, reply in MAPLE_RE.findall(log):
        if to != "01" or cmd not in ("0B", "0C", "0D") or not loc:
            continue
        where = int(loc, 16)
        out.append((int(frame), cmd, where & 0xFFFF, (where >> 16) & 0xFF, reply))
    return out


def backup_ops(log):
    """Native backup operations logged by KR_LOG_BACKUP=1."""
    return [
        (int(d), what, name or None, int(blocks) if blocks else None, int(res, 16))
        for d, what, name, blocks, res in BACKUP_RE.findall(log)
    ]


def read_unit(image, expected_name="MKGOLD___SYS"):
    """Parse the VMU filesystem and return metadata for its single MK Gold save."""
    if len(image) != 256 * BLOCK or image[255 * BLOCK : 255 * BLOCK + 16] != b"\x55" * 16:
        raise ValueError("VMU image is not formatted")
    root = image[255 * BLOCK :]
    fat_at, _fat_size, dir_at, dir_size = struct.unpack_from("<HHHH", root, 0x46)
    fat = struct.unpack_from("<256H", image, fat_at * BLOCK)
    entries = []
    for blk in range(dir_at, dir_at - dir_size, -1):
        for i in range(BLOCK // 32):
            e = image[blk * BLOCK + 32 * i : blk * BLOCK + 32 * (i + 1)]
            if any(e):
                entries.append(e)
    if len(entries) != 1:
        raise ValueError(f"expected 1 directory entry, found {len(entries)}")
    e = entries[0]
    kind, protect, first = e[0], e[1], struct.unpack_from("<H", e, 2)[0]
    name = e[4:16].decode("ascii").rstrip("\0")
    size, header = struct.unpack_from("<HH", e, 0x18)
    if kind != 0x33 or protect or header or name != expected_name:
        raise ValueError(f"unexpected directory entry: kind=0x{kind:02x} name={name!r}")
    chain, blk = [], first
    while blk != 0xFFFA and len(chain) <= 256:
        chain.append(blk)
        blk = fat[blk]
    if len(chain) != size:
        raise ValueError(f"FAT chain has {len(chain)} blocks, directory says {size}")
    payload = b"".join(image[b * BLOCK : (b + 1) * BLOCK] for b in chain)
    vms_desc = payload[0:16].decode("ascii", "replace").rstrip("\0 ")
    dc_desc = payload[16:48].decode("ascii", "replace").rstrip("\0 ")
    app_name = payload[48:64].decode("ascii", "replace").rstrip("\0 ")
    return {
        "name": name,
        "blocks": chain,
        "stamp": e[0x10:0x18].hex(),
        "vms_desc": vms_desc,
        "dc_desc": dc_desc,
        "app_name": app_name,
        "data_sha256": hashlib.sha256(payload).hexdigest(),
    }


def check_empty_unit(image):
    """Verify the VMU has 0 directory entries and all 200 user blocks free."""
    if len(image) != 256 * BLOCK or image[255 * BLOCK : 255 * BLOCK + 16] != b"\x55" * 16:
        raise ValueError("VMU image is not formatted")
    root = image[255 * BLOCK :]
    fat_at, _fat_size, dir_at, dir_size = struct.unpack_from("<HHHH", root, 0x46)
    fat = struct.unpack_from("<256H", image, fat_at * BLOCK)
    for blk in range(dir_at, dir_at - dir_size, -1):
        for i in range(BLOCK // 32):
            e = image[blk * BLOCK + 32 * i : blk * BLOCK + 32 * (i + 1)]
            if any(e):
                raise ValueError(f"expected empty VMU after erase, found entry {e.hex()}")
    free_count = sum(1 for b in range(200) if fat[b] == 0xFFFC)
    if free_count != 200:
        raise ValueError(f"expected 200 free blocks after erase, found {free_count}")


def run_case(runner, boot, tracks, units, script):
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("KR_")}
    if "KR_LIBFLAC" in os.environ:
        env["KR_LIBFLAC"] = os.environ["KR_LIBFLAC"]
    env.update(
        KR_DISC=str(tracks),
        KR_CYCLES=str(RUN_CYCLES),
        KR_TIMEOUT="600",
        KR_MAPLE_SCRIPT=script,
        KR_MAPLE_MEMORY=str(units),
        KR_LOG_MAPLE="1",
        KR_LOG_BACKUP="1",
    )
    with tempfile.TemporaryDirectory(prefix="mkg-saves-run-") as tmp:
        res = subprocess.run(
            [str(runner), str(boot), "0x8C010000"],
            env=env,
            cwd=tmp,
            capture_output=True,
            text=True,
            errors="replace",
            timeout=700,
        )
    log = res.stdout + res.stderr
    if res.returncode or "cycle target at virtual cycle" not in log:
        raise RuntimeError(f"runner exited {res.returncode}\n{log[-3000:]}")
    return log


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner", type=Path, help="headless runner executable")
    parser.add_argument("boot", type=Path, help="US V1.006 1ST_READ.BIN")
    parser.add_argument("tracks", type=Path, help="tracks directory containing disc.toc")
    parser.add_argument(
        "--native",
        action="store_true",
        help="runner uses native/backup-us-v1.006.csv (must emit 0 Maple storage frames)",
    )
    args = parser.parse_args(argv)
    try:
        boot_bytes = args.boot.read_bytes()
        expected_name = text_at(boot_bytes, FILE_NAME_ADDR)
        ref = json.loads(REFERENCE.read_text(encoding="utf-8"))
        with tempfile.TemporaryDirectory(prefix="mkg-saves-") as tmp:
            units = Path(tmp)
            # 1. SAVE
            log = run_case(args.runner, args.boot, args.tracks, units, SAVE_SCRIPT)
            if f"memory unit in port A, socket 1: {units}/A1.bin (new)" not in log:
                raise ValueError("runner did not create a new A1.bin VMU image")
            image = (units / "A1.bin").read_bytes()
            save = read_unit(image, expected_name)
            unit_sha = hashlib.sha256(image).hexdigest()
            if args.native:
                if storage_frames(log):
                    raise ValueError(f"native save leaked {len(storage_frames(log))} Maple storage frames")
                expected_ops = [(0, "mount", None, None, 0), (0, "save", expected_name, 5, 0)]
                if backup_ops(log) != expected_ops:
                    raise ValueError(f"unexpected native save ops: {backup_ops(log)}")
            else:
                if backup_ops(log):
                    raise ValueError(f"baseline run unexpectedly logged native backup ops: {backup_ops(log)}")
                if not storage_frames(log):
                    raise ValueError("baseline save sent no Maple storage frames")
            if (save["data_sha256"], unit_sha) != (ref["file_sha256"], ref["unit_sha256"]):
                raise ValueError(
                    f"VMU image mismatch: got file={save['data_sha256']} unit={unit_sha}, "
                    f"expected file={ref['file_sha256']} unit={ref['unit_sha256']}"
                )
            print(
                f"save: ok ({save['name']} blocks {save['blocks'][0]}..{save['blocks'][-1]}, "
                f"{save['vms_desc']!r} / {save['dc_desc']!r}, unit sha256 {unit_sha[:16]}...)"
            )

            # 2. LOAD
            log = run_case(args.runner, args.boot, args.tracks, units, LOAD_SCRIPT)
            if args.native:
                if storage_frames(log):
                    raise ValueError(f"native load leaked {len(storage_frames(log))} Maple storage frames")
                expected_ops = [(0, "mount", None, None, 0), (0, "load", expected_name, 0, 0)]
                if backup_ops(log) != expected_ops:
                    raise ValueError(f"unexpected native load ops: {backup_ops(log)}")
            else:
                reads = [r[2] for r in unit_requests(log) if r[1] == "0B"]
                if not set(save["blocks"]) <= set(reads):
                    raise ValueError(f"baseline load did not read all file blocks: {reads}")
            if (units / "A1.bin").read_bytes() != image:
                raise ValueError("loading modified the VMU image")
            print("load: ok (all 5 blocks loaded, VMU image unchanged)")

            # 3. ERASE
            log = run_case(args.runner, args.boot, args.tracks, units, ERASE_SCRIPT)
            if args.native:
                if storage_frames(log):
                    raise ValueError(f"native erase leaked {len(storage_frames(log))} Maple storage frames")
                expected_ops = [(0, "mount", None, None, 0), (0, "delete", expected_name, 0, 0)]
                if backup_ops(log) != expected_ops:
                    raise ValueError(f"unexpected native erase ops: {backup_ops(log)}")
            check_empty_unit((units / "A1.bin").read_bytes())
            print("erase: ok (0 entries, 200/200 user blocks free)")
    except (OSError, ValueError, RuntimeError, subprocess.TimeoutExpired) as exc:
        print(f"save check failed: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
