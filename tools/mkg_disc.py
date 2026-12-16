#!/usr/bin/env python3
"""Inspect a Mortal Kombat Gold Dreamcast disc image (CHD or GDI). Read-only.

A thin wrapper around katana-recomp's tools/dcdisc.py that checks `identify`
against this project's data/known-files.json by default. Only the read-only
subcommands are exposed here; dcdisc.py's writing subcommands (extract,
tracks, audio) are refused, because tools that read game files in this
repository must be read-only (AGENTS.md). Run katana-recomp's dcdisc.py
directly, with its output outside this checkout, when extraction is needed.

    python tools/mkg_disc.py identify  game.chd [--known known-files.json]
    python tools/mkg_disc.py ls        game.chd
    python tools/mkg_disc.py hashes    game.chd

Exit codes: 0 on success (for `identify`, the boot file matches a build in
the known file), 1 when `identify` finds an unknown build or the
katana-recomp submodule is missing, 2 for usage errors and for refused
writing subcommands. Errors from dcdisc.py itself follow its own codes.

For CHD cdfl hunks, configure libFLAC as described in katana-recomp/docs/chd.md.

Clone with --recursive, or run `git submodule update --init`, so that katana-recomp/ is there.

Standard library only; the disc logic lives in katana-recomp (which may
load libFLAC for cdfl hunks, as its own docs describe).
"""

from __future__ import annotations

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
TOOLKIT = os.path.join(ROOT, "katana-recomp", "tools")
DEFAULT_KNOWN = os.path.join(ROOT, "data", "known-files.json")

READ_COMMANDS = ("identify", "ls", "hashes")
WRITE_COMMANDS = ("extract", "tracks", "audio")

USAGE = """usage: mkg_disc.py {identify,ls,hashes} ...

Read-only inspection of a Mortal Kombat Gold disc image, via
katana-recomp/tools/dcdisc.py. `identify` is checked against
data/known-files.json by default (override with --known).

  identify  game.chd [--known FILE]  tracks, IP.BIN fields and build match
  ls        game.chd                  list the file system
  hashes    game.chd                  SHA-256 of every file, as TSV

Writing subcommands of dcdisc.py (extract, tracks, audio) are not exposed
here; run katana-recomp/tools/dcdisc.py directly with output outside this
checkout when extraction is needed."""


def _load_dcdisc(toolkit=None):
    """Import katana-recomp's dcdisc, or return None if the submodule is absent."""
    if toolkit is None:
        toolkit = TOOLKIT
    if not os.path.isfile(os.path.join(toolkit, "dcdisc.py")):
        return None
    if toolkit not in sys.path:
        sys.path.insert(0, toolkit)
    import dcdisc  # noqa: E402  (katana-recomp submodule, not this repo)

    return dcdisc


def main(argv=None) -> int:
    args = list(sys.argv[1:]) if argv is None else list(argv)
    if args and args[0] in ("-h", "--help"):
        print(USAGE)
        return 0
    if not args:
        print(USAGE, file=sys.stderr)
        return 2
    if args[0] in WRITE_COMMANDS:
        print(
            f"mkg_disc.py: '{args[0]}' writes files and is not exposed by this "
            "read-only wrapper; run katana-recomp/tools/dcdisc.py directly "
            "with its output outside this checkout.",
            file=sys.stderr,
        )
        return 2
    dcdisc = _load_dcdisc()
    if dcdisc is None:
        print(
            "katana-recomp/ is missing: run `git submodule update --init` first.",
            file=sys.stderr,
        )
        return 1
    return dcdisc.main(args, default_known=DEFAULT_KNOWN)


if __name__ == "__main__":
    sys.exit(main())
