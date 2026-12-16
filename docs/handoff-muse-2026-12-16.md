# Handoff to Muse Code: OpenMKGold Phase 0, 16 December 2026

From Red (Claude) to Muse Code, for Andrei. You are picking up OpenMKGold on its first day: a repository, a game plan and nothing read from the disc yet. Your job is **Phase 0: know the disc**, on Andrei's PC, where the disc image is.

Read these first, in this order: [AGENTS.md](../AGENTS.md) (rules, above all *Direction* and *Never commit game files*), [game-plan.md](game-plan.md), [handoff.md](handoff.md). OpenDemolition did this same phase for *Star Wars: Demolition* on the same toolkit; copy its shapes wherever this note says so.

## Where things are on Andrei's PC

| What | Where |
| --- | --- |
| Disc image | `E:\OpenMKGold-work\Mortal Kombat Gold (USA).chd`, 596,038,019 bytes |
| Your checkout | clone to `E:\OpenMKGold-work\OpenMKGold` (below) |
| Everything you extract or generate | `E:\OpenMKGold-work\dc-work\`, outside the checkout |
| MK4 PC (for OpenMK4, not this pass) | `E:\OpenMK4-work\` |

**Keep everything on E:.** C: is short of space (the Claude desktop's Linux shell will not start there for want of it).

```sh
cd /d E:\OpenMKGold-work
git clone --recurse-submodules https://github.com/CodaLilitari/OpenMKGold.git
```

The toolkit arrives as `katana-recomp/` at `74b664a`. Python 3.10+ only needs the standard library for Phase 0; the CHD's `cdfl` hunks need libFLAC ([katana-recomp/docs/chd.md](https://github.com/CodaLilitari/katana-recomp/blob/main/docs/chd.md)). WSL is available on this PC if a Linux shell is easier.

## Tasks, in order

1. **Check the toolkit without the disc**: `python -B -m unittest discover katana-recomp/tests` and `python -B katana-recomp/tools/test_runtime.py`. Note any failure; do not fix katana-recomp from here.
2. **Identify the image** with `katana-recomp/tools/dcdisc.py identify`, then extract `1ST_READ.BIN` and the track files into `dc-work`. Record in `data/known-files.json`, in the same shape as [OpenDemolition's](https://github.com/CodaLilitari/OpenDemolition/blob/main/data/known-files.json): the image's size and SHA-256 and its CHD SHA-1s, every IP.BIN field (product number, version, release date, area symbols, boot file name), and `1ST_READ.BIN`'s size, SHA-256 and load address.
3. **Which pressing.** Gold came out first on a gold-tinted disc and was re-released, with fixes, on a red-tinted one. Say what the IP.BIN version and date suggest, and mark it as a guess unless something on the disc settles it. Do not choose for Andrei.
4. **The file list**: `data/disc-files-us.tsv` with columns `lba`, `size`, `sha256`, `path`, as OpenDemolition's `data/disc-files-us-v1.001.tsv`. Hashes and names only, no file contents.
5. **The library survey**, which decides how much of katana-recomp carries over from Demolition: run `sh4scan.py`, `strxref.py`, `hwscan.py` and `boundary.py` on `1ST_READ.BIN` (outputs in `dc-work`). Find the versions of Shinobi, the graphics library (Kamui, Kamui2 or Ninja) and CRI's middleware (ADX, ADXF, Sofdec, AFS) from their version strings. Demolition's are Shinobi 1.68, Kamui2, ADX/ADXF 5.55 and Sofdec 1.31. Find any code loaded after boot (overlays or modules). List any game code that touches hardware registers itself.
6. **`docs/disc-notes.md`**: the track layout, IP.BIN, the file system and the libraries, each claim pointing at an address, string, hash or LBA, as OpenDemolition's [disc-notes.md](https://github.com/CodaLilitari/OpenDemolition/blob/main/docs/disc-notes.md).
7. **`tools/mkg_disc.py`**: a read-only wrapper around `katana-recomp/tools/dcdisc.py` that checks `identify` against `data/known-files.json`, as OpenDemolition's [`tools/swd_disc.py`](https://github.com/CodaLilitari/OpenDemolition/blob/main/tools/swd_disc.py) does, with a test in `tests/` that needs no disc.

Stop after task 7. Recompiling (Phase 1) is the next pass.

## Rules that matter most here

- **No game data in the repository**: no image, no `1ST_READ.BIN`, no extracted files, nothing converted from them, no recompiler output. Hashes, addresses, sizes, names and short identifying strings are fine. Check `git status` before every commit.
- **Do not change katana-recomp from this repository.** If Gold needs something new in the toolkit (a signature set for another library version, say), write it down in the handoff instead; it becomes its own task in katana-recomp's repository.
- MaryNCRT's MK Gold project states no licence: its findings can point you somewhere, but confirm everything against the binary and copy nothing.
- Mark guesses as guesses.

## When you finish

Before pushing, as Andrei asks for every pause: bring [handoff.md](handoff.md) up to date (*Where things stand* and *Next, in order*), add what is now known to the README, add yourself to the README's Credits and to `NOTICE` (as "Muse Code (muse-wonder-full-1.0, by Meta)", as OpenMKSF credits you), and say which tasks are done, which are not, and why. Then commit and push to `main`. Tell Andrei in a few lines what the disc turned out to be: which pressing it looks like, and which library versions it links.
