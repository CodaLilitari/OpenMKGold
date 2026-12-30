"""Drive the enhanced two-player costume picker with the offline player.

The expected order comes from the US V1.006 appearance records described in
docs/costumes.md. tests/test_roster.c checks those separately against a
local boot file. This test only sends gamepad input and reads public state.

SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
import argparse
import asyncio
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from mkg_mcp import Player, TIMEOUT


# The offline API reports a recipe name in addition to the retail
# counter. Keep this fixture independent of the C table and game code.
PROTOTYPES = {
    1: ("lime",), 3: ("mk4",), 6: ("camo", "crimson"), 7: ("steel",),
    8: ("black_band",), 9: ("blue_gi",), 10: ("steel", "frost"),
    11: ("legion", "ember"), 12: ("leather", "red_armor"), 13: ("blue_armor", "red_armor"),
    14: ("leopard", "pearl"), 15: ("ribs", "silver_skull"), 16: ("ink",),
    17: ("scales", "white_hood"), 18: ("silver", "black_red"), 19: ("bronze", "black_gold"),
    20: ("ivory", "gold"), 23: ("violet_armor", "red_armor"),
}
IDS = (20, 19, 16, 21, 18, 2, 13, 3, 14, 4, 7, 12, 1, 9, 0, 11, 10, 6, 5, 8, None, 15, 17, 22)


def cycle(cell):
    retail = [(i, "", False) for i in outfits(cell)]
    extra = [(0, name, False) for name in PROTOTYPES.get(cell, ())]
    return retail + extra + [(0, "", True), (0, "", False)]


def outfits(cell):
    """Grid positions count from the top left, independently of fighter IDs."""
    if cell == 21:                            # cyborg Smoke
        return (0, 1, 2, 3)
    if cell in (7, 8, 10, 13, 15, 17):        # Jax, Liu Kang, Sub-Zero, Raiden, Scorpion, Reptile
        return (0, 1, 2)
    if cell in (6, 9, 14, 16, 23):            # Sonya, Johnny Cage, Tanya, Kai, Noob Saibot
        return (0, 1, 3)
    return (0, 1)


async def tap(player, p1="", p2="", wait=38):
    holds = [{"p1": p1.split(), "p2": p2.split(), "frames": 12}, {"frames": wait}]
    state, _ = await asyncio.wait_for(player.call("step", {"sequence": holds}), TIMEOUT)
    return state["game"]


async def start_select(player):
    # Arcade, join with Start, then 1 on 1. P1 starts at Cyrax, P2 at Baraka.
    await asyncio.wait_for(player.call("start", {"preset": "menu"}), TIMEOUT)
    await tap(player, "select", wait=438)
    await tap(player, p2="start", wait=148)
    return await tap(player, "select", wait=588)


async def check(player):
    await start_select(player)
    for _ in range(4):
        game = await tap(player, p2="left")

    # Zigzag down the grid. Every move after a full cycle starts at zero.
    reads = 0
    for row in range(5):
        if row:
            game = await tap(player, "down", "down")
        for step in range(5):
            if step:
                direction = "left" if row % 2 else "right"
                game = await tap(player, direction, direction)
            col = 4 - step if row % 2 else step
            cell = 5 * row + col + 1
            cursor = cell if row < 4 else 16 + col
            hidden = 0 if row < 4 else (5, 1, 2, 3, 4)[col]
            for turn, (outfit, look, meat) in enumerate(cycle(cell)):
                if turn:
                    game = await tap(player, "start lp", "start lp", 98)
                expected = (cursor, hidden, outfit, meat, look)
                for side in ("p1", "p2"):
                    actual = tuple(game[side][k] for k in ("cursor", "row5", "costume", "meat", "prototype"))
                    if not game["select_visible"] or actual != expected:
                        raise ValueError(f"{side} cell {cell} after {turn} flips: expected {expected}, got {actual}")
                    reads += 1
    print(f"Checked {reads} selection states across 25 portraits with both cursors together.", flush=True)

    # Wrap from Cyber Sub-Zero to Smoke. P2 confirms first but still takes
    # the second shade when P1 confirms the same color.
    await tap(player, "right", "right")
    await tap(player, "start lp", "start lp", 98)
    await tap(player, p2="lp")
    game = await tap(player, "lp", wait=520)
    colors = [game[p]["robot"] for p in ("p1", "p2")]
    if colors != ["smoke_purple", "smoke_violet"] or game["select_visible"]:
        raise ValueError(f"Purple Smoke mirror after P2 locked first: {colors}")
    print("P1 kept dark purple and P2 received violet.")


async def check_fights(player):
    """Enter the fight with each original outfit and exercise real mirror separation."""
    seen = set()
    fights = 0
    for cell, fighter in enumerate(IDS, 1):
        if fighter is None:  # Smoke
            continue
        row, col = divmod(cell - 1, 5)
        looks = outfits(cell)
        # A tied default exercises Gold's automatic second color. For the
        # third suit pick two *different* looks whose low bits are equal.
        pairs = [(0, 0)]
        if len(looks) == 3:
            pairs.append((looks[-1] & 1, 2))
        for left, right in pairs:
            game = await start_select(player)
            for _ in range(row):
                game = await tap(player, "down", "down")
            for step in range(max(col, 4 - col)):
                game = await tap(player, "right" if step < col else "", "left" if step < 4 - col else "")
            for step in range(right):
                game = await tap(player, "start lp" if step < left else "", "start lp", 98)
            requested = [looks[left], looks[right]]
            picked = [game[p]["costume"] for p in ("p1", "p2")]
            if not game["select_visible"] or picked != requested:
                raise ValueError(f"Cell {cell}: requested {requested}, picker gave {picked}")
            game = await tap(player, "lp", "lp", 550)
            expected = requested if left != right else [0, 1]
            for side, look in zip(("p1", "p2"), expected):
                p = game[side]
                if (game["select_visible"] or p["fighter_id"] != fighter or p["costume"] != look
                        or p["meat"] or p["robot"] is not None or p["prototype"] or p["prototype_loaded"]):
                    raise ValueError(f"Cell {cell}, {side}: wanted fighter {fighter}, outfit {look}, got {p}")
                seen.add((fighter, look))
            fights += 1
            print(f"Cell {cell}: picked {requested}, fight {expected}", flush=True)
            await player.stop()
    if len(seen) != 57:
        raise ValueError(f"Expected 57 distinct retail outfits, saw {len(seen)}")
    print(f"Checked {len(seen)} retail outfits in {fights} mirror matches.")


async def check_prototypes(player):
    """Check the live model page after the match loads, including identical picks."""
    seen = set()
    fights = 0
    for cell, looks in PROTOTYPES.items():
        row, col = divmod(cell - 1, 5)
        for chosen, name in enumerate(looks):
            await start_select(player)
            for _ in range(row):
                await tap(player, "down", "down")
            for step in range(max(col, 4 - col)):
                await tap(player, "right" if step < col else "", "left" if step < 4 - col else "")
            for _ in range(len(outfits(cell)) + chosen):
                game = await tap(player, "start lp", "start lp", 98)
            for side in ("p1", "p2"):
                if game[side]["prototype"] != name or game[side]["prototype_loaded"]:
                    raise ValueError(f"Cell {cell}, {side}: expected a preview of {name}, got {game[side]}")
            # Confirm in both orders. The first controller always keeps its choice.
            first = 1 if fights % 2 == 0 else 0
            await tap(player, "lp" if not first else "", "lp" if first else "")
            game = await tap(player, "lp" if first else "", "lp" if not first else "", 550)
            other = looks[1 - chosen] if len(looks) == 2 else ""
            for side, expected in (("p1", name), ("p2", other)):
                p = game[side]
                if (game["select_visible"] or p["fighter_id"] != IDS[cell-1] or p["meat"] or
                        p["robot"] is not None or p["prototype"] != expected or
                        p["prototype_loaded"] != bool(expected) or p["costume"] != 0):
                    raise ValueError(f"Cell {cell}, {side}: expected {expected or 'stock'}, got {p}")
            print(f"Cell {cell}: {name} vs {other or 'stock'}", flush=True)
            seen.add((IDS[cell - 1], name))
            fights += 1
            await player.stop()
    if len(seen) != 30:
        raise ValueError(f"Expected 30 prototype choices, saw {len(seen)}")
    print(f"Checked {len(seen)} prototype looks in {fights} mirror matches.")


async def check_teams(player):
    """Drive both parts of a team match through the first KO and round change."""
    def verify(game, when, expected):
        for side, (fighter, suit) in zip(("p1", "p2"), expected):
            p = game[side]
            if (game["select_visible"] or p["fighter_id"] != fighter or
                    p["prototype"] != suit or p["prototype_loaded"] != bool(suit)):
                raise ValueError(f"{when} {side}: expected {fighter} {suit or 'retail'}, got {p}")

    async def strikes(count):
        combo = [{"p1": ["right"], "frames": 15}, {"p1": ["hp"], "frames": 4},
                 {"p1": ["right"], "frames": 9}, {"p1": ["hk"], "frames": 6}]
        state, _ = await asyncio.wait_for(player.call("step", {"sequence": combo * count}), TIMEOUT)
        return state["game"]

    for extra in (False, True):
        flip = "start lp" if extra else ""
        # Start with the same fighters and timing for both runs. The retail
        # control catches native regressions unrelated to recipe rendering.
        await asyncio.wait_for(player.call("start", {"preset": "menu"}), TIMEOUT)
        await tap(player, "select", wait=438)
        await tap(player, p2="start", wait=148)
        await tap(player, "right", wait=46)
        await tap(player, "select", wait=588)
        for _ in range(2):
            await tap(player, p2="left")
        for _ in range(2):
            await tap(player, flip, flip, 98)
        await tap(player, "lp", "lp", 110)
        await tap(player, "down", "down")
        await tap(player, "left", "right")
        await tap(player, flip, flip, 98)
        await tap(player, flip, wait=98)
        await tap(player, "lp", "lp", 205)
        game = await tap(player, wait=379)
        cyrax = (20, "lime" if extra else "")
        kitana = (16, "mk4" if extra else "")
        sonya = (2, "crimson" if extra else "")
        subzero = (4, "steel" if extra else "")
        verify(game, "opening", (cyrax, kitana))
        await strikes(14)
        verify(await strikes(12), "partner takes over", (cyrax, subzero))
        # With stock costumes Recomp can still be fighting Sub-Zero
        # after 39 combos. Keep attacking through the second KO in
        # either player, then check the round-two lead and its model.
        await strikes(30)
        verify(await tap(player, wait=420), "next round", (sonya, subzero))
        await player.stop()
    print("Checked team selection, a partner taking over, and round two with retail and prototype looks.")


async def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path, help="enhanced player executable, as for tools/mkg_mcp.py")
    parser.add_argument("disc", type=Path, help="US V1.006 CHD or GDI")
    parser.add_argument("--fights", action="store_true", help="also load all 57 retail looks in 34 mirror matches")
    parser.add_argument("--prototypes", action="store_true", help="also check all 30 extra looks in live fights")
    parser.add_argument("--teams", action="store_true", help="also check a partner change and round two")
    args = parser.parse_args()
    player = Player(args.game.resolve(), args.disc.resolve())
    try:
        await check(player)
        if args.fights:
            await player.stop()
            await check_fights(player)
        if args.prototypes:
            await player.stop()
            await check_prototypes(player)
        if args.teams:
            await player.stop()
            await check_teams(player)
    finally:
        await player.stop()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except (OSError, ValueError, RuntimeError, KeyError, asyncio.TimeoutError) as error:
        sys.exit(f"Costume check failed: {error}")
