# The port: the game's own code in C

The [native desktop player](native.md) builds entirely from C. It runs without a recompiled executable. This page covers the game functions in [port](../port) and the separate developer build used to compare their behavior against the original.

The reference is Gold US V1.006 `1ST_READ.BIN`, SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`. The original map covers 1,118,412 bytes across 4,884 candidate entries. Two reports answer different questions.

- `python3 -B tools/port coverage` counts 4,691 individual `PORT` definitions covering 985,906 mapped bytes (88.15%). This measure excludes host services and table initialization.
- `python3 -B tools/port native` accounts for the entire map. It includes 32 more named C entry points from [engine](../engine), 69 fragments or alignment entries, 37 writers of preinitialized tables and 55 internal platform entries superseded by native services. The last three groups need no individual dispatch. Use `--list` to see each classification and `--boot PATH` to check the startup tables.

These are static counts. The [behavior comparisons](#how-it-is-checked) record the paths actually exercised.

| Files in `port/` | What they do | Routines |
| --- | --- | ---: |
| `process.c`, `lists.c`, `heap.c`, `stack.c` | The scheduler’s processes, linked lists, memory blocks and the arcade’s software stack | 64 |
| [`choosing.c`](../port/choosing.c), [`menus.c`](../port/menus.c) | Character selection, menu buttons, title and demo controls, score reset and starting a match | 101 |
| `objects.c`, `animation.c`, `playing.c` | Objects and their parts, animations, and playing one while a move waits for it | 199 |
| `vectors.c`, `chance.c` | Angles, vectors, rotations, and random numbers | 39 |
| `particles.c`, `projectiles.c`, `hits.c`, `lights.c` | Sparks and dust, projectiles, blood, the glow of explosions | 51 |
| `effects.c`, `effects_moves.c`, `explosion.c` | Fire, smoke, rings, lightning, acid, and a man blown to pieces | 199 |
| `camera.c`, `ring.c`, `scene.c` | The camera, the fighters’ positions relative to each other and the arena edge, and clearing a scene | 44 |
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
| `tick.c`, `ticks.c`, `resources.c`, `controllers.c`, `configuration.c` | Scheduler, startup, resource requests and input | 28 |
| `front.c`, `attract.c`, `button_repeat.c`, `start_buttons.c`, `intertitles.c` | Front end, demonstrations, titles and button repeat | 61 |
| `options.c`, `pause.c`, `card_menu.c`, `practice_keys.c` | Options, pause, VMU screens and practice controls | 95 |
| `selection.c`, `labels.c`, `outfits.c`, `teams.c`, `tournament.c`, `results.c`, `endurance.c`, `theatre.c` | Selection, labels, outfits, team and tournament play, results and theatre | 98 |
| `draw_device.c`, `draw_input.c`, `draw_objects.c`, `draw_strips.c`, `draw_textures.c`, `draw_view.c`, `drawmath.c`, `rotations.c` | Scene submission, objects, strips, textures and transforms | 74 |
| `arena_setup.c`, `stage_events.c`, `stage_objects.c`, `bursts.c`, `circles.c` | Arena events and objects, particle bursts and circular effects | 31 |
| `fight_helpers.c`, `hit_displays.c`, `play_extra.c` | Fight helpers, hit feedback and additional animation controls | 34 |

## How a replacement fits in

The player builds a registry from declarations such as this one in `port/`.

```c
PORT(8c06b300, 24) { (void)c; list_append(AR1, AR0); }
```

For comparisons only, [`native/port-us-v1.006.csv`](../native/port-us-v1.006.csv) tells the recompiler to send every call of `0x8C06B300` there. The routine's work is an ordinary C function that the rest of the port calls directly. Both kinds of code work on the same memory, so each can call the other. The recompiled routine is still built, for [checking](#how-it-is-checked).

`tools/build_gold.py --no-port` leaves the port out. To find out whether a fault comes from it, compare the two builds.

### Calling an enhancement from C

Some hooks read the return address in the SH-4 procedure register to tell different calls apart. For example, [the versus screen](../port/versus.c) loads both players through `0x8C0EC620`. The returns to `0x8C13C058` and `0x8C13C094` identify P1 and P2. Without that distinction the [roster](../native/mkg_cyber.h) can load the underlying fighter’s art. Use [`port_call_at`](../port/mkg_port.h) with the original return address at such sites. It saves and restores the caller’s register. For a new object from a script, use [`object_from_script_at`](../port/mkg_game.h).

The routine comparison runs without these enhancements. Check the [synthetic calls](../tests/test_port.c) and a real enhanced match as well. [The costume test](../tools/check_costumes.py) uses both controllers on one portrait.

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

The original startup routines write the scripts one word at a time. The disc already contains those values. The native player uses the initialized data directly. [The verification tool](../tools/port/assets.py) checks the table writes against that data.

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

The [reference cases](game-plan.md#phase-2-the-baseline), eight by now, call only part of the game, so there are four more ways:

- **Random numbers** for routines that only take numbers.
- **Trials on the running game.** Every 100 frames, routines are called on objects and fighters of the scene, with the registers [`check.py`](../tools/port/check.py) names for them, or with plausible ones. Each trial is then repeated with other values in some of the words that the original read: what another object has there, nothing, a bit more or less, or a number from the routine's own code. What leads to code that no comparison has reached stays, and the next change comes on top. So a routine finds its own way to its rare branches.
- **Simulated moves** (`--moves 90`). In a fight, one of the two begins a move, now and then with a weapon in his hand. Then 90 frames of the game's logic run with random buttons. All states, all reactions and all routines that begin a script take their turn. The libraries hear nothing of it.
- **Whole fatalities** (`--fatalities all`). Each of the 20 fighters on the original grid wins a match. From the same starting state, [the driver](../tools/port/finish.py) runs each finisher four ways. It uses the original routines, the port with exact timing, the port at normal play timing and the checker that compares individual calls. It compares the hardware `vblank-in` deadlines in the [snapshots](../katana-recomp/runtime/src/kr_dev.c) before counting different words and the logic tick offset. If the port and original land one refresh apart, it advances the earlier save by one safe point and reports the initial tick offset. Unequal deadlines after that fail the check. The individual-call checker must match the original without this adjustment. The checker itself must leave memory unchanged. Exact mode must keep the same tick count. Normal play timing allows a one-tick offset in either direction. The driver resumes each player to the same subsequent call to `GAME_TICK` (`8C088AE0`) and fails on any remaining difference in live memory.

At a fixed video frame the interrupt can land partway through a draw. [The comparison](../tools/port/finish.py) still reports that sample. The logic-tick comparison excludes the existing arcade scratch registers and discarded stack space, then reports two categories separately.

- The interrupt handler at `8C0465BA` has returned. Its saved stack pointer at `8C046720` and previous stack contents from `8C5995E0` up to `8C599708` (exclusive) are stale.
- With deferred interrupts only, four measurements of rendering time can differ. The stores at `8C03B692` and `8C03B25E` record counter `TCNT0` at `8C5F2334` and `8C5F233C` respectively. The stores at `8C03BDD2` and `8C03BB92` record the elapsed counts at `8C5F2338` and `8C5F2340`. For the last one, `8C03BA84` loads base `8C5F22F4`, and the calculation at `8C03BB84`–`8C03BB92` subtracts the current counter from the sample at offset 72 and saves the result at offset 76. Exact mode still checks all four words.


After each trial the memory is put back. Some make no sense where they are tried. One is given up if it crashes, hangs, uses an address that is no memory, reads what is left below the stack, writes through a null pointer, goes through something that is no list or spoils the lists of objects. While its pointers are plainly wrong, nothing is compared, because then it is chance which of two writes comes first.

At the end, `check` reports how much of the original code ran in a comparison and how many conditional jumps were taken. `--unseen` lists the rest. A high call count can still miss a whole branch. Use `--jobs 1` to keep compilation, game runs and finishing moves to one worker.

**Menu work after v1.1.8.** Red’s [selection draft](https://github.com/CodaLilitari/OpenMKGold/commit/ed7c5a4929f86b56e8aaf3ec221d497b24e0d283) initially gave 2,402 differences and 2,910 timing mismatches. The review removed the overlapping restore sequence at `0x8C154328` and corrected the rightward step, the resumed blink and the order of word-offset calculations on mirrored memory. All 74 retained routines then matched in 537,966 calls. The next comparison covered 28 new routines and the existing menu cleanup routine in 371,178 calls. Both checks reported zero state, timing or unmarked-write differences.

During synthetic trials, leaving a signal handler by a nonlocal jump could reset the host’s floating-point rounding mode. [The checker](../tools/port/check.c) now saves it with the guest context and restores it after each trial.

<a id="team-partner-entry"></a>

### 29 December 2026 · A partner steps in

A match two on two stopped the native player when the first partner stepped
in: `game assertion at 8c166b64`. [`match`](../port/rounds.c) hands him over
to `0x8C0F9280` through the process's own copy of a register. Gold writes
`AR5` there (in `0x8C089000`), and the port wrote `AR6`. The mistake came with
the batch of 23 December (`d27c629`), so v1.2.0, v1.2.1 and v1.3.0 have it.
v1.3.1 mends it.
It was found in OpenMK4, whose port got the same lines from here. No
comparison had seen it. None of the seven scenarios was a match of pairs, and
the trials never got `match` to that step.

So there is an eighth scenario, [`pairs`](../tools/check_startup.py): two on
two, with nobody at the controls until the first fighter has lost and his
partner is in. It showed one more slip. [`plan_keep`](../port/drone.c) also
wrote a word of the computer's plan that Gold leaves alone. Four routines that
begin scenes took longer in it than their `PORT` lines allow for, 320,269
cycles. They may take 330,000 now.

| Check | Result |
| --- | --- |
| The seven scenarios, trials, moves and 40 fatalities | 446,494,970 calls to 4,632 of 4,691 routines. No state, cycle or unmarked-write differences. Coverage: 310,379 of 341,484 instructions (90.9%), 5,837 of 8,419 conditional jumps (69.3%). |
| `pairs`, with trials and moves | 37,139,449 calls to 4,398 routines. No state, cycle or unmarked-write differences. 34 instructions of `0x8C0F9280` are left that have not run in a comparison. |
| The native player | Two on two, the computer wins the first round. Without the correction it stops at tick 4,533. With it the partner comes in and the match goes on. |

The exact store at `0x8C08957C` puts AR6 in the arriving partner’s process at offset `0x28` (AR5). `0x8C0F92E0` reads it after a four-tick delay.

Reproduce with [check_costumes.py](../tools/check_costumes.py) and `--teams`. The test checks Cyrax and Kitana at the start, Sub-Zero taking over for Kitana, then Sonya and Sub-Zero leading the second round. It repeats the test with four different [prototype outfits](prototype-costumes.md). These are checks of the active fighters and loaded models. The pre-merge control reached round two at different ticks on Native and Recomp.

### 27 December 2026 · A control run for every scenario

[The checker](../tools/port/check.py) first plays each script with comparison
and trials disabled. It repeats the script with them enabled and checks the
controller samples, cycle limit, menu visits, graphics counters, scheduler
steps and final game-state hash. A difference fails the run even if the
individual calls that returned all matched.

This caught an early exit from gameplay in the combat script. Both runs
reached 7,200 vertical blanks, but a trial consumed a pending event and
the checker ran only 3,300 of the control's 5,600 scheduler steps. A trial
now stops before delivering an event. Display initialization runs once.
The comparison replays its results on the RAM copy. Store-queue transfers
to RAM still build the sprite headers there. Only the live pass submits
graphics to the device. The final hash uses the real saved interrupt
address if the cycle limit lands inside a comparison.

A synthetic formatter call exposed another difference. At `0x8C061C20`
Gold multiplies by `0.1f` and truncates the single-precision result to
obtain the next quotient. For large arguments this can leave a remainder
outside 0–9. [The formatter](../port/labels.c) preserves the resulting
byte. [The fixture](../tests/test_port.c) checks the same input with both
rounding modes, along with zero and a normal negative number.

In the initials screen, `0x8C064A80` now calls `0x8C067F00` directly for
each character. [Using the intermediate call](../port/attract.c) through
`0x8C0658E0` cost 24 extra cycles per initial, 72 per three-letter entry.
The same trials measured a disc wait of 22,598,694 cycles at `0x8C0617E0`.
The five affected [load](../port/resources.c) and [caller](../port/fatalities.c)
bounds now allow 32 million cycles. Both the old and new limits are at or
above [PORT_WAITS](../port/mkg_port.h). The checker still compares the
observed cycles exactly when both calls return.

For port revision `51b9ed18`, run the following with a verified US V1.006
image, its boot file and a work directory outside Git.

```sh
python3 -B tools/port check BOOT DISC --work ../gold-reference --cc gcc --jobs 1 --random 20000 --probe 100 --moves 90 --unseen
```

The two runs of each of the seven scripts agreed. The combat script ran
5,600 scheduler steps in each pass, ending at `08de62ec37e39ba5`.
The checker compared 103,832,139 calls across 4,594 of the 4,691 C routines.
It found zero state differences, cycle differences or unmarked writes.
174,124 calls were interrupted before comparison. It completed 232,894
of 252,638 object trials and 1,477 of 1,557 move attempts. These are
synthetic trials, counted separately from the seven gameplay scenarios.

### Model lists and finisher timing

A saved Arcade trial reached `0x8C06A280` with a part list whose link
offset was zero. [The list walker](../port/lists.c) takes that offset
from the list, in words. [The recursive model lookup](../port/objects.c)
had used four, the usual location of the sibling link, and could walk the
wrong chain. The number lookup, highest-number scan and table writer now
read the offset and remember the next link before descending. A replay of
the lookup at scheduler step 3,600 returned zero in AR0 and R0 in 128
cycles in both implementations. [The test](../tests/test_port.c) uses a
made-up tree and checks both offsets. The original tree failure was
reproduced with synthetic inputs. We have not seen it in a regular fight.

A separate check of Liu Kang’s first fatality exposed a timing difference
in the comparison harness. [Saving](../katana-recomp/runtime/src/kr_state.c)
waits until the outer call can resume. Two refreshes can pass before the
next save opportunity. At save 8,596 the original and deferred runs had
`vblank-in` deadlines of 29,026,377,951 and 29,023,044,618 cycles. Their
game ticks were 6,364 and 6,362. Resuming the earlier save once reached
the same deadline and tick 6,364. [The driver](../tools/port/finish.py)
allows that single alignment and applies the same one-tick limit for
deferred interrupts.

For Tanya’s second fatality the original and exact runs reached tick 6,412
at save 8,640. A trace of `0x8C088AE0` found identical cycle counts at all
1,570 shared calls. The port missed one save opportunity after save 7,656.
Advancing the original by one save matched both the next refresh deadline
and the snapshot clock (29,169,715,829 cycles). In exact mode the driver
requires the original tick offset to be zero **before and after** alignment
and the clocks to match after alignment. [Tests](../tests/test_port.py)
cover a one-cycle error, alignment in both directions, a missed deadline
and changes to live memory. The desktop player has its own 60 Hz loop.

To repeat the check for port revision `5e0e3b09`, include both finishers
for all 20 regular fighters.

```sh
python3 -B tools/port check BOOT DISC --work ../gold-reference --cc gcc --jobs 1 --random 20000 --probe 100 --moves 90 --unseen --fatalities all
```

All seven control runs matched for inputs, rendering, scheduler steps and
final state. In all 40 finishers the gameplay memory matched at the next
common logic tick. Three comparisons needed one extra save point (Sonya’s
first, Liu Kang’s first and Tanya’s second). With deferred interrupts,
18 of the 40 saves differed by one game tick at the refresh boundary.

The checker compared 447,476,104 calls across 4,616 of the 4,691 C routines
and found no differences in state or cycles and no unmarked writes.
Interrupts prevented comparison of a further 1,010,044 calls. The run
covered 308,641 of 341,484 original instructions (90.4%) and took 5,784
of 8,419 conditional jumps (68.7%). Of the synthetic trials, 236,300 of
256,993 object attempts reached comparison and 1,469 of 1,557 simulated
moves completed. The other attempts do not count as passes.

### 26 December 2026 · Native scheduler and trial coverage

After the scheduler moved to C, the old trial hooks always ran inside
another comparison. A clean summary could include no simulated moves at all.
[The checker](../tools/port/check.c) now starts trials before the outer
step at `0x8C166B00`. It counts attempts and completions separately.
A rejected trial unwinds only its own calls. The checker verifies that the
saved game memory has been restored before continuing.

On US V1.006, a synthetic sprite trial found that the two scratch references
at `0x8C339750` and `0x8C339754` retain 24 bits of a **word** index
before conversion to bytes. Masking the byte address instead lost two bank
bits. [The C fixture](../tests/test_port.c) exercises both words without any
game files. This discrepancy was seen on synthetic input.

### 26 December 2026 · 4,270 routines

The earlier comparison below used port revision `a13e4d34`. To repeat the comparison, run `python3 -B tools/port check 1ST_READ.BIN DISC --work FOLDER --jobs 1 --moves 90 --unseen --fatalities all` with your own disc and a work folder outside the checkout.

| Check | Result |
| --- | --- |
| Seven scenarios, trials, simulated moves and 40 fatalities | 74,079,766 calls compared across 4,243 routines. No state, cycle or unmarked-write differences. An interrupt excluded 93,384 calls. |
| Standalone arithmetic routines | 31 received 20,000 random inputs each. No differences. |
| Coverage of original code | 280,872 of 293,347 instructions (95.7%) and 4,960 of 6,718 conditional jumps (73.8%) |
| Exact timing | Gameplay memory matched at the end of all 40 fatalities, both in the port and during the call comparisons. |
| Normal timing | 38 matched. Sonya’s and Liu Kang’s first fatalities each ended a frame away from the original. Repeating the test on [the earlier 4,168-routine build](https://github.com/CodaLilitari/OpenMKGold/commit/716b4e1280395000952809772aee263213fd417b) reproduced the same two offsets. See [time and interrupts](#time-and-interrupts). |
| [Startup cases](../tools/check_startup.py) | All seven summaries matched the [native reference digests](../data/summary-sha256-native-us-v1.006.json). The missing-disc check returned to the system menu. |
| [Windows costume checks](costumes.md#how-to-verify-the-count) | 226 selection states and all 57 retail outfits in 34 matches passed. The [direct and relay tests](online.md#development-build-connection-checks) used the enhanced build. |

For the Linux startup checks, set `PORT_CHECK=play` and use the `port_check` executable in the work folder as the runner for `python3 -B tools/check_startup.py RUNNER 1ST_READ.BIN DISC --native --suite all`. Repeat with `--suite nodisc`.

The combined run left 25 routines untested. Four were in the two new files. The focused comparisons above reached all four, `0x8C156280`, `0x8C156300`, `0x8C1585C0` and `0x8C158A20`. A routine can pass a comparison with individual branches still untested.

### Earlier checks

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

The 23 December scenario run missed 28 routines. Two had never appeared in a previous comparison, `0x8C099500` and `0x8C0EC640`. Those two were read alongside the original.

With the earlier 3,786 routines the seven scenarios and all 40 fatalities covered 68,283,138 calls. No differences appeared in those comparisons, and gameplay memory matched at the end of each fatality.

The enhanced Windows tests used scripted controls with sound muted. A hands-on audio and controller check and a match between two homes are still outstanding.

Without a disc, [`tests/test_port.sh`](../tests/test_port.sh) runs lists, processes, memory blocks, objects, animations and blows on made-up memory. CI does that on Windows, Linux and macOS.

**Three mistakes worth knowing about.**

- The first check of 113 routines passed although some registers were wrong. The analysis behind it stopped at the game's 134 jump tables, and it lost about 1,000 calls whose target the compiler works out in several steps. Now it follows both. Of some 14,900 calls, 153 are left whose target is only known while the game runs. Thirteen routines then turned out to leave a different value in a register that something might read. They have been corrected.
- The first 1,614 routines passed 30 million comparisons with a mistake among them, in a branch that only runs for the winner of a round. The trials with other values found it, and about ten smaller ones: a few cycles here, a register there.
- The first 3,786 routines passed as well, but two of the 40 fatalities ended a frame late. Every 6,350 cycles the runtime looks after its timers, and the checker took that for an interrupt. So it had left out every call that takes longer, and with it each one that plays a sound (54,433 cycles). Now it compares them. One of the longer routines was wrong, in a register of the SH-4, and 72 `PORT` lines gave too short a time, which is what had made the two late. `check` now fails for such a line.

## Time and interrupts

In the desktop build, [`mkg_step`](../engine/game.c) advances the clock at 60 ticks per second and polls controllers, memory cards and sound before running the scheduler. File reads complete through the C resource service. The interrupt budgets below are specific to the comparison build.

The recompiled game counts virtual time and takes an interrupt between two instructions when one is due. A C routine takes none until it returns, at most a millisecond of virtual time later. That does not change the game, but a run then stops at another cycle than the recompiled one, and now and then a picture comes a frame earlier or later.

With `MKG_PORT_EXACT=1` the recompiled routine receives the call whenever an interrupt is due within the cycle budget on its `PORT` line. [The startup tests](../tools/check_startup.py) use this option to compare runs at the same cycle. The runtime checks for interrupts at least every 6,350 cycles. **1,424 routines** have a budget below that threshold. The checker also compares longer calls that run without an interrupt.

**In the reference player, a routine that waits for the disc stays interruptible.** The game counts frames and reads controllers in interrupts while a load is pending. Deferring them once left four fatalities 4 to 6 frames out. A budget of **at least 4,000,000 cycles** keeps the interruptible path active even with exact timing off. The model load through `0x8C0617E0` and its four callers have a 32,000,000-cycle limit to accommodate a cold disc wait. A limit controls the overrun diagnostic. It does not add time to a call. Of the **66 routines** marked this way, 64 can reach a long wait, including the eight game-start paths in [`menus.c`](../port/menus.c). The other two are the list walk at `0x8C06B680`, which can reach the entire drawing pass, and the sound routine at `0x8C12FD80`, where sound 0 stops 64 voices. Their C implementations still take part in call comparisons.

## Online play

The native player combines the source fingerprint from [native_game.py](../tools/native_game.py) with the active rules in [session.c](../engine/session.c). Each peer must have the same simulation and mode. Optional resources such as The Skull are negotiated separately. Confirmed game states are compared periodically, including after a rollback. For a local comparison at every tick, use [the desktop tests](native.md#verify-the-player).

The older reference player used the revision written by `tools/port table` in [mkg_port_revision.h](../port/mkg_port_revision.h). Its sessions and quick states are incompatible with the native player.

## What is left

The remaining work is verification and cleanup of the C interfaces. In particular, the original map includes false entry points at the ends of routines. [native_report.py](../tools/port/native_report.py) documents their owners. A complete inventory cannot establish that every branch, timing edge or rare script call has been exercised. Keep the reference tools available for reproducing discrepancies. A native call to an unknown identifier stops in [game.c](../engine/game.c) and reports the recent caller history.
