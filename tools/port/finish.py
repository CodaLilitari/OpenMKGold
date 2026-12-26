"""Whole finishing moves for `check --fatalities`: each character on the selection screen beats somebody, and then both of his
fatalities are played to the end by the original, by the port, and once more with every call compared.

The port plays them twice. To the cycle, the memory has to be the same afterwards, but then a routine that may still be at work
when an interrupt can come is the recompiled one, and that is every longer one (docs/port.md, "Time and interrupts"). As in play,
all of them are C, and an interrupt waits for them. So the picture at the end may show the game at another place of the same
work, and then the memory has to be the same a few pictures later. Now and then the game gains or loses a frame that way.

No case shows them, and most of their code only runs in them. The fights are set up from the selection screen with a script of
buttons. Two things are written into the game's memory: that it is the second round and the opponent has hardly any health
left, and later the state that begins the fatality.
"""

from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
import re
import struct
import subprocess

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


def ram_of(state):
    """Where main memory is in a saved state."""
    at = 16
    while at < len(state):
        length = state[at]
        name, size = state[at + 1:at + 1 + length], struct.unpack_from("<Q", state, at + 2 + length)[0]
        at += 10 + length
        if name == b"ram":
            return at, size
        at += size
    raise ValueError("no main memory in the saved state")


class Memory:
    def __init__(self, path):
        self.state = bytearray(path.read_bytes())
        self.at, self.size = ram_of(self.state)

    def word(self, address):
        return struct.unpack_from("<I", self.state, self.at + (address & 0xFFFFFF))[0]

    def put(self, address, value, kind="I"):
        struct.pack_into("<" + kind, self.state, self.at + (address & 0xFFFFFF), value)

    def process(self, which):
        return 0x8C000000 | self.word(which) * 4 & 0xFFFFFF

    def differs(self, other):
        """The words that are not the same, without the arcade's registers and what is thrown away below the two stacks."""
        mine, theirs = (m.state[m.at:m.at + m.size] for m in (self, other))
        dead = 4 * self.word(SP) + 4 & 0xFFFFFF
        return [o for o in range(0, self.size, 4) if mine[o:o + 4] != theirs[o:o + 4]
                and o not in REGISTERS and o < self.size - 0x4000 and not dead <= o < dead + 0x1000]


class Player:
    """Runs the check's program from one saved state to another."""

    def __init__(self, runner, boot, tracks, work):
        self.command, self.tracks = [str(runner), str(boot), "0x8C010000"], tracks
        self.folder = work / "fatalities" / hashlib.sha256(runner.read_bytes()).hexdigest()[:16]
        self.folder.mkdir(parents=True, exist_ok=True)

    def run(self, start, end, frame, script="", **settings):
        env = {k: v for k, v in os.environ.items() if not k.upper().startswith(("KR_", "PORT_CHECK", "MKG_"))}
        env.update({"KR_TIMEOUT": "3600", "KR_MAPLE_PORTS": "2", "KR_DISC": str(self.tracks), "MKG_PORT_EXACT": "1",
                    "KR_STATE_SAVE": f"{frame}:{end}", "KR_STATE_STOP": str(frame + 2), **settings})
        env.update({"KR_STATE_LOAD": str(start)} if start else {}, **({"KR_MAPLE_SCRIPT": script} if script else {}))
        end.unlink(missing_ok=True)
        result = subprocess.run(self.command, capture_output=True, env=env)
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


def play(player, name, state, frame, which, settings):
    """One fatality, four times: (the log with every call compared, what is wrong, whether a frame was gained or lost in play)."""
    memory = Memory(state)
    winner = memory.process(PROCESS_1)
    for offset, value in ((0x04, (winner + 0x88 & 0xFFFFFF) >> 2), (0x08, FATALITIES[which]), (0x10, 1), (0x84, 0), (0x204, FATALITIES[which])):
        memory.put(winner + offset, value)
    memory.put(winner + 0x208, 1, "h")
    start = state.with_name(f"{name}-{which}.state")
    start.write_bytes(memory.state)
    paths = {way: state.with_name(f"{name}-{which}-{way}.state") for way in WAYS}
    logs = {way: player.run(start, paths[way], frame + FRAMES, **{**(settings if way == "check" else {}), **more}) for way, more in WAYS.items()}
    ends = {way: Memory(path) for way, path in paths.items()}
    differ = {way: ends["original"].differs(ends[way]) for way in ("port", "check", "play")}
    shifted = ends["original"].word(FRAMES_PASSED) != ends["play"].word(FRAMES_PASSED)
    for later in range(1, 9):
        if shifted or not differ["play"]:
            break
        now = []
        for way in ("original", "play"):
            on = state.with_name(f"{name}-{which}-{way}-on.state")
            player.run(paths[way], on, frame + FRAMES + later, **WAYS[way])
            on.replace(paths[way])
            now.append(Memory(paths[way]))
        differ["play"] = now[0].differs(now[1])
    for path in (start, *paths.values()):
        path.unlink()
    wrong = [f"{name}, {which} fatality: {len(words)} words of memory differ {what}, first 0x{0x8C000000 + words[0]:08X}"
             for way, what in (("port", "with the port"), ("check", "after the check"), ("play", "with the port as in play"))
             if (words := differ[way]) and not (way == "play" and shifted)]
    return logs["check"], wrong, shifted


def play_all(runner, boot, tracks, work, names, settings, jobs=None):
    """({case: log} of the runs that compare each call, what is wrong, how many gained or lost a frame in play)"""
    player = Player(runner, boot, tracks, work)
    selection = player.folder / "selection.state"
    if not selection.is_file():
        player.run(None, selection, SELECTION, TO_SELECTION)
    with ThreadPoolExecutor(jobs or os.cpu_count() or 1) as pool:
        ready = dict(zip(names, pool.map(lambda name: set_up(player, selection, name), names)))
        runs = [(name, which) for name in names for which in FATALITIES]
        done = list(pool.map(lambda run: play(player, run[0], *ready[run[0]], run[1], settings), runs))
    return ({f"{name} {which}": log for (name, which), (log, *_) in zip(runs, done)},
            [line for _, wrong, _ in done for line in wrong], sum(shifted for *_, shifted in done))


def names_of(text):
    """'all', or names with commas."""
    names = list(CHARACTERS) if text == "all" else re.split(r"[, ]+", text.lower())
    if unknown := [name for name in names if name not in CHARACTERS]:
        raise SystemExit(f"no such character: {', '.join(unknown)}. There are {', '.join(CHARACTERS)}")
    return names
