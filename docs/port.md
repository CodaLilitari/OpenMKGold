# The port: the game's own code in C

Started 22 December 2026. This page is for anyone who works on replacing the recompiled game with code of our own, the goal the [game plan](game-plan.md#true-port-beyond-recompilation) calls the true port. It covers how a routine is replaced, how it is checked, and what we know about the code that is still recompiled.

Eurocom's own code is 4,884 routines, 1,118,412 bytes. So far **176 routines, 30,948 bytes (2.8%), are C** in [`port/`](../port). `python3 -B tools/port coverage` counts again.

| File | What it does | Routines |
| --- | --- | ---: |
| [`process.c`](../port/process.c) | The scheduler's processes: making, finding and ending them | 29 |
| [`lists.c`](../port/lists.c) | Linked lists and stores of spare objects | 8 |
| [`objects.c`](../port/objects.c) | Objects, their parts and motions, and what each frame does to them | 84 |
| [`animation.c`](../port/animation.c) | Animations, poses, blending, and scripts of moving parts | 17 |
| [`vectors.c`](../port/vectors.c) | Angles, vectors, rotations | 28 |
| [`heap.c`](../port/heap.c) | The game's memory blocks | 5 |
| [`lights.c`](../port/lights.c) | The glow of explosions and projectiles | 5 |

## How a replacement fits in

The game always stays playable, because routines are replaced one at a time inside it. A line like this in `port/` is one replacement:

```c
PORT(8c06b300, 24) { (void)c; list_append(AR1, AR0); }
```

[`native/port-us-v1.006.csv`](../native/port-us-v1.006.csv) tells the recompiler to send every call of `0x8C06B300` there. The routine's work is an ordinary C function that the rest of the port calls directly. Both kinds of code work on the same memory, so each can call the other. The recompiled routine is still built, for [checking](#how-it-is-checked).

`tools/build_gold.py --no-port` leaves the port out. To find out whether a fault comes from it, compare the two builds.

## What the game's code is like

Gold was translated from the arcade game's assembly, and so was Mortal Kombat 4 for PC. Both still work the arcade's way:

- **Registers are memory.** Values pass from routine to routine in the arcade CPU's registers (a TMS320C32), kept as words in the page at `0x8C2F3000`.
- **Pointers count words.** `address / 4`, 24 bits. The port calls such a pointer a `ref`.
- **Everything is a process.** A fighter's move, a flame and a menu are each one of up to 64 processes. Every frame, each one whose wait is over gets a turn, which ends when it sets `LEAVE`. Its routine then starts again from the top on the next turn and goes on at the step it noted down.

| Address | In `port/` | Arcade register, and what it holds |
| --- | --- | --- |
| `0x8C2F3104`–`3120` | `AR0`–`AR7` | Pointers. `AR7` is the running process. |
| `0x8C2F3130`–`314C` | `R0`–`R7`, `F0`–`F3` | Values, whole or float |
| `0x8C2F3074` | `LEAVE` | Set when the running process gives up the CPU. Every routine on the way out returns at once. |
| `0x8C2F3128` | `FLAGS` | Status: `CARRY` 1, `ZERO` 4 |
| `0x8C2F30EC` | `RC` | Repeat counter: turns a loop has left |
| `0x8C2F30CC` | | Software stack pointer. The stack grows upwards. |
| `0x8C2F30E4`, `30E8` | | Index registers IR0 and IR1 |

MK4 PC has the same set: AR0 is `MK4.EXE 0x0053FFC4 (PC)` and R0 `0x0053FFEC (PC)`. It uses 16.16 fixed point where Gold and the arcade use floats. mk4decomp gives several of these words names of their own (`g_walkCallback` is R0, `g_framePauseFlag` is `LEAVE`), so read its notes with this table beside you.

Other landmarks:

| Address | What |
| --- | --- |
| `0x8C30CF6C` | The 64 processes, 532 bytes each (`struct process` in [`process.c`](../port/process.c)). `0x8C31546C` points to the first one to run. |
| `0x8C088060` | Runs them all. `0x8C088AE0` is the frame's work around it. |
| `0x8C2F716C`–`7184` | The lists objects are drawn from |
| `0x8C2F7188` | The list of objects that move by themselves |
| `0x8C2F7168`, `7190`, `7198` | Stores of spare objects, parts and motions |

The structures are in [`mkg_game.h`](../port/mkg_game.h).

## The map

[`symbols/mkg_us_v1.006-routines.csv`](../symbols/mkg_us_v1.006-routines.csv) lists every routine of the game with its size and its twins: the routine of MK4 PC (the 1998 CD release) and of the arcade program (version 3.0) that comes from the same source. A twin tells you what a routine is for, and the PC one often has a name from [mk4decomp](https://github.com/nathan-casabieille/mk4decomp).

| | Confirmed | Likely | Guess | Together |
| --- | ---: | ---: | ---: | ---: |
| Twin in MK4 PC | 2,029 | 1,785 | 109 | 3,923 |
| Twin in the arcade program | 552 | 664 | 40 | 1,256 |

4,006 routines have at least one twin, 75% of the bytes. 1,410 have a name from mk4decomp and 136 one of ours.

**How the pairs were found.** A script reduces each routine to what a different compiler leaves alone: the arcade registers it writes, in order, its constants, structure offsets, strings and calls. Rare matches give the first pairs. Their calls, callers, shared variables and neighbours give the rest, because the programs keep their routines in the same order. The `evidence` column has the counts for each pair. `calls 7/8`: of the 8 calls to and from it whose other end has a twin, the PC routine has 7 as well.

- **Confirmed:** at least two independent kinds of evidence agree and none disagrees.
- **Likely:** one does.
- **Guess:** only its place in the order and its general shape fit.

**How often it is right.** The arcade pairs were found separately, by comparing Gold with the arcade program. They give a check the PC pairs never saw: when an arcade routine calls another, the PC twin should call the twin. It does so 1,660 times out of 1,664 (99.8%). We also read 24 random likely and guessed pairs side by side, and 21 looked right. The other three rested on likeness alone, two of them with routines of the PC's C library. All pairs of that kind have since been left out, and so has one more that turned out wrong on reading (`0x8C0ECC60`).

**What it cannot tell.** A routine with no twin may be new in Gold, or changed beyond recognition. Only one of the first 124 has one, because they are Gold's own Dreamcast layer. The scripts that made the pairs are not in the repository yet.

## Replacing a routine

You need your own `1ST_READ.BIN` and disc image (`BOOT` and `TRACKS` below). The tools only read them, and their work folder must be outside the checkout.

1. **Choose from the bottom up.** Take a routine whose calls are all C already or go to code you are replacing too. `python3 -B tools/port list BOOT 8c065c00 8c066c00` shows a stretch: sizes, twins, who calls it and what it calls.
2. **Read it:** `python3 -B tools/port read BOOT 8c066b20`. This prints short pseudo-code, along with the registers it takes and the ones something may read afterwards. What it prints is made from the game's code: **read it, never commit it**. The twins help, MK4 PC above all.
3. **Write it in C** by what it does, not line by line. Use the structures in `mkg_game.h` and give things names. Then add its `PORT` line.
4. `python3 -B tools/port table` updates the table and [the online revision](#online-play).
5. **Check it:** `python3 -B tools/port check BOOT TRACKS --work FOLDER --only 8c066b20`, and everything together before you commit. If it says a routine was never compared, add a line for it to `ON_OBJECTS` in [`check.py`](../tools/port/check.py), which says what to call it with.

What the C has to respect:

- **Write through `EDIT` or `GLOBAL` only.** They mark the memory page. Rewind and online play copy only marked pages. `VIEW` gives a pointer for reading.
- **Leave what others read.** Some code goes on with values a routine left in the arcade's registers. `read` lists them after "may be read afterwards". The C must leave the same values there. All other registers are free.
- **Spend the same time.** `spend(ROUTINE)` for each routine the original enters, and for each jump back in a loop the number `read` shows as `(+17)`. Then the game reaches every interrupt at the same moment.
- **Call the game through `port_call`.** It holds interrupts back, since one would unwind the C function that is waiting.
- **Return at once when `LEAVE` is set** after calling something that may set it.
- **Not every address is free.** The [enhancements](../native/enhancements-us-v1.006.csv) already stand at some. `table` says so if you pick one. Call those with `port_call`.

The [clean-room rules](../AGENTS.md#clean-room) hold here too. mk4decomp's names and notes may help, with credit. Its C stays out.

## How it is checked

`tools/port check` builds the game with every routine wrapped. When one that is in C is called, ours runs first on a second copy of the memory. Then the recompiled one runs on the real memory, and the two are compared: every word either of them wrote, the registers the SH-4 keeps, the result and the time. The game goes on from the original's work, so a check never changes a run. Only what is thrown away may differ: the dead part of the two stacks, and arcade registers that nothing can read again. If a routine called through a pointer might read one, it counts as read.

The [seven reference cases](game-plan.md#phase-2-the-baseline) do not call everything. Routines that only take numbers also get random ones. Others are tried on objects of the running fight, whose memory is then put back.

| 22 December 2026, all 176 routines | Result |
| --- | --- |
| Calls compared in the seven cases | 1,930,152 in 169 routines, 0 differences |
| The other 7, and all 28 in `vectors.c`, on random numbers | 20,000 calls each, 0 differences |
| Calls that took another time | 0 |
| Memory written without marking its page | 0 |
| Seven cases against their pinned results, [to the cycle](#time-and-interrupts) | All seven the same |
| The same with the C always running, as in play | Every counter the same. Two stop 8 and 16 cycles apart. |
| An explosive knockout with all effects, played by both builds | 16 of 16 pictures the same. After 640 frames, 25 words of memory differ, all on the two stacks. |
| Two builds with the port online, 40 ms of lag ± 10, rollback 8, one whole fight | All 6,066 checks of the whole memory the same, with 10 and 23 rollbacks |
| A build with the port against one without, online | Refused both ways: `the host plays another build` |

Without a disc, [`tests/test_port.sh`](../tests/test_port.sh) runs lists, processes, memory blocks, objects and animations on made-up memory. CI does that on Windows, Linux and macOS.

**A mistake worth knowing about.** The first check of 113 routines passed although some registers were wrong: the analysis behind it stopped at the game's 134 jump tables, and it lost about 1,000 calls whose target the compiler works out in several steps. Now it follows both. Of some 14,900 calls, 153 are left whose target is only known while the game runs. Thirteen routines then turned out to leave a different value in a register that something might read. They have been corrected.

## Time and interrupts

The recompiled game counts virtual time and takes an interrupt between two instructions when one is due. A C routine takes none until it returns, at most a fraction of a millisecond of virtual time later. That does not change the game, but a run then stops at another cycle than the recompiled one.

For tests, `MKG_PORT_EXACT=1` gives the recompiled routine the call whenever an interrupt is due within the number in its `PORT` line, the longest the routine takes. A run is then the same to the cycle with or without the port. `tools/check_startup.py` always sets it, so the pinned results hold for both.

## Online play

Two sides of a match compare their whole memory. Two different ports leave different values in dead registers, which would look like a fault. So a room only takes players with the same port: `tools/port table` writes a number made from the sources into [`mkg_port_revision.h`](../port/mkg_port_revision.h), and [`mkg_roster.c`](../native/mkg_roster.c) adds it to the rules both sides must share. **From the first release with the port on, both players need the same version.**

## What is left

- **From the bottom up, 1,880 more routines (357,342 bytes) can follow** with nothing recompiled below them. 242 others (162,020 bytes) call through a pointer or into a library themselves, and 2,524 depend on those.
- **The libraries come alongside:** sound, movies, graphics and system code ([true port 1](game-plan.md#true-port-1-finish-sdk-and-middleware-independence)).
- **The cases reach only 1,090 routines**, 21% of the bytes. More of the game has to be played by script as the port reaches it: every fighter, arena, fatality and menu.
