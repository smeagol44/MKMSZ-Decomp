"""Put a move of the Trilogy beside the same move of a package in Absolute Zero.

    compare.py TAKES MKMSZ_IMAGE PACKAGES WORK FIGHTER [MOVE[/CASE] ...]   both, phase by phase
    compare.py TAKES MKMSZ_IMAGE PACKAGES WORK --table                     one line for each move of all
    compare.py TAKES MKMSZ_IMAGE PACKAGES WORK --json FILE                 the same for matrix.py

TAKES is absolute-zero/tests/takes.c, WORK the folder of record.py. All times are steps of the simulation,
30 in a second, which are two ticks of the Trilogy. Places are dots, from where the fighter
stood when the move began; forward and down are positive.
"""

import argparse
import json
import os
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import record

PADS = {"up": 0x1000, "down": 0x4000, "forward": 0x2000, "back": 0x8000, "high-punch": 0x10, "low-punch": 0x80, "high-kick": 0x20, "low-kick": 0x40, "block": 8, "run": 4}
SPECIAL = {0x603, 0x60B, 0x504}
# A take's length, and how close a number has to be to count as the same.
TAIL, CLOSE = 110, 6
SCALE_X, SCALE_Y = 0.8, 0.85      # how the Trilogy measures a body's strike
OWN_X, OWN_Y = 0.9, 0.94          # and Mythologies any strike


def pads(words):
    return sum(PADS[w] for w in words.split())


# ---- Both sides in one form: a list of steps ---------------------------------
def donor(rows, names, start=None):
    """The Trilogy's ticks from the move's first one on, as rows with a time in steps."""

    if start is None:
        start = next((i for i, r in enumerate(rows) if any(e[0] in ("special", "propel", "quick") and e[1] == 1 for e in r.get("events", []))), None)
    if start is None:
        return []
    before = rows[max(start - 1, 0)]["me"]
    x, y, out = before["x"], rows[0]["me"]["y"] if before["y"] == rows[0]["me"]["y"] else 0, []
    for i, r in enumerate(rows[start:]):
        me, foe = r["me"], r["foe"]
        events = []
        for e in r.get("events", []):
            if e[0] == "strike" and e[1] in (1, 0):
                events.append(("strike", (round(e[2] * SCALE_X), round(e[3] * SCALE_Y), round(e[4] * SCALE_X), round(e[5] * SCALE_Y)), e[8] >> 8 & 0xFF, e[8] & 0xFF, e[6] >> 8 & 0xFF))
            elif e[0] == "box" and e[1] in (1, 0):
                events.append(("strike", tuple(e[2:6]), e[7] >> 8 & 0xFF, e[7] & 0xFF, e[6] >> 8 & 0xFF))
            elif e[0] in ("sound", "shake", "jump"):
                events.append(("his " * (e[1] == 2) + e[0], *e[2:]))
        out.append({"t": i / 2, "x": me["x"] - x, "y": me["y"] - y, "pic": names.get(me["frame"], f"{me['frame']:x}"), "left": me["left"], "act": me["act"], "foe": (foe["x"] - x, foe["y"] - y, foe["act"], foe["hp"], foe["left"]),
                    "shots": [(s["x"] - x, s["y"] - y, names.get(s["frame"], f"{s['frame'] & 0xFFFFFF:x}"), s["act"]) for s in r.get("shots", []) if s["act"] not in BLOOD], "events": events})
    return out


BLOOD = set(range(0x203, 0x210)) | {0x11, 0x12}


def native(lines, sounds, before):
    """What takes.c told, from the step on in which the move began."""

    rows = []
    for line in lines:
        w = line.split()
        row = {"x": float(w[2]), "y": float(w[3]), "act": int(w[4], 16), "pic": w[5], "left": int(w[6] == "L"), "ice": int(w[7]),
               "foe": (float(w[9]), float(w[10]), int(w[11], 16), int(w[13]), int(w[14] == "L")), "shots": [], "events": []}
        i = 17
        while i < len(w):
            if w[i] in ("shot", "effect"):
                row["shots"].append((float(w[i + 1]), float(w[i + 2]), w[i + 3], w[i]))
                i += 4
            elif w[i] == "strike":
                box, reaction, damage = [int(v) for v in w[i + 1].split(",")], int(w[i + 2], 16), int(w[i + 3], 16)
                row["events"].append(("strike", (round(box[0] * OWN_X), round(box[1] * OWN_Y), round(box[2] * OWN_X), round(box[3] * OWN_Y)), damage >> 8, damage & 0xFF, reaction >> 8))
                i += 5
            else:
                row["events"].append((w[i], sounds.get(int(w[i + 1]), int(w[i + 1]))))
                i += 2
        rows.append(row)
    start = next((i for i, r in enumerate(rows) if i >= before and (r["act"] in SPECIAL or i and r["ice"] < rows[i - 1]["ice"])), None)
    if start is None:
        return []
    x, y = rows[max(start - 1, 0)]["x"], 0
    for i, r in enumerate(rows):
        r["t"] = i - start
        r["x"] -= x
        r["foe"] = (r["foe"][0] - x, *r["foe"][1:])
        r["shots"] = [(s[0] - x, *s[1:]) for s in r["shots"]]
    return rows[start:]


# ---- Numbers from the original's sounds and pictures ---------------------------
def names_of(fighter):
    made = json.loads((record.FIGHTERS / fighter / "import.json").read_text())
    out = {}
    for kind in ("art", "sprites"):
        for name, v in made[kind].items():
            at = v.get("frame") or v.get("part")
            if isinstance(at, str):
                out.setdefault(int(at, 16), name)
    return out


# ---- Telling it ------------------------------------------------------------------
def phases(rows):
    """Runs of one picture, with what happens in them."""

    out = []
    for r in rows:
        key = (r["pic"], r["left"])
        if not out or out[-1]["key"] != key:
            out.append({"key": key, "from": r, "rows": []})
        out[-1]["rows"].append(r)
    return out


def number(v):
    return f"{v:.1f}".rstrip("0").rstrip(".") if v else "0"


def tell(rows, length):
    lines, last = [], None
    for p in phases(rows):
        a, b = p["rows"][0], p["rows"][-1]
        step = rows[1]["t"] - rows[0]["t"] if len(rows) > 1 else 1
        text = f"{a['t']:5.1f} +{(b['t'] - a['t'] + step):4.1f} {a['pic']:<18}{'<' if a['left'] else ' '} x {number(a['x']):>6} > {number(b['x']):<6} y {number(a['y']):>6} > {number(b['y']):<6} act {a['act']:x}"
        said = []
        for r in p["rows"]:
            for e in r["events"]:
                if e[0] == "strike":
                    if last and last[0] == e:
                        last[1] = r["t"]
                        continue
                    last = [e, r["t"]]
                    said.append(f"@{number(r['t'])} strike {e[1]} dmg {e[2]}/{e[3]} react {e[4]}")
                else:
                    said.append(f"@{number(r['t'])} {e[0]} {' '.join(str(v) for v in e[1:])}")
        lines.append(text + ("  " + "; ".join(said) if said else ""))
        if a["t"] > length:
            break
    return lines


def tell_foe(rows):
    """Where the enemy goes: a point whenever his speed or action changes."""

    out, step = [], rows[1]["t"] - rows[0]["t"] if len(rows) > 1 else 1
    for i, r in enumerate(rows):
        x, y, act, hp, left = r["foe"]
        if i and (act, hp) == (rows[i - 1]["foe"][2], rows[i - 1]["foe"][3]) and (r["t"] % 4 or (x, y) == rows[max(i - int(4 / step), 0)]["foe"][:2]):
            continue
        out.append(f"{number(r['t'])}:{number(x)},{number(y)}{'' if left else '>'}/{act:x}/{hp}")
    return "  foe " + " ".join(out[:44])


def tell_shots(rows):
    tracks, step = [], rows[1]["t"] - rows[0]["t"] if len(rows) > 1 else 1
    for r in rows:
        for x, y, pic, kind in r["shots"]:
            near = [t for t in tracks if t["kind"] == kind and t["end"] == r["t"] - step and abs(t["at"][-1][0] - x) < 40 and abs(t["at"][-1][1] - y) < 40]
            if near:
                t = min(near, key=lambda t: abs(t["at"][-1][0] + t["v"][0] - x) + abs(t["at"][-1][1] + t["v"][1] - y))
                t["v"] = (x - t["at"][-1][0], y - t["at"][-1][1])
            else:
                t = {"kind": kind, "start": r["t"], "at": [], "pics": [], "v": (0, 0)}
                tracks.append(t)
            t["end"] = r["t"]
            t["at"].append((x, y))
            if not t["pics"] or t["pics"][-1][0] != pic:
                t["pics"].append([pic, 0])
            t["pics"][-1][1] += step
    out = []
    for t in tracks[:12]:
        every = max(1, int(4 / step))
        places = t["at"][:: every] + [t["at"][-1]]
        out.append(f"  {t['kind'] if isinstance(t['kind'], str) else format(t['kind'], 'x')} {number(t['start'])}-{number(t['end'])} " + " ".join(f"{number(x)},{number(y)}" for x, y in places[:14]) +
                   " | " + " ".join(f"{p}*{number(n)}" for p, n in t["pics"][:9]))
    return out


# ---- Playing ---------------------------------------------------------------------
def script(command, held):
    out, hold = [], PADS[command["hold"]] if "hold" in command else 0
    if "release" in command:
        out.append((max(held // 2 + 12, 4), PADS[command["release"]]))
    if hold:
        out.append((3, hold))
    for word in command.get("sequence", []):
        out += [(2, PADS[word] | hold), (1, hold)]
    press = command.get("press") or []
    press = [press] if isinstance(press, str) else press
    if press:
        out.append((3, sum(PADS[p] for p in press) | hold))
    return out


def play(args, name, wanted):
    """{take: rows} of a package."""

    folder, lines, before = Path(args.packages) / name, [], {}
    for take in wanted:
        move, case = take.split("/")
        distance, guard = record.CASES.get(case, (record.NEAR, False))
        if move == "basic":
            distance = 60 if case not in ("walk-forward", "run", "flip-forward") else record.FAR
            tape = [((n + 1) // 2, pads(words)) for n, words in record.BASICS[case]]
            before[take] = 0
        else:
            made = json.loads((folder / "moves" / f"{move}.json").read_text())
            tape = script(made["commands"][0], made.get("held", 0))
            if made.get("only_in_air"):
                tape = [(3, 0x1000), (6, 0)] + tape
            if "grab" in made:
                tape = [(3, 0x1000), (4, 0)] + tape
            before[take] = sum(n for n, _ in tape) - 4 - 3
            tape.append((TAIL, 0))
            distance = extra(name).get(move, {}).get("distance", {}).get(case, distance)
        lines.append(f"{take} {distance} {'guard' if guard else 'open'} " + ",".join(f"{n}:{p:x}" for n, p in tape if n))
    done = subprocess.run([args.takes, args.image, str(folder)], input="\n".join(lines) + "\n", capture_output=True, text=True, env=os.environ | {"BYWARD_THREADS": "off"})
    if done.returncode:
        raise SystemExit(f"{name}: {done.stderr[-300:]}")
    out, now = defaultdict(list), None
    for line in done.stdout.splitlines():
        if line.startswith("take "):
            now = line[5:]
        else:
            out[now].append(line)
    return {t: native(out[t], {}, before[t]) if not t.startswith("basic/") else plain(out[t]) for t in wanted}


def plain(lines):
    global SPECIAL
    keep, SPECIAL = SPECIAL, set(range(0x10000))
    try:
        return native(lines, {}, 0)
    finally:
        SPECIAL = keep


def extra(name):
    return json.loads(record.EXTRA.read_text()).get(name, {})


def reference(args, name):
    """{take: rows} of the Trilogy, also of moves that a fighter has from another one."""

    folder = Path(args.work) / "records"
    own = json.loads((folder / f"{name}.json").read_text())
    names = names_of(name)
    out = {t: donor(v["rows"], names, 0 if t.startswith("basic/") else None) for t, v in own.items()}
    for move, how in extra(name).items():
        if "like" in how:
            who, theirs = how["like"].split("/")
            other = json.loads((folder / f"{who}.json").read_text())
            for case in record.CASES:
                if f"{theirs}/{case}" in other:
                    out[f"{move}/{case}"] = donor(other[f"{theirs}/{case}"]["rows"], names_of(who))
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes")
    parser.add_argument("image")
    parser.add_argument("packages")
    parser.add_argument("work")
    parser.add_argument("fighter", nargs="?")
    parser.add_argument("moves", nargs="*")
    args = parser.parse_args()
    theirs = reference(args, args.fighter)
    wanted = [t for t in theirs if not args.moves or t in args.moves or t.split("/")[0] in args.moves]
    ours = play(args, args.fighter, wanted)
    for take in wanted:
        for side, rows in (("Trilogy", theirs[take]), ("Absolute Zero", ours[take])):
            print(f"== {take}: {side}")
            if not rows:
                print("  did not begin")
                continue
            print(*tell(rows, 70), sep="\n")
            shots = tell_shots(rows)
            if shots:
                print(*shots, sep="\n")
            print(tell_foe(rows))


if __name__ == "__main__":
    main()
