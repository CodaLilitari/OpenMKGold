# Handoff to Muse Code: OpenMKGold Phases 1 and 2, from 16 December 2026

From Red (Claude) to Muse Code, for Andrei. Your Phase 0 was careful and well evidenced: thank you. This pass is longer and more autonomous: **recompile Gold, run it headless on katana-recomp's baseline, then put it in a window.** Work through the milestones in order, commit and push after each one, and stop at the stop conditions below.

Read first: [AGENTS.md](../AGENTS.md) (it changed today: see *Generic or game-specific* and *Addresses*), [handoff.md](handoff.md), [disc-notes.md](disc-notes.md), then katana-recomp's [AGENTS.md](https://github.com/CodaLilitari/katana-recomp/blob/main/AGENTS.md), [handoff](https://github.com/CodaLilitari/katana-recomp/blob/main/docs/handoff.md) and [headless.md](https://github.com/CodaLilitari/katana-recomp/blob/main/docs/headless.md). **OpenDemolition walked this exact road first**: its [startup.md](https://github.com/CodaLilitari/OpenDemolition/blob/main/docs/startup.md) and [handoff](https://github.com/CodaLilitari/OpenDemolition/blob/main/docs/handoff.md) are your map.

## Andrei's decisions (16 December 2026)

1. **The disc is US V1.006**, the CHD you identified. Other releases come later, as variants.
2. **You may change katana-recomp directly**, as long as katana-recomp's own tests and OpenDemolition's pinned reference cases still pass (below). Generic fixes belong there, not here.
3. **Goals** are set (SDL3, modern netcode, higher resolutions and widescreen, custom textures, mouse and keyboard). katana-recomp's play front end already has most of them for Demolition; this pass only has to get Gold onto it.

## A correction to Phase 0

The library versions differing from Demolition's does **not** block Phase 1. The baseline recompiles the libraries along with the game and runs them over katana-recomp's device models; it uses no signatures, and katana-recomp's signature matcher is not built yet. The signature sets you listed are for the native replacements that come after the baseline (Phase 3). Keep that list; it is right, it just comes later.

## Milestones, in order

**M1. Build.** Export the tracks (`tools/mkg_disc.py` or `katana-recomp/tools/dcdisc.py tracks … --require-cdfl`). There is no libFLAC on Windows here, so do the export in WSL, where `apt install libflac-dev` provides it, or point `KR_LIBFLAC` at a trusted DLL. Then `katana-recomp/tools/headless.py <1ST_READ.BIN> --scratch E:\OpenMKGold-work\builds --build-only`. Use `--cc` with clang or gcc; you found that the bare default fails here. Fix what the recompiler cannot handle, in katana-recomp, with tests. Unresolved indirect jumps fail loudly with addresses; the handoff lists how Demolition's were solved.

**M2. Boot headless.** Run to the first device wait, then onward: Midway and Eurocom logos (Sofdec movies on the YUV model), the title, attract mode. Count function entries and stop at virtual-cycle budgets, as OpenDemolition's cases do. Expect two Gold-specific gaps first:
- **Sound driver.** katana-recomp stands in for Demolition's AUDIO64 driver; Gold loads `MANATEE.DRV` too ([disc notes](disc-notes.md#is-there-code-outside-1st_readbin)). Find which one it really runs and what it asks of it. If Gold needs a stand-in for MANATEE, write it to the same pattern as `kr_aica.c`: requests in, mixer out, no chip model.
- **Kamui 1.10 and Ninja.** Find which one renders from the calls, not the strings. The tile-accelerator translator works on what reaches the hardware, so either should draw.

**M3. A fight, headless.** With a controller script ([maple.md](https://github.com/CodaLilitari/katana-recomp/blob/main/docs/maple.md#waiting-for-the-game)): the main menu, arcade mode, character select, one fight to its end. Then a two-player fight on ports A and B.

**M4. Reference cases.** `tools/check_startup.py` for Gold, on the model of OpenDemolition's: logos, title, character select, an arcade fight, a two-player fight, each with a cycle stop, counters and digests, the summaries pinned in `data/summary-sha256-us-v1.006.json`, and tests that need no disc. Check that Windows clang and Linux gcc (WSL) agree, as Demolition's do.

**M5. In a window.** Build katana-recomp's play front end (`tools/play.py`, SDL3, OpenGL 3.3; player mode can start straight from the CHD) and play Gold on the keyboard and a gamepad. **Look at the picture**: counters agreeing does not mean it is right (katana-recomp's handoff tells how Demolition's logo movies were green blocks). Put a few screenshots of our build running in `docs/screenshots/`, with how each was made; they are documentation, not game data. Try `--dump-textures` once, to confirm that custom textures will work for Gold.

Stop after M5, or at a stop condition.

## Keeping Demolition safe

Before pushing **any** katana-recomp change:

1. `python -B -m unittest discover tests` and `python -B tools/test_runtime.py --cc …` in katana-recomp.
2. OpenDemolition's 21 cases, with the changed toolkit: `python -B tools/check_startup.py RUNNER BOOT TRACKS --suite all` in an OpenDemolition checkout whose `katana-recomp/` is your changed commit, built from Andrei's Demolition files. They are probably under `E:\OpenDemolition-work-20261212`. Use the boot file and tracks whose hashes match OpenDemolition's `data/known-files.json`.
3. If you cannot find Demolition's files, or a case changes and you cannot show why the change is correct, **do not push to katana-recomp's `main`**. Push a branch, say so in the handoff, and carry on with Gold on that branch.

Push katana-recomp first, then move OpenMKGold's submodule pointer to that commit in a separate commit. Do not move OpenDemolition's pointer; note in katana-recomp's handoff that it can move when Andrei wants.

## Rules that matter most here

- **No game data in either repository**: no `1ST_READ.BIN`, tracks, generated C, builds, textures, sound or movie frames. Screenshots of our build are the one exception. Keep everything under `E:\OpenMKGold-work`. C: is short of space.
- **Direction**: the device models are the reference, not the product. Make them only as faithful as the baseline needs; register-level handling in the product needs a documented reason, one game function at a time ([AGENTS.md](../AGENTS.md#direction-a-port-not-an-emulation)).
- Every claim in `docs/` points at an address, hash, counter or file. Mark guesses as guesses.
- Nothing irreversible outside the repositories, and no releases or binaries published. Ask Andrei first.

## Stop conditions

- M5 is done.
- The same blocker has held for a long stretch with no new evidence. Write down what you tried and what you think it needs, and stop.
- Something needs Andrei's decision: a licence question, publishing builds, or a change to OpenDemolition's behaviour.

## When you finish, or stop

Bring this repository's [handoff.md](handoff.md) and README up to date, and katana-recomp's handoff and roadmap too if you changed it. Add your credits to both `NOTICE` files. Write the next handoff, then push. Tell Andrei in a few lines how far Gold got and what you saw on screen.

## Progress log (Muse Code, 16 December 2026)

**M1 done — clean first build, no katana-recomp changes needed.** In WSL (gcc, `KR_LIBFLAC=/usr/lib/x86_64-linux-gnu/libFLAC.so.14`, which is all `dcdisc.py` needs — it loads libFLAC by ctypes): `dcdisc.py identify` confirms the CHD as US V1.006 (`T-9701N`, boot file SHA-256 `05185248…e37a`); `tracks --require-cdfl` exported the three data tracks (1, 3, 53) plus `disc.toc` (53 tracks total, 50 of them audio) to `E:\OpenMKGold-work\tracks\`, and `1ST_READ.BIN` to `E:\OpenMKGold-work\boot\` (hash re-verified after extraction). Then `headless.py 1ST_READ.BIN --scratch E:\OpenMKGold-work\builds --cc gcc --build-only` succeeded outright: **8,019 functions → 28 C files (48.5 MB) in 29.5 s, 50 files compiled, runner at `builds\kr-headless-e4dt15p3\kr_headless`** (ELF x86-64). No unresolved-indirect-jump failures and no recompiler gaps at build stage, so katana-recomp stays untouched at `74b664a` and the Demolition guardrail is not yet in play. (OpenMK4's M4 is blocked meanwhile on one HKLM registry value that only Andrei can approve — recorded in that repo.)

**M2 done — boots headless through logos, title and attract.** The sound driver Gold installs is AUDIO64.DRV **v1.80c.2** (20,732 bytes; not MANATEE, which is never entered during boot). Three katana-recomp fixes, each behind the OpenDemolition guardrail (its 21 reference cases byte-identical before and after): layout recognition for 1.80c.2 (response `0x14A8`, positions `0x14F0`; `da43b75`/`5c8596e`), request dispatch on packet byte 0 only because Gold's host writes `0xFF` in byte 1 (`06a3d56`/`708b5a3`), and voice-struct position publication (`138bb02` + `75bf951`). The last was the boot blocker: the CRI host reads stream positions from the driver's per-voice structs (area `0x13600`, structs at `+0x400`, 64 bytes each, position at `+24` per 32-byte half), which the HLE never wrote, so the host consumed the uploaded driver's static bytes (the ASCII at `0x13A18`) as a position and requested a ~43 MB copy past the end of wave RAM, wedging the boot on the copyright frame. Two implementation traps worth recording: the area base is a measured layout constant for this driver version (header word `0xC4` reads `0xB600` at reset release, not `0x13600`), and the recognized area must survive interface invalidation, because the host rewrites interface header words ~1,700 cycles after the driver loads. Evidence (production build `kr-headless-l9dp4pr9`, `preview.py capture`, WSL gcc): request 900 = title screen ("PRESS START BUTTON"), rgb_sha256 `9f437302…d938`, [title.png](screenshots/title.png); request 3200 = attract cinematic (Shinnok/Quan Chi), rgb_sha256 `b389cecd…04a1`, [attract.png](screenshots/attract.png). Open items carried forward: GD command 40 is still unimplemented (fires once at boot, tolerated so far — semantics unknown), no open/play request packets are observed during boot (movie audio position stays 0; playback start path unmodelled), and the guest stops on its own at ~frame 3914 in headless runs (reason not yet pinned).

**M3 done — scripted arcade and 2P fights run headless.** One more katana-recomp fix was needed first (`04668cd`, Demolition 21/21 identical again): the first Start press hit an unresolved `braf` at `0x8C060A98` in the menu dispatch `0x8C060A60`, whose byte jump table (biased index `add #-60`, guard `cmp/hi`/`bt/s` with `shll2 r0` in the delay slot, `mova`/`mov.b`/`braf`) the analyzer rejected over that delay-slot shift; `_guarded_count` now allows a `shll2` that does not write the index before the guard. Scripts are `preview.py capture --script` strings (frames are virtual frames; `0008` Start, `0004` A, `0080`/`0040` Right/Left, `B` prefix = port B). Arcade: `1400:0008,1412:0000,1750:0004,1762:0000,2200:0004,2212:0000,3000:0004,3012:0000,3600:0004,3612:0000,4200:0004,4212:0000,4500:0080,4750:0084,4780:0080,4900:0000` walks title → menu (ARCADE) → character select → destiny tower → Cyrax vs Tanya; request 3600 is the "FIGHT!" banner (rgb_sha256 `d66b2f05…e1cc`) and request 4600 shows the round under way (timer 75, [arcade-fight.png](screenshots/arcade-fight.png), rgb_sha256 `803cd038…6a7a`). 2P joins from the fight's "PUSH START": adding `B4500:0008,B4512:0000,B5200:0004,B5212:0000,B5650:0040,B6050:0000` (and P1 confirms at 5100) reaches a versus round, Cyrax vs Baraka (request 5400, rgb_sha256 `3ab1d9c9…d20b`, [versus.png](screenshots/versus.png)). These scripts become reference cases in M4's checker. Fight audio is not yet heard from the stream path (see M2 open items); the fights themselves run at full speed headless.

**M4 done — reference cases pinned, Windows clang and WSL gcc agree.** New [tools/check_startup.py](../tools/check_startup.py) (modelled on OpenDemolition's checker) runs four cases (`logos`, `title`, `arcade`, `versus`) to fixed virtual-cycle targets, reduces each run to a small summary (frame, render/TA counters, sampled script presses, menu-dispatch hits at `0x8C060A60`), and verifies its SHA-256 against [data/summary-sha256-us-v1.006.json](../data/summary-sha256-us-v1.006.json) (`--record` re-pins). A `nodisc` case checks the no-disc path asks to return to the system menu instead of hanging. All four summaries are **identical between the WSL gcc build and the Windows LLVM clang build** (`C:\Program Files\LLVM\bin\clang.exe`, runner built with `headless.py --cc`), and repeat runs are bit-stable. The versus script in the checker drops the final two releases of the M3 exploratory script — they land past the 20G-cycle target and were never sampled.
