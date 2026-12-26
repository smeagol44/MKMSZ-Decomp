"""Shows that compare.py notices moves that work but are wrong, where a check that they work does not.

    control.py TAKES MKMSZ_IMAGE PACKAGES WORK [FIGHTER ...]

For every fighter it takes the moves that are close to the original, spoils a copy of the package
in one way at a time, and plays them again:

    late       the move strikes or throws six steps later
    backwards  he moves the other way, or turns round before he throws
    damage     it takes twice as much health
    sideways   the enemy flies the other way

A spoiled move still starts and ends, which is all that the older tests ask for; the comparison has
to reject it. It also measures everything with one worker and with several, which has to come to the
same. Prints a summary without any of the games' data and fails if a spoiled move was accepted.
"""

import argparse
import json
import shutil
import sys
import tempfile
from collections import Counter
from pathlib import Path

import compare
import record

NEEDS = {"late": "far", "backwards": "far", "damage": "hit", "sideways": "hit"}


def every(value, key):
    """Each object in a definition that has `key`."""

    if isinstance(value, dict):
        if key in value:
            yield value
        value = list(value.values())
    for v in value if isinstance(value, list) else ():
        yield from every(v, key)


def spoil(folder, move, how):
    """Changes a package's move. Says whether there was something to change."""

    path = folder / "moves" / f"{move}.json"
    made = json.loads(path.read_text())
    shots_at, reactions_at = folder / "projectiles.json", folder / "reactions.json"
    shots, reactions = (json.loads(p.read_text()) if p.exists() else {} for p in (shots_at, reactions_at))
    used = {o["projectile"] for o in every(made, "projectile") if isinstance(o["projectile"], str)}
    program, changed = made["program"], False
    if how == "late":
        first = next((i for i, s in enumerate(program) if s["do"] in ("motion", "throw")), None)
        if first is not None:
            program.insert(first, {"do": "wait", "steps": 6})
            changed = True
    elif how == "backwards":
        for poses in [o["poses"] for o in every(program, "poses")]:
            for pose in poses:
                if pose.get("x"):
                    pose["x"] = -pose["x"]
        # What he does after a hit or at a guard isn't seen with somebody far away.
        for s in program:
            way = speed = 0
            for pose in s.get("poses", ()):
                speed = pose.get("x", speed)
                way += speed * pose.get("ticks", 1)
            changed = changed or abs(way) > compare.CLOSE
        first = next((s for s in program if s["do"] == "motion"), None)
        if used and first:  # he turns round and throws it that way
            first["poses"][0]["turn"], changed = not first["poses"][0].get("turn", False), True
    elif how == "damage":
        for holder in (program, {n: shots[n] for n in used if n in shots}):
            for o in every(holder, "damage"):
                if isinstance(o["damage"], int) and o["damage"]:
                    o["damage"], changed = o["damage"] * 2, True
    else:
        told = {o["reaction"] for h in (program, {n: shots[n] for n in used if n in shots}) for o in every(h, "reaction") if isinstance(o["reaction"], str)}
        for name in told & set(reactions):
            for place in reactions[name].get("places", []):
                if place.get("x"):
                    place["x"], changed = -place["x"], changed or abs(place["x"]) > 20
    if changed:
        for p, v in ((path, made), (shots_at, shots), (reactions_at, reactions)):
            if v:
                p.write_text(json.dumps(v))
    return changed


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes")
    parser.add_argument("image")
    parser.add_argument("packages")
    parser.add_argument("work")
    parser.add_argument("fighter", nargs="*")
    args = parser.parse_args()
    args.moves = []
    names = args.fighter or list(record.numbers())
    one, known = compare.takes_of(args, names, 1)
    several, _ = compare.takes_of(args, names)
    same = json.dumps(one, sort_keys=True) == json.dumps(several, sort_keys=True)
    print("one worker and several:", "the same" if same else "DIFFERENT")
    accepted, count = [], Counter()
    packages = args.packages
    for how, case in NEEDS.items():
        with tempfile.TemporaryDirectory() as scratch:
            wanted = {}
            for name in names:
                folder = Path(scratch) / name
                shutil.copytree(Path(packages) / name, folder)
                close = [t.split("/")[0] for t, m in one[name].items() if t.endswith("/" + case) and not t.startswith("basic/") and not compare.faults(m, case, known[name])]
                wanted[name] = [m for m in close if (folder / "moves" / f"{m}.json").exists() and spoil(folder, m, how)]
            wanted = {name: moves for name, moves in wanted.items() if moves}
            args.packages, args.moves = scratch, wanted
            made, heard = compare.takes_of(args, list(wanted))
            for name, moves in wanted.items():
                for move in moves:
                    m = made[name][f"{move}/{case}"]
                    if not m["began"]:
                        count[how, "did not begin"] += 1
                        continue
                    count[how, "works"] += 1
                    if compare.faults(m, case, heard[name]):
                        count[how, "rejected"] += 1
                    else:
                        accepted.append(f"{name} {move} {how}")
            args.packages, args.moves = packages, []
        print(f"{how}: {count[how, 'works']} spoiled moves still work, {count[how, 'rejected']} rejected" + (f", {count[how, 'did not begin']} did not begin" if count[how, "did not begin"] else ""))
    for line in accepted:
        print("accepted:", line)
    sys.exit(bool(accepted) or not same)


if __name__ == "__main__":
    main()
