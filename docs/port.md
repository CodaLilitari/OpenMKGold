# The port: the game's own code in C

Started 22 December 2026. This page is for anyone who works on replacing the recompiled game with code of our own, the goal the [game plan](game-plan.md#true-port-beyond-recompilation) calls the true port. It covers how a routine is replaced, how it is checked, and what we know about the code that is still recompiled.

Eurocom's own code is 4,884 routines, 1,118,412 bytes. So far **4,168 routines, 833,176 bytes (74%), are C** in [`port/`](../port). `python3 -B tools/port coverage` counts again. That is all but a few single routines of the fight: what the two do to each other, from walking and punches to special moves, weapons and missiles, how the computer decides what to do, the effects, the win poses and all fatalities. Most of what leads from one match to the next is C as well: the rounds, the arenas, the ladder, continues, the Kombat Kodes, the list of the best and the credits. The menus, saving and the drawing are still recompiled.

| Files in `port/` | What they do | Routines |
| --- | --- | ---: |
| `process.c`, `lists.c`, `heap.c`, `stack.c` | The scheduler's processes, linked lists, memory blocks, the arcade's software stack | 62 |
| `objects.c`, `animation.c`, `playing.c` | Objects and their parts, animations, and playing one while a move waits for it | 199 |
| `vectors.c`, `chance.c` | Angles, vectors, rotations, and random numbers | 39 |
| `particles.c`, `projectiles.c`, `hits.c`, `lights.c` | Sparks and dust, projectiles, blood, the glow of explosions | 51 |
| `effects.c`, `effects_moves.c`, `explosion.c` | Fire, smoke, rings, lightning, acid, and a man blown to pieces | 199 |
| `camera.c`, `ring.c`, `scene.c` | What the camera is made of, how the two stand to each other and the edge of the arena, clearing a scene | 45 |
| `camera_work.c` | Where the camera goes: following the fight, the views before it, the curves in a finishing scene | 67 |
| `match.c`, `buttons.c`, `sounds.c` | Who fights and which round it is, what a button starts, which sound plays when | 157 |
| `rounds.c`, `continues.c`, `arenas.c` | One round and one match after the other, the countdown for whoever has lost, and the arenas with what moves in them | 104 |
| `ladder.c`, `versus.c`, `kodes.c` | The arcade game's ladder, the screen before a match of two players, and the Kombat Kodes they can enter there | 129 |
| `bars.c`, `messages.c`, `texts.c`, `best.c`, `credits.c` | What is written on the screen: health and names, the texts for a row of blows, the list of the best, the credits | 87 |
| `looks.c` | How a fighter is put together, and the characters' costumes | 35 |
| `moves.c`, `blows.c` | [The scripts](#how-a-move-works) moves are written in, and what happens when a blow lands | 148 |
| `fighters.c`, `stances.c`, `states.c`, `air.c`, `throws.c` | What a fighter does himself | 553 |
| `reactions.c` | What is done to him: all 192 reactions to blows, blocking, falling, getting up | 374 |
| `specials.c`, `goro.c`, `own_moves.c` | The characters' special moves, what only Goro does, and states that only some have a use for | 326 |
| `shots.c` | Everything that is thrown or shot, from Scorpion's spear to Sektor's rockets | 234 |
| `weapons.c` | Taking a weapon out, losing it, picking it up, and the blows with each | 121 |
| `drone.c`, `thinking.c`, `drone_moves.c`, `answers.c` | The fighter the computer plays: what he sees, what he is up to, and how he answers each move | 319 |
| `fatalities.c`, `finish_parts.c`, `scenes.c` | How a match ends: win poses, the first fatalities, and [what a scene is made of](#how-a-fatality-works) | 350 |
| `second_fatalities.c`, `seconds1.c`–`seconds8.c` | The second fatalities, the fan and the spikes | 533 |
| `last_foe.c`, `places.c` | The end of the last opponent, and the places for models that are read during a fight | 36 |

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

## How a move works

Each fighter has one process. What it does is a routine, and there are three layers of them:

- **States have numbers.** A button, the stick or the computer chooses one, from a list of routines. `do_move` (`0x8C0E5680`) takes the number of the list as a bit in the upper half, and the place in it below.
- **Most routines only begin a script,** a list of words at a fixed address. The top byte of a word is a command: play this animation, try this blow, go forward at this speed, turn round. [`moves.c`](../port/moves.c) has them. A script ends by going on in a routine again.
- **A blow is a box** ahead of the fighter, with three reactions for the other one: standing, in the air and blocking. [`blows.c`](../port/blows.c) tests it. If it lands, the other one's process starts over in the routine that the reaction's number stands for.

`doing` in his process says what he is at. The others ask for it: the computer to answer a move, a throw to know that it still holds. Numbers from `0x1000` are for a man who is getting over something, from `0x2000` for a stance, from `0x4000` for one who staggers or blocks, and the small ones are attacks.

| Address | List | Entries |
| --- | --- | ---: |
| `0x8C3275F0` | States: uppercut, low punch and so on (bit 1 for `do_move`) | 89 |
| `0x8C32FB2C`, `0x8C329080`, `0x8C327754`, `0x8C31D8B0` | More of them (bits 2, 4, 8 and 32) | 42, 44, 5, 8 |
| `0x8C32AF18` | Reactions to a blow. The numbers stand behind the routines in [`reactions.c`](../port/reactions.c). | 216 |
| `0x8C32DB24`, `DBF0`, `DC98`, `DD10`, `DD60` | Five lists of blows. The third is for missiles. | |
| `0x8C32EE80` | The weapons, 8 words each: its kind, its model, how it is held, what the buttons do with it, how he stands and walks ([`weapons.c`](../port/weapons.c)) | 22 |
| `0x8C322268` | The scripts' commands | 120 |
| `0x8C3364F8` | Names of the characters, in the order of their numbers | 24 |

The scripts themselves are written by long routines at start-up, one word at a time. Those are still recompiled.

## How a fatality works

- **It begins like a special move.** The buttons are recognised the same way. The condition that goes with them asks `may_finish` ([`stances.c`](../port/stances.c)), which says yes when the round is won and the loser stands there dizzy. Each also wants him at a certain distance.
- **A first fatality is a pair of scripts.** The winner's process brings the loser before him, starts a script of the loser's own and becomes the winner's script ([`fatalities.c`](../port/fatalities.c)). The scripts' commands play the animations and start further processes: a head that rolls, blood that runs, a camera that turns ([`finish_parts.c`](../port/finish_parts.c)).
- **A second fatality is a scene with a director,** a process that waits, starts the next thing and waits again. It and all others in the scene keep the two men in their own words 13 and 14. The camera runs along curves, and the end is mostly shown three times, from three sides ([`second_fatalities.c`](../port/second_fatalities.c)).
- **Models that only a scene needs are read from the disc then,** into one of four places ([`places.c`](../port/places.c)). Whoever ends the scene gives them back.

## The map

[`symbols/mkg_us_v1.006-routines.csv`](../symbols/mkg_us_v1.006-routines.csv) lists every routine of the game with its size and its twins: the routine of MK4 PC (the 1998 CD release) and of the arcade program (version 3.0) that comes from the same source. A twin tells you what a routine is for, and the PC one often has a name from [mk4decomp](https://github.com/nathan-casabieille/mk4decomp).

| | Confirmed | Likely | Guess | Together |
| --- | ---: | ---: | ---: | ---: |
| Twin in MK4 PC | 3,810 | 237 | 25 | 4,072 |
| Twin in the arcade program | 552 | 664 | 40 | 1,256 |

4,136 routines have at least one twin, 77% of the bytes. 1,442 have a name from mk4decomp and 388 one of ours.

**How the pairs were found.** A script reduces each routine to what a different compiler leaves alone: the arcade registers it writes, in order, its constants, structure offsets, strings and calls. Rare matches give the first pairs. Their calls, callers, shared variables and neighbours give the rest, because the programs keep their routines in the same order. The `evidence` column has the counts for each pair. `calls 7/8`: of the 8 calls to and from it whose other end has a twin, the PC routine has 7 as well.

- **Confirmed:** at least two independent kinds of evidence agree and none disagrees, or the two have been compared by running them (`compared in OpenMK4`, see below).
- **Likely:** one does.
- **Guess:** only its place in the order and its general shape fit.

**How often it is right.** The arcade pairs were found separately, by comparing Gold with the arcade program. They give a check the PC pairs never saw: when an arcade routine calls another, the PC twin should call the twin. When the map was made, it did so 1,660 times out of 1,664 (99.8%). We also read 24 random likely and guessed pairs side by side, and 21 looked right. The other three rested on likeness alone, two of them with routines of the PC's C library. All pairs of that kind have since been left out, and so has one more that turned out wrong on reading (`0x8C0ECC60`).

The best check is [OpenMK4](https://github.com/CodaLilitari/OpenMK4/blob/main/docs/port.md), which carries this port over to MK4 PC and compares it there with the original, call by call. By 23 December 2026 that had run 3,239 of the pairs, and 3,206 of them were right (99.0%). Most of the wrong ones were rows of look-alikes, each paired with its neighbour's twin (`0x8C127020`–`7320`, `0x8C0811C0`–`1820`). They are corrected, and 132 pairs are new.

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
- **Keep FR12 to FR15 if the original saves them.** The matrix code at `0x8C16E560`–`0x8C16E6A0` spoils them, and a recompiled caller may still need them.
- **Spend the same time.** `spend(ROUTINE)` for each routine the original enters, and for each jump back in a loop the number `read` shows as `(+17)`. Then the game reaches every interrupt at the same moment.
- **Return at once when `LEAVE` is set** after calling something that may set it.
- **Mind the interrupts.** The runtime takes one by throwing away every C function that is running. So call the game through `port_call`, which holds interrupts back until it returns. Go on in another routine with `port_go_on`, as the very last thing. If one of the port's own functions may do that and you still have something to do after it, call it through `port_hold`.
- **Let a process wait with the helpers.** `process_sleep(frames, routine, step)` gives up the CPU. `process_call(c, function, routine, step)` runs something that takes several frames, and the process then goes on in `routine` at that step.
- **Not every address is free.** The [enhancements](../native/enhancements-us-v1.006.csv) already stand at some. `table` says so if you pick one. Call those with `port_call`. If C did their work itself, the enhancement would be gone, so `check` refuses that.

The [clean-room rules](../AGENTS.md#clean-room) hold here too. mk4decomp's names and notes may help, with credit. Its C stays out.

## How it is checked

`tools/port check` builds the game with every routine wrapped. When one that is in C is called, the recompiled one runs first. Then ours runs on a copy of the memory as it was before, and the two are compared: every word either of them wrote, the registers the SH-4 keeps, the result and the time. The game goes on from the original's work, so a check never changes a run. Routines called inside are checked the same way, each depth with a copy of its own. Only what is thrown away may differ: the dead part of the two stacks, and arcade registers that nothing can read again. If a routine called through a pointer might read one, it counts as read.

The console's libraries talk to the hardware, so a call to them can't be made twice. The checker notes what the original's call changed, and ours gets the same. A call that an interrupt came into is left out, because what the handler did isn't the routine's work.

The [seven reference cases](game-plan.md#phase-2-the-baseline) call only part of the game, so there are four more ways:

- **Random numbers** for routines that only take numbers.
- **Trials on the running game.** Every 100 frames, routines are called on objects and fighters of the scene, with the registers [`check.py`](../tools/port/check.py) names for them, or with plausible ones. Each trial is then repeated with other values in some of the words that the original read: what another object has there, nothing, a bit more or less, or a number from the routine's own code. What leads to code that no comparison has reached stays, and the next change comes on top. So a routine finds its own way to its rare branches.
- **Simulated moves** (`--moves 90`). In a fight, one of the two begins a move, now and then with a weapon in his hand. Then 90 frames of the game's logic run with random buttons. All states, all reactions and all routines that begin a script take their turn. The libraries hear nothing of it.
- **Whole fatalities** (`--fatalities all`). Each of the 20 characters on the selection screen wins his match. Then both of his fatalities are played to the end: by the original, by ours, and once more with every call compared. The memory has to be the same afterwards. The scripts of buttons are in [`finish.py`](../tools/port/finish.py).

After each trial the memory is put back. Some make no sense where they are tried. One is given up if it crashes, hangs, uses an address that is no memory, reads what is left below the stack, writes through a null pointer, goes through something that is no list or spoils the lists of objects. While its pointers are plainly wrong, nothing is compared, because then it is chance which of two writes comes first.

At the end, `check` says how much of the originals' code ran in a comparison, and how many of its conditional jumps were taken in one. `--unseen` lists the rest. Look at those shares, not only at the number of calls: a branch that never ran proves nothing.

| 23 December 2026, all 4,168 routines | Result |
| --- | --- |
| Calls compared in the seven cases, trials and simulated moves included | 49,445,232. They showed two slips, mended since (below). |
| The originals' code that ran in one of them | 266,534 of 286,141 instructions (93.1%), 4,668 of 6,475 conditional jumps (72.1%) |
| The 31 that only take numbers, on random ones | 20,000 calls each, 0 differences |
| Calls that took another time | 0, once those two were mended |
| Memory written without marking its page | 0 |
| All 40 fatalities, played whole by the original and by the port as in play | The same memory for 38 of them, one of those a picture later. The other two came out a frame earlier or later. |
| Seven cases against their pinned results, to the cycle | All seven the same |
| The same with C all the time | All seven the same again, to the cycle |
| An explosive knockout with all effects, played by both builds | 16 of 16 pictures the same. After 640 frames, 48 words of memory differ, all on the two stacks and in the arcade's registers. |
| Two builds with the port online, 40 ms of lag ± 10, rollback 8, one whole fight | All 6,066 checks of the whole memory the same, with 11 and 61 rollbacks |
| A build with the port against one without, online | Refused both ways: `the host plays another build` |

**The two slips** only showed in trials. `0x8C0E38C0` told its caller to stop even when there was no process to end, and `0x8C132D80` took a place number of -1 for a very large one, which would have ended the program. The twelve routines around them have been compared again since, in 988,499 calls. Four of those still differ: a made-up list and a made-up phase of the game make `0x8C1365C0` jump to where no routine begins.

28 routines never came up in this round. All but two of them had in an earlier one: `0x8C099500`, which nothing calls, and `0x8C0EC640`. We read those beside the original instead.

**Still to be repeated with this batch:** every call in all 40 fatalities, and playing them [to the cycle](#time-and-interrupts). That round takes an hour. It last ran with the 3,786 routines of the batch before, on the same day. Together with the seven cases it compared 68,283,138 calls, with 0 differences and the same memory at the end of each fatality.

Not tested yet: the port on a real Windows PC with sound, a match between two homes, and playing it by hand.

Without a disc, [`tests/test_port.sh`](../tests/test_port.sh) runs lists, processes, memory blocks, objects, animations and blows on made-up memory. CI does that on Windows, Linux and macOS.

**Three mistakes worth knowing about.**

- The first check of 113 routines passed although some registers were wrong. The analysis behind it stopped at the game's 134 jump tables, and it lost about 1,000 calls whose target the compiler works out in several steps. Now it follows both. Of some 14,900 calls, 153 are left whose target is only known while the game runs. Thirteen routines then turned out to leave a different value in a register that something might read. They have been corrected.
- The first 1,614 routines passed 30 million comparisons with a mistake among them, in a branch that only runs for the winner of a round. The trials with other values found it, and about ten smaller ones: a few cycles here, a register there.
- The first 3,786 routines passed as well, but two of the 40 fatalities ended a frame late. Every 6,350 cycles the runtime looks after its timers, and the checker took that for an interrupt. So it had left out every call that takes longer, and with it each one that plays a sound (54,433 cycles). Now it compares them. One of the longer routines was wrong, in a register of the SH-4, and 72 `PORT` lines gave too short a time, which is what had made the two late. `check` now fails for such a line.

## Time and interrupts

The recompiled game counts virtual time and takes an interrupt between two instructions when one is due. A C routine takes none until it returns, at most a millisecond of virtual time later. That does not change the game, but a run then stops at another cycle than the recompiled one, and now and then a picture comes a frame earlier or later.

For tests, `MKG_PORT_EXACT=1` gives the recompiled routine the call whenever an interrupt is due within the number in its `PORT` line, the longest the routine takes. A run is then the same to the cycle with or without the port. `tools/check_startup.py` always sets it, so the pinned results hold for both. The runtime looks for interrupts at least every 6,350 cycles, so in such a run only the routines that take less are C, 1,395 of them. The longer ones are tested by comparing their calls, and by runs with C all the time.

**A routine that waits for the disc stays recompiled in play.** Several pictures go by while it waits. In its interrupts the game counts them and reads the controllers, and C would hold those back until the wait is over. We tried it with four fatalities: they went on, but the game came out 4 to 6 frames off. So such a routine says 4000000 in its `PORT` line, more than a frame, and then the recompiled one always runs. There are 56. Most read the models or sounds that a scene or a match needs, or go on in a routine that does. They are C all the same, for the day the disc is ours too, and compared like the others. Two more say it because recompiled code calls them for much longer work than usual: the one that walks a list (`0x8C06B680`), which all the drawing hangs on, and the one that plays a sound by its number (`0x8C12FD80`), because number 0 stops 64 voices.

## Online play

Two sides of a match compare their whole memory. Two different ports leave different values in dead registers, which would look like a fault. So a room only takes players with the same port: `tools/port table` writes a number made from the sources into [`mkg_port_revision.h`](../port/mkg_port_revision.h), and [`mkg_roster.c`](../native/mkg_roster.c) adds it to the rules both sides must share. **From the first release with the port on, both players need the same version.**

## What is left

654 routines, 261,044 bytes. The enhancements stand at another 62. Leaving out what only writes tables, 83% of the code is C.

| What | Where | Routines | Bytes |
| --- | --- | ---: | ---: |
| **Writing the scripts:** routines that run once at start-up and do nothing but write scripts and tables, one word at a time. They are data in the shape of code. | listed at `0x8C58F44C` | 37 | 111,296 |
| **The menus** | `0x8C152000`–`0x8C166B80` | 253 | 71,872 |
| **Gold's own layer** under it all: memory, files, sound, the console | up to `0x8C066220` | 168 | 32,576 |
| **The rest of the course of a game:** the tick that calls everything, the screens for a memory card, the process with which a player moves a choice (`0x8C094440`), and small helpers, some of which nothing calls | `0x8C088060`–`0x8C0989E0` | 66 | 19,902 |
| **Drawing** | `0x8C166B80`–`0x8C16E740` | 45 | 14,636 |
| **Single ones in the fight,** many of them the tails described below | everywhere else | 85 | 10,762 |

- **From the bottom up, 453 of them (112,160 bytes) can follow** with nothing recompiled below them. 130 others (116,852 bytes) call through a pointer or into a library themselves, and 71 depend on those.
- **Next are the menus.** MK4 PC has twins for 196 of the 253.
- **Drawing** goes together with the graphics library.
- **The libraries come alongside:** sound, movies, graphics and system code ([true port 1](game-plan.md#true-port-1-finish-sdk-and-middleware-independence)).
- **Some "routines" are none.** A few dozen of the 4,884 are only the tail of another one, cut off because some number in the data looks like its address. They go when the routine before them does, and are not ported.
