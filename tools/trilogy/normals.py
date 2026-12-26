"""Gives the packages of absolute-zero/soul/fighters their own ordinary blows, from what record.py recorded.

    normals.py RANDOMIZER WORK [FIGHTER ...]

Mythologies has one set of blows, Sub-Zero's. From the Trilogy's own come here, for each fighter:

    strikes      in character.json: how far his punches and kicks reach
    stance_rate  how long each picture of his stance stays
    walk         how fast he walks forward and back, and the pace of the pictures
    pictures     of kicks on their way to the strike, so that they arrive when they did
    combos       how he comes back from the last blow of a string, and the pace of the ones that are slower

Damage and what a blow does to the enemy stay the game's: its enemies are balanced for them. Run it
after drafter.py; a second run changes nothing.
"""

import argparse
import json
import sys
from pathlib import Path

import compare
import drafter
import record

# Which take shows a blow, and how many steps the game shows each picture on the way to it.
BLOWS = {"high-punch": 0, "low-punch": 0, "high-kick": 1, "low-kick": 1, "roundhouse": 1, "sweep-kick": 2, "uppercut": 0, "duck-punch": 1,
         "duck-low-kick": 1, "duck-high-kick": 1, "jump-kick": 0, "jump-punch": 0, "flip-punch": 0, "flip-kick": 0}
TAKES = {"sweep-kick": "sweep"}
KICKS = ("high-kick", "roundhouse")  # they have to touch the game's enemies, who are lower than the Trilogy's

WALKS = {"forward": 3, "back": 4}  # and the steps for each picture that the game shows
STEP = 2  # ticks
NEAREST, WIDEST = 48, 60  # the game looks at nine points of a blow, and an enemy is no broader than half of this


def way(rows, at, every, own, quick):
    """The pictures up to a blow at the row `at` as the game shows them, one for each `every` steps."""

    begun = next(i for i, r in enumerate(rows) if r["act"] >> 8 == 1)
    count = max(2, round((at - begun) / 2 / every) + (every == 1 and quick))  # one that is on to the next at once takes no step
    shown = [rows[min(begun + 2 * every * i + every, at)]["pic"] for i in range(count)]
    shown[-1] = rows[at]["pic"]
    return shown if all(p in own for p in shown) else None


def finish(options, shown):
    """After the last blow of a string he goes on with its script; what the Trilogy says beside it is for one that breaks off."""

    for o in options:
        state, phase = o["hit"]
        if o.get("then"):
            finish(o["then"], shown)
        elif phase < len(shown[state]):
            o["recover"] = [state, phase + 1]


def blows(options):
    for o in options:
        yield o
        yield from blows(o.get("then", []))


def paced(phase, ticks):
    """The pictures of a blow that shows each for so many ticks: 1 leaves every other out, with 3 it is one step and two in turn."""

    drawn = [p for p, before in zip(phase, [None, *phase]) if p != before or not isinstance(p, str)]
    pictures = [p for p in drawn if isinstance(p, str)]
    if ticks == 1:
        gone = set(pictures[-2::-2] if isinstance(drawn[-1], str) else pictures[::-2])
        return [p for p in drawn if not isinstance(p, str) or p not in gone]
    out, shown = [], 0
    for p in drawn:
        if isinstance(p, str):
            shown += 1
            out += [p] * (shown * ticks // 2 - (shown - 1) * ticks // 2)
        else:
            out.append(p)
    return out


def combos(made, shown, takes, own):
    """His strings with the pace of the Trilogy, which their blows have for themselves. From then on each picture has its one step."""

    strings = [o for v in made.get("combos", {}).values() if isinstance(v, list) for o in blows(v)]
    rates = {}
    for o in strings:
        rates.setdefault(tuple(o["hit"]), set()).add(o["rate"])
    for (state, phase), all_rates in rates.items():
        if state.startswith("combo") or state == "knee":
            if state in ("combo", "knee") and phase < 3:  # how every string begins; the game times it
                continue
            first, *others = [o["rate"] for o in strings if o["hit"] == [state, phase]]
            drawn = [p for p, before in zip(shown[state][phase - 1], [None, *shown[state][phase - 1]]) if p != before]
            if first != STEP:
                shown[state][phase - 1] = paced(drawn, first)
            for rate in sorted(set(others) - {first}):  # the same pictures at another pace
                place = len(shown[state]) + 1
                shown[state] += [paced(drawn, rate), *shown[state][phase : phase + 1]]
                for o in strings:
                    if o["hit"] == [state, phase] and o["rate"] == rate:
                        o["hit"], o["rate"] = [state, place], STEP
            for o in strings:
                if o["hit"] == [state, phase]:
                    o["rate"] = STEP
            continue
        rows = takes.get(f"basic/{TAKES.get(state, state)}") or []
        at = next((i for i, r in enumerate(rows) for e in r["events"] if e[0] == "strike"), None)
        if phase > 1 or at is None:
            continue
        begun = next(i for i, r in enumerate(rows) if not r["pic"].startswith(("stance", "duck")))
        drawn = list(dict.fromkeys(r["pic"] for r in rows[begun : at + 1]))
        old = shown[state][0]
        last = old[-1] if isinstance(old[-1], str) else old[-1].get("quick")
        if drawn[-1] != last or not all(p in own for p in drawn):
            continue
        back = shown[state][1]
        drawn[-1] = old[-1]
        for rate in all_rates:  # the blow alone has another pace than in a string
            new = paced(drawn, rate)
            if new == old:
                continue
            shown[state] += [new, back]
            for o in strings:
                if o["hit"] == [state, 1] and o["rate"] == rate:
                    o["hit"], o["rate"] = [state, len(shown[state]) - 1], STEP
    for v in made.get("combos", {}).values():
        finish(v, shown) if isinstance(v, list) else None


def walking(takes):
    """How fast he walks, in dots a step, and the pace of its pictures where the game's own isn't as near as it can be."""

    out = {}
    for way, pace in WALKS.items():
        rows = takes[f"basic/walk-{way}"]
        steps = [abs(b["x"] - a["x"]) for a, b in zip(rows, rows[1:])]
        going = sorted(s for s in steps if s > 0.5)
        out[way] = drafter.tidy(2 * going[len(going) // 2], 2)
        turns = [i for i, (a, b) in enumerate(zip(rows, rows[1:])) if a["pic"] != b["pic"] and abs(b["x"] - a["x"]) > 0.5]
        lasts = sorted(b - a for a, b in zip(turns[1:], turns[2:]))
        each = lasts[len(lasts) // 2] / 2
        if abs(each - pace) > 0.5:
            out[f"{way}_rate"] = round(each)
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("randomizer")
    parser.add_argument("work")
    parser.add_argument("fighter", nargs="*")
    parser.add_argument("--fighters", type=Path, default=record.FIGHTERS)
    args = parser.parse_args()
    sys.path[:0] = [str(record.FIGHTERS), str(Path(args.randomizer) / "src")]
    import roster

    for name in args.fighter or record.numbers():
        takes, folder = compare.reference(args, name), args.fighters / name
        made, shown = (json.loads((folder / f"{n}.json").read_text()) for n in ("character", "animations"))
        own = set(json.loads((folder / "import.json").read_text())["sprites"])
        strikes, said = {}, []
        for blow, every in BLOWS.items():
            rows = takes.get(f"basic/{TAKES.get(blow, blow)}") or []
            hits = [(i, e[1]) for i, r in enumerate(rows) for e in r["events"] if e[0] == "strike"]
            if not hits:
                said.append(f"no {blow}")
                continue
            boxes = [b for _, b in hits]
            x, y, width, height = max(boxes, key=boxes.count)
            if blow in KICKS and y + height < drafter.HEADS:
                height = drafter.HEADS - y
            strikes[blow] = drafter.package_box((x, y, width, height))
            strikes[blow][2] = min(strikes[blow][2], WIDEST)
            strikes[blow][0] = min(strikes[blow][0], strikes[blow][2] + NEAREST)  # nobody is too near for it
            old = shown.get(blow, [[]])[0]
            if every and old and all(isinstance(p, str) or set(p) == {"quick"} for p in old):
                new = way(rows, hits[0][0], every, own, isinstance(old[-1], dict))
                last = old[-1]["quick"] if isinstance(old[-1], dict) else old[-1]
                if new and new[-1] != last and last in own and any(r["pic"] == last for r in rows[:hits[0][0]]):
                    new[-1] = last  # his strikes on the way back from it, the game's while it is there
                if not new or new[-1] != last:
                    said.append(f"{blow} keeps its pictures")
                elif [p if isinstance(p, str) else p["quick"] for p in old] != new:
                    if isinstance(old[-1], dict):
                        new[-1] = {"quick": new[-1]}
                    shown[blow][0] = new
        stance = [r["pic"] for r in takes["basic/stance"]]
        turns = [i for i, (a, b) in enumerate(zip(stance, stance[1:])) if a != b]
        lasts = sorted(b - a for a, b in zip(turns, turns[1:]))
        made["stance_rate"], made["strikes"] = round(lasts[len(lasts) // 2] / 2 + 0.01), strikes
        made["walk"] = walking(takes)
        combos(made, shown, takes, own)
        for n, v in (("character", made), ("animations", shown)):
            (folder / f"{n}.json").write_text(roster.text(v) + "\n")
        print(name, made["stance_rate"], made["walk"], *said, sep="; ")


if __name__ == "__main__":
    main()
