"""Whole finishing moves for `check --fatalities`: each character on the selection screen beats somebody, and then both of his
fatalities are played to the end by the original, by the port, and once more with every call compared.

The comparison executable is separate from the standalone C player. In exact mode, the original handles
routines that could straddle an interrupt. With deferred interrupts, short calls finish before the interrupt.
We report differences in the vblank saves and also compare the next common logic tick. The latter samples
gameplay outside interrupt handlers and mid-scene drawing. See docs/port.md for the timing rules.

No case shows them, and most of their code only runs in them. The fights are set up from the selection screen with a script of
buttons. Two things are written into the game's memory: that it is the second round and the opponent has hardly any health
left, and later the state that begins the fatality.
"""

from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
import re
import struct

from diagnostic import run_player

GRID = ("cyrax mileena kitana kung-lao baraka", "sonya jax liu-kang cage sub-zero", "reiko jarek raiden tanya scorpion",
        "kai reptile shinnok fujin quan-chi")
CHARACTERS = {name: (row, column) for row, names in enumerate(GRID) for column, name in enumerate(names.split())}
FATALITIES = {"first": 0x8C0F7720, "second": 0x8C0F7740}       # the states that begin them
FRAMES = 1600                                                  # until the game asks whether to go on

START, UP, DOWN, LEFT, RIGHT, LOW_PUNCH, HIGH_KICK, HIGH_PUNCH, LOW_KICK = 0x8, 0x10, 0x20, 0x40, 0x80, 0x4, 0x200, 0x400, 0x2
TO_SELECTION = ("2200:0008,2212:0000,2550:0004,2562:0000,3000:0004,3012:0000,3800:0004,3812:0000,4400:0004,4412:0000,"
                "5000:0004,5012:0000,B5300:0008,B5312:0000")   # two players, each has pressed Start
SELECTION = 5610                                               # the frame with everything on the screen
PAD_AHEAD = 110                                                # controller frames before the first picture of the game

HEALTH_2, ROUND, WINS_1, FRAMES_PASSED = 0x8C31624C, 0x8C316260, 0x8C31626C, 0x8C309A50
PROCESS_1, PROCESS_2, WINNER = 0x8C316304, 0x8C316308, 0x8C31622C
STANDS, DIZZY = 0x8C0E5B40, 0x8C0FA680
REGISTERS, SP = range(0x2F3000, 0x2F3200), 0x8C2F30CC


def block_of(state, block):
    """Offset and size of a named block in a Katana snapshot."""
    at = 16
    while at < len(state):
        length = state[at]
        name, size = state[at + 1:at + 1 + length], struct.unpack_from("<Q", state, at + 2 + length)[0]
        at += 10 + length
        if at + size > len(state):
            raise ValueError(f"Truncated {name!r} block in the saved state")
        if name == block:
            return at, size
        at += size
    raise ValueError(f"Missing {block!r} in the saved state")


class Memory:
    def __init__(self, path, *, tick=None):
        if tick is None:
            self.state = bytearray(path.read_bytes())
            self.at, self.size = block_of(self.state, b"ram")
        else:
            self.state = path.read_bytes()
            self.at, self.size = 0, len(self.state)
            if self.size != 16 << 20 or self.word(FRAMES_PASSED) != tick:
                raise ValueError(f"Invalid memory from tick {tick} in {path.name}")

    def counter(self, block):
        at, size = block_of(self.state, block)
        if size != 8:
            raise ValueError(f"Expected a 64-bit {block!r} counter")
        return struct.unpack_from("<Q", self.state, at)[0]

    def next_vblank(self):
        return self.counter(b"vblank-in")

    def word(self, address):
        return struct.unpack_from("<I", self.state, self.at + (address & 0xFFFFFF))[0]

    def put(self, address, value, kind="I"):
        struct.pack_into("<" + kind, self.state, self.at + (address & 0xFFFFFF), value)

    def process(self, which):
        return 0x8C000000 | self.word(which) * 4 & 0xFFFFFF

    def differs(self, other):
        """The words that are not the same, without the arcade's registers and what is thrown away below the two stacks."""
        if self.size != other.size:
            raise ValueError("Different memory sizes")
        dead = 4 * self.word(SP) + 4 & 0xFFFFFF
        words = []
        for offset in range(0, self.size - 0x4000, 4096):
            a = self.state[self.at + offset:self.at + offset + 4096]
            b = other.state[other.at + offset:other.at + offset + 4096]
            if a == b:
                continue
            for index in range(0, len(a), 4):
                o = offset + index
                if a[index:index + 4] != b[index:index + 4] and o not in REGISTERS and not dead <= o < dead + 0x1000:
                    words.append(o)
        return words


class Player:
    """Runs the check's program from one saved state to another."""

    def __init__(self, runner, boot, tracks, work):
        self.command, self.tracks = [str(runner), str(boot), "0x8C010000"], tracks
        self.folder = work / "fatalities" / hashlib.sha256(runner.read_bytes()).hexdigest()[:16]
        self.folder.mkdir(parents=True, exist_ok=True)

    def run(self, start, end, frame, script="", *, tick=None, **settings):
        env = {k: v for k, v in os.environ.items() if not k.upper().startswith(("KR_", "PORT_CHECK", "MKG_"))}
        # A screen transition can spend more than 20 video refreshes
        # loading without advancing the scheduler (e.g. Sonya's second).
        # Give it four seconds to reach the exact same target logic tick.
        # The runner still fails if it skips the target or never reaches it.
        env.update({"KR_TIMEOUT": "3600", "KR_MAPLE_PORTS": "2", "KR_DISC": str(self.tracks), "MKG_PORT_EXACT": "1",
                    "KR_STATE_STOP": str(frame + (2 if tick is None else 240)), **settings})
        if tick is None:
            env["KR_STATE_SAVE"] = f"{frame}:{end}"
        else:
            env["PORT_CHECK_TICK"] = f"{tick}:{end}"
        env.update({"KR_STATE_LOAD": str(start)} if start else {}, **({"KR_MAPLE_SCRIPT": script} if script else {}))
        end.unlink(missing_ok=True)
        result = run_player(self.command, env)
        log = result.stderr.decode("utf-8", "replace")
        if result.returncode or not end.is_file():
            # The thousands of per-routine counters at exit can hide the actual reason for the failure.
            detail = log.partition("port check total:")[0][-2000:]
            size = f"{end.stat().st_size} bytes" if end.is_file() else "no file"
            raise RuntimeError(f"could not save {end.name} ({size}): the runner exited {result.returncode}\n{detail}")
        return log


def walk(presses, port, start, name, frame):
    """Moves a cursor over the selection screen; returns the frame when it is there."""
    (row, column), (to_row, to_column) = start, CHARACTERS[name]
    for button, times in ((DOWN, to_row - row), (UP, row - to_row), (RIGHT, to_column - column), (LEFT, column - to_column)):
        for _ in range(max(0, times)):
            presses.append((frame, port, button))
            frame += 22
    return frame


def set_up(player, selection, name):
    """The opponent stands there dizzy: the saved state, and its frame."""
    names = list(CHARACTERS)
    presses = []
    ready = 10 + max(walk(presses, "", CHARACTERS["cyrax"], name, 5730),
                     walk(presses, "B", CHARACTERS["baraka"], names[(names.index(name) + 7) % len(names)], 5730))
    presses += [(ready, "", LOW_PUNCH), (ready + 8, "B", LOW_PUNCH)]
    events = sorted((at, port, button) for frame, port, held in presses for at, button in ((frame, held), (frame + 6, 0)))
    script = ",".join([TO_SELECTION, *(f"{port}{frame}:{button:04x}:80800000" for frame, port, button in events)])
    fight, frame = player.folder / f"{name}-fight.state", ready + 990
    player.run(selection, fight, frame, script)
    memory = Memory(fight)
    memory.put(HEALTH_2, 0.01, "f")
    memory.put(ROUND, 2)
    memory.put(WINS_1, 1)
    fight.write_bytes(memory.state)
    dizzy, script = player.folder / f"{name}-dizzy.state", []
    for n, blow in enumerate((HIGH_KICK, HIGH_PUNCH, LOW_PUNCH, LOW_KICK)):         # until one of them lands
        first = frame + PAD_AHEAD + 15 + 95 * n
        script += [(first, RIGHT), (first + (40 if n else 75), 0), (first + 90, blow), (first + 94, 0)]
        player.run(fight, dizzy, frame + 200 + 95 * n, ",".join(f"{at}:{button:04x}:80800000" for at, button in script))
        memory = Memory(dizzy)
        if (memory.word(memory.process(PROCESS_1) + 8), memory.word(memory.process(PROCESS_2) + 8)) == (STANDS, DIZZY):
            fight.unlink()
            return dizzy, frame + 200 + 95 * n
    raise RuntimeError(f"{name} has not won his round")


WAYS = {"original": {}, "port": {"PORT_CHECK": "play"}, "play": {"PORT_CHECK": "play", "MKG_PORT_EXACT": "0"},
        "check": {"PORT_CHECK": "check"}}


def at_tick(words, deferred):
    """Separate non-live interrupt scratch and the renderer's timer probes.

    The handler at 8C0465BA saves R15 at 8C046720 and switches to a stack
    ending at 8C599708. It has returned when GAME_TICK starts. The only
    non-stack exceptions in deferred mode are the time samples of TCNT0
    (FFD8000C). The stores at 8C03B692 and 8C03B25E save the start times.
    8C03BDD2 and 8C03BB92 save the elapsed counts. Exact mode checks all four.
    """
    scratch = timers = 0
    live = []
    for word in words:
        if word == 0x046720 or 0x5995E0 <= word < 0x599708:
            scratch += 1
        elif deferred and word in (0x5F2334, 0x5F2338, 0x5F233C, 0x5F2340):
            timers += 1
        else:
            live.append(word)
    return live, scratch, timers


# kr/kr.h defines KR_FRAME_CYCLES from KR_CPU_HZ. The next vblank-in
# deadline advances by this much even if there was no safe point to save.
FRAME_CYCLES = 200_000_000 // 60


def next_save(player, source, stop, way):
    path = source.with_suffix(".next.state")
    try:
        player.run(source, path, stop + 1, **WAYS[way])
        return Memory(path)
    finally:
        path.unlink(missing_ok=True)


def compare_ends(player, paths, stop, label):
    """Retain the vblank measurements. Check both modes at one logic tick."""
    reference = Memory(paths["original"])
    latest = reference.word(FRAMES_PASSED)
    alignment = ""
    errors, counts, delta = [], {}, {}
    for way in ("check", "port", "play"):
        candidate = Memory(paths[way])
        baseline = reference
        gap = candidate.next_vblank() - reference.next_vblank()
        # A long nested call can span two refreshes before the next
        # resumable instruction. Align one missed save, never a missed
        # game tick in exact mode. The checker must match without help.
        if way != "check" and abs(gap) == FRAME_CYCLES:
            raw = candidate.word(FRAMES_PASSED) - reference.word(FRAMES_PASSED)
            earlier = way if gap < 0 else "original"
            if gap < 0:
                candidate = next_save(player, paths[way], stop, way)
            else:
                baseline = next_save(player, paths["original"], stop, "original")
            if way == "port":
                if raw:
                    errors.append(f"{label}: port initial tick offset {raw:+d}")
                if candidate.counter(b"clock") != baseline.counter(b"clock"):
                    errors.append(f"{label}: port cycle count differs after aligning the refresh")
            alignment += f", {way} advanced {earlier} one save point (initial tick offset {raw:+d})"
        if candidate.next_vblank() != baseline.next_vblank():
            remaining = candidate.next_vblank() - baseline.next_vblank()
            errors.append(f"{label}: {way} vblank deadlines differ by {remaining} cycles")
        latest = max(latest, baseline.word(FRAMES_PASSED), candidate.word(FRAMES_PASSED))
        delta[way] = candidate.word(FRAMES_PASSED) - baseline.word(FRAMES_PASSED)
        diffs = baseline.differs(candidate)
        counts[way] = len(diffs)
        if way == "check" and diffs:
            errors.append(f"{label}: check changed {len(diffs)} words, first 0x{0x8C000000 + diffs[0]:08X}")
        if abs(delta[way]) > (1 if way == "play" else 0):
            errors.append(f"{label}: {way} tick offset {delta[way]:+d}")
        del candidate, baseline
    del reference
    target = latest + 1

    def resume(way):
        path = paths[way].with_suffix(".ram")
        try:
            player.run(paths[way], path, stop, tick=target, **WAYS[way])
            return Memory(path, tick=target)
        finally:
            path.unlink(missing_ok=True)

    reference = resume("original")
    summary = []
    for way in ("port", "play"):
        diffs = reference.differs(resume(way))
        live, scratch, timers = at_tick(diffs, way == "play")
        if live:
            errors.append(f"{label}: {way} at tick {target}, {len(live)} words differ, first 0x{0x8C000000 + live[0]:08X}")
        summary.append(f"{way} {counts[way]} at vblank ({delta[way]:+d}), {len(live)} live, {scratch} stack, {timers} timer")
    return errors, delta["play"] != 0, f"tick {target}, " + ", ".join(summary) + alignment


def play(player, name, state, frame, which, settings):
    """Play a fatality in all four modes and compare the resulting states."""
    memory = Memory(state)
    winner = memory.process(PROCESS_1)
    for offset, value in ((0x04, (winner + 0x88 & 0xFFFFFF) >> 2), (0x08, FATALITIES[which]), (0x10, 1), (0x84, 0), (0x204, FATALITIES[which])):
        memory.put(winner + offset, value)
    memory.put(winner + 0x208, 1, "h")
    start = state.with_name(f"{name}-{which}.state")
    start.write_bytes(memory.state)
    paths = {way: state.with_name(f"{name}-{which}-{way}.state") for way in WAYS}
    stop = frame + FRAMES
    try:
        for way, extra in WAYS.items():
            options = {**(settings if way == "check" else {}), **extra}
            log = player.run(start, paths[way], stop, **options)
            if way == "check":
                checked = log
        return checked, *compare_ends(player, paths, stop, f"{name}, {which} fatality")
    finally:
        for path in (start, *paths.values()):
            path.unlink(missing_ok=True)


def play_all(runner, boot, tracks, work, names, settings, jobs=None):
    """({case: log} of the runs that compare each call, what is wrong, how many gained or lost a frame in play)"""
    player = Player(runner, boot, tracks, work)
    selection = player.folder / "selection.state"
    if not selection.is_file():
        player.run(None, selection, SELECTION, TO_SELECTION)
    with ThreadPoolExecutor(jobs or 1) as pool:
        ready = dict(zip(names, pool.map(lambda name: set_up(player, selection, name), names)))
        runs = [(name, which) for name in names for which in FATALITIES]
        results = pool.map(lambda run: play(player, run[0], *ready[run[0]], run[1], settings), runs)
        done = []
        for (name, which), result in zip(runs, results):
            done.append(result[:3])
            print(f"Finisher {len(done)}/{len(runs)}: {name} {which}, {result[3]}", flush=True)
    return ({f"{name} {which}": log for (name, which), (log, *_) in zip(runs, done)},
            [line for _, wrong, _ in done for line in wrong], sum(shifted for *_, shifted in done))


def names_of(text):
    """'all', or names with commas."""
    names = list(CHARACTERS) if text == "all" else re.split(r"[, ]+", text.lower())
    if unknown := [name for name in names if name not in CHARACTERS]:
        raise SystemExit(f"no such character: {', '.join(unknown)}. There are {', '.join(CHARACTERS)}")
    return names
