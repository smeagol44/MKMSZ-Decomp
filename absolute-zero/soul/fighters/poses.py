#!/usr/bin/env python3
"""Add to a fighter's template what this game needs and the Trilogy lacks:
hanging on a rope and from a ledge, balancing, and calling a power.

The first two are made from other pictures of him while he is imported, as
poses.json says and soul/poses.c does. This tool adds the pictures that they
are made from, and the animations that show the results. roster.py and recipe.py
call it; it can also be run on templates that are there:

    poses.py REFERENCE CLEAN.z64 MKT.z64 [fighter ...]
"""

import json
import sys
from pathlib import Path

from recipe import HERE, text

LOW_PUNCH, VICTORY, DIZZY, SIDE = 15, 13, 0x25, 0x4B
KANO, RAYDEN, REPTILE = 0, 24, 19
NINJAS = {18, 19, 20, 21, 22, 23, 26}  # who runs like Reptile
# Chosen by eye with the owner, where the rule of poses.c finds something else.
REACHES = {KANO: [[8, 7, 6], [3, 2, 1]], RAYDEN: [[10, 9, 8], [5, 4, 3]]} | {n: [[6, 8, 4], [2, 1, 9]] for n in NINJAS}
LEANS = {KANO: 25, RAYDEN: 38.05}


def names(animation, *numbers):
    return [f"{animation}-{n}" for n in numbers]


def add(fighter, animations):
    """`fighter` is one of roster.py's."""

    side = fighter.sprite(fighter.frames_of(fighter.table[0][SIDE])[0][0], "side")
    punches = [f for phase in fighter.frames_of(fighter.table[0][LOW_PUNCH]) for f in phase]
    arm = fighter.sprite(sorted(punches, key=lambda f: fighter.donor.frame(f)["w"])[-1], "arm")
    dizzy, victory = ([p for phase in fighter.shown(fighter.table[0][i]) for p in phase][:5] for i in (DIZZY, VICTORY))
    climb = {"make": "climb", "run": "run", "legs": side}
    if fighter.id in REACHES:
        climb["reaches"] = REACHES[fighter.id]
    if fighter.id in LEANS:
        climb["lean"] = LEANS[fighter.id]
    if fighter.id == KANO:
        climb["nearer"] = 5
    if fighter.id == RAYDEN:  # his hat hides his face when he runs
        climb["head"] = fighter.sprite(punches[0], "arm")
    animations |= {
        "rope-climb": [names("rope-climb", 1, 2, 3, 3, 4, 5, 6, 6)],
        "rope-turn": [names("rope-climb", 2, 1, 1)],
        "ledge-grab": [names("ledge-hang", 1, 1, 1, 2, 2, 1, 3, 3)],
        "ledge-hang": [names("ledge-hang", 1, 2, 2, 1, 3, 3)],
        "balance": [[fighter.sprite(r, "balance", o) for r, o in dizzy]],
        "cast": [[fighter.sprite(r, "cast", o) for r, o in victory]],
    }
    return {"rope-climb": climb, "ledge-hang": {"make": "hang", "body": side, "arm": arm}}


def there(clean, mkt, name):
    """A fighter whose template is there."""

    from mkmszr.fighter_import import body_build
    from mkmszr.fighter_import.mkt_fighter import MktRom
    from roster import Fighter

    import_ = json.loads((HERE / name / "import.json").read_text())
    f = Fighter.__new__(Fighter)
    f.clean, f.mkt, f.name, f.plan, f.id = clean, mkt, name, {}, import_["fighter"]
    f.donor = body_build.Donor(mkt, f.id)
    f.table = [f.donor.table0, MktRom(mkt).table1(f.id)]
    body = import_["palettes"]["body"]
    if "colors" in body:
        five = lambda c, i: round(int(c[i : i + 2], 16) * 31 / 255)
        f.colors = [0] + [five(c, 1) | five(c, 3) << 5 | five(c, 5) << 10 for c in body["colors"]]
    else:
        from mkmszr.fighter_import import effects

        f.colors = effects.mkt_palette(mkt, int(body["from"], 16) | 0x80000000)
    f.palette_at = int.from_bytes(mkt[0xA3660 + 4 * f.id :][:4], "big")
    f.sprites, f.maps, f.shift, f.recolor = import_["sprites"], import_["maps"], {}, {}
    f.names = {(int(row["frame"], 16), None): n for n, row in f.sprites.items() if set(row) <= {"frame", "map"}}
    return f, import_


def main():
    reference, clean, mkt, *chosen = sys.argv[1:]
    sys.path.insert(0, str(Path(reference) / "src"))
    clean, mkt = Path(clean).read_bytes(), Path(mkt).read_bytes()
    for name in chosen or sorted(p.parent.name for p in HERE.glob("*/import.json")):
        folder = HERE / name
        f, import_ = there(clean, mkt, name)
        animations = json.loads((folder / "animations.json").read_text())
        plans = add(f, animations)
        for file, value in (("animations.json", animations), ("import.json", import_), ("poses.json", plans)):
            (folder / file).write_text(text(value) + "\n")
        print(f"{name}: {len(f.sprites)} sprites")


if __name__ == "__main__":
    main()
