"""Put a move of the Trilogy beside the same move of a package in Absolute Zero.

    compare.py TAKES MKMSZ_IMAGE PACKAGES WORK FIGHTER [MOVE[/CASE] ...]   both, phase by phase
    compare.py TAKES MKMSZ_IMAGE PACKAGES WORK [FIGHTER ...] --table        what differs, one line for each take
    compare.py TAKES MKMSZ_IMAGE PACKAGES WORK --json FILE                 all that was measured
    compare.py TAKES MKMSZ_IMAGE PACKAGES WORK --receipt FILE              times and results without any of
                                                                          the games' data, for matrix.py
    compare.py TAKES MKMSZ_IMAGE PACKAGES WORK --ordinary FILE             the same of blows, movement and combos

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
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import record

PADS = {"up": 0x1000, "down": 0x4000, "forward": 0x2000, "back": 0x8000, "high-punch": 0x10, "low-punch": 0x80, "high-kick": 0x20, "low-kick": 0x40, "block": 8, "run": 4}
SPECIAL = {0x603, 0x60B, 0x504}
# A take's length, and how close a number has to be to count as the same.
TAIL, CLOSE, PUSHED = 110, 8, 12  # two bodies that meet push each other a little differently
SCALE_X, SCALE_Y = 0.8, 0.85      # how the Trilogy measures a body's strike
OWN_X, OWN_Y = 0.9, 0.94          # and Mythologies any strike
STRUCK = 0x503                          # an enemy in a reaction, here
THROWS = (0x504, 0x403)                 # what he does in both games while he holds somebody in the air
REACH = 7                         # so much farther a blow reaches the Trilogy's enemies, who are broader

TALLER = 24                       # and so much sooner somebody who jumps, for there they aren't as small as here
AIRBORNE = -30                    # dots; he who strikes from there means somebody who jumps

OWN_WAY = 0x308                   # Mythologies' enemy steps back by himself
JUMPING = 0x30A                   # the Trilogy's enemy jumps by himself
NORMALS = range(0x100, 0x10F)


def reaching(box, more=REACH):
    """A donor's strike box as it has to be here to touch as early and as near: broader on both sides, but in front of him."""

    x, y, width, height = box
    return x + more, y, max(width, min(width + 2 * more, x + more - 2)), height


def shot_kinds(own):
    """Which actions of the donor's objects are a move's projectiles: 0x700 to 0x70F, or what commands.json says."""

    kinds = [int(k, 16) for k in own.get("shots", [])]
    return lambda k: isinstance(k, int) and (k in kinds or not kinds and 0x700 <= k < 0x710)


def pads(words):
    return sum(PADS[w] for w in words.split())


# ---- Both sides in one form: a list of steps ---------------------------------
def donor(rows, names, body, start=None, shown=(), high=False):
    """The Trilogy's ticks from the move's first one on, as rows with a time in steps."""

    if start is None:
        begun = [i for i, r in enumerate(rows) if any(e[0] in ("special", "propel", "quick") and e[1] == 1 for e in r.get("events", []))]
        start = next((i for i in begun if rows[i]["me"]["act"] not in NORMALS), next(iter(begun), None))  # a button that is held kicks first
    if start is None:  # throws are no move of their own there
        start = next((i for i, r in enumerate(rows) if r["me"]["act"] in THROWS and rows[i - 1]["me"]["y"] < -30), None)
    if start is None:
        return []
    before = rows[max(start - 1, 0)]["me"]
    x, y, out = before["x"], rows[0]["me"]["y"] if before["y"] == rows[0]["me"]["y"] else 0, []
    flying = rows[start]["me"]["y"] < AIRBORNE
    for i, r in enumerate(rows[start:]):
        me, foe = r["me"], r["foe"]
        events, tall = [], TALLER * (high and me["y"] < AIRBORNE or high and flying)
        for e in r.get("events", []):
            if e[0] == "strike" and e[1] != 2:
                events.append(("strike" if e[1] < 2 else "its strike", (round(e[2] * SCALE_X), round(e[3] * SCALE_Y), round(e[4] * SCALE_X), round(e[5] * SCALE_Y) + tall), e[8] >> 8 & 0xFF, e[8] & 0xFF, e[6] >> 8 & 0xFF))
            elif e[0] == "box" and e[1] != 2:
                events.append(("strike" if e[1] < 2 else "its strike", (*e[2:5], e[5] + tall), e[7] >> 8 & 0xFF, e[7] & 0xFF, e[6] >> 8 & 0xFF))
            elif e[0] in ("sound", "shake", "jump"):
                if e[0] != "sound" or (e[1] not in BLOOD or e[1] in shown) and e[2] != 0x7FFF:
                    events.append(("his " * (e[1] == 2) + "its " * (e[1] > 2) + e[0], *e[2:]))
        out.append({"t": i / 2, "x": me["x"] - x, "y": me["y"] - y, "step": (me["x"] - rows[max(start + i - 1, 0)]["me"]["x"], me["y"] - rows[max(start + i - 1, 0)]["me"]["y"]), "pic": "nothing" if me.get("flags", 0) & HIDDEN else body.get(me["frame"], f"{me['frame']:x}"), "left": me["left"], "act": me["act"], "colors": me.get("colors"), "foe": (foe["x"] - x, foe["y"] - y, foe["act"], foe["hp"], foe["left"]),
                    "shots": [(s["x"] - x, s["y"] - y, names.get(s["frame"] & 0xFFFFFF, f"{s['frame'] & 0xFFFFFF:x}"), s["act"], s.get("colors"), s["left"]) for s in r.get("shots", []) if s["act"] not in BLOOD or s["act"] in shown], "events": events})
    if out:
        out[0]["start"] = start
        if start and rows[start]["foe"]["hp"] < rows[start - 1]["foe"]["hp"]:  # hit in the move's first tick
            out[0]["foe"] = (rows[start - 1]["foe"]["x"] - x, rows[start - 1]["foe"]["y"] - rows[0]["foe"]["y"], *out[0]["foe"][2:3], rows[start - 1]["foe"]["hp"], *out[0]["foe"][4:])
        rest = out[0]["rest"] = rows[0]["foe"]["y"]
        if any(r["foe"]["y"] - rest < -8 and r["foe"]["hp"] == rows[0]["foe"]["hp"] and r["foe"]["act"] == JUMPING for r in rows[: start + 24]):
            out[0]["places"] = jump_of([(r["foe"]["x"] - x, r["foe"]["y"] - rest, r["foe"]["hp"] == rows[0]["foe"]["hp"] and r["foe"]["act"] >> 8 == 3) for r in rows])
    return out


def jump_of(way):
    """The places of an enemy who jumps, and where he would have been if nothing had hit him: (x, y, whether he is free)"""

    free = next((i for i, p in enumerate(way) if not p[2]), len(way))
    out = [p[:2] for p in way[:free]]
    if 3 < free < len(way) and out[-1][1] < -4:
        (_, a), (_, b), (x, c) = out[-3:]
        dy, pull = c - b, c - 2 * b + a
        while c < 0 and len(out) < len(way):
            dy += pull
            c = min(c + dy, 0)
            out.append((x, c))
    return out


HIDDEN = 0x20  # a mark of an object that isn't drawn
BLOOD = set(range(0x200, 0x210)) | {0x11, 0x12}


def native(lines, before, ground=119, special=SPECIAL):
    """What takes.c told, from the step on in which the move began."""

    rows = []
    for line in lines:
        w = line.split()
        row = {"x": float(w[2]), "y": float(w[3]), "act": int(w[4], 16), "pic": w[5], "left": int(w[6] == "L"), "ice": int(w[7]),
               "foe": (float(w[9]), float(w[10]), int(w[11], 16), int(w[13]), int(w[14] == "L")), "shots": [], "events": []}
        i = 17
        while i < len(w):
            if w[i] in ("shot", "effect", "trail"):
                row["shots"].append((float(w[i + 1]), float(w[i + 2]) + ground - 119, w[i + 3], w[i]))
                i += 4
            elif w[i] == "strike":
                box, reaction, damage = [int(v) for v in w[i + 1].split(",")], int(w[i + 2], 16), int(w[i + 3], 16)
                box[1] += ground - 119 if w[i + 4] == "him" else 0
                row["events"].append(({"him": "strike", "shot": "its strike"}.get(w[i + 4], "his strike"), (round(box[0] * OWN_X), round(box[1] * OWN_Y), round(box[2] * OWN_X), round(box[3] * OWN_Y)), damage >> 8, damage & 0xFF, reaction >> 8))
                i += 5
            else:
                row["events"].append((w[i], w[i + 1]))
                i += 2
        rows.append(row)
    start = next((i for i, r in enumerate(rows) if i >= before and (r["act"] in special or i and r["ice"] < rows[i - 1]["ice"])), None)
    if start is None:
        return []
    x, y = rows[max(start - 1, 0)]["x"], 0
    rows[start]["moved"] = x
    rows[start]["from"] = rows[max(start - 1, 0)]["y"]
    rows[start]["start"], rows[start]["before"] = start, before
    rows[start]["onset"] = start - before - 4  # play() looks from four steps before the last press on
    if start and rows[start]["foe"][3] < rows[start - 1]["foe"][3]:  # hit in the move's first step
        rows[start]["foe"] = rows[start - 1]["foe"]
    for i, r in enumerate(rows):
        r["t"] = i - start
        r["x"] -= x
        r["foe"] = (r["foe"][0] - x, *r["foe"][1:])
        r["shots"] = [(s[0] - x, *s[1:]) for s in r["shots"]]
    return rows[start:]


# ---- Numbers from the original's sounds and pictures ---------------------------
def names_of(fighter, body=False):
    """{place of a picture in the file: its name}, for the body or for the pictures of moves."""

    made = json.loads((record.FIGHTERS / fighter / "import.json").read_text())
    out = {}
    for kind in ("sprites", "art") if body else ("art", "sprites"):
        for name, v in made[kind].items():
            at = v.get("frame") or v.get("part") or v.get("shared")
            if isinstance(at, str):
                out.setdefault(int(at, 16), name)
                if "part" in v:
                    out.setdefault(int(at, 16) - 8, name)  # a frame with this part alone
    return out


def sounds_of(args, fighter):
    """What the sounds of both sides play: {number or name: [the recordings of one, of another that may come instead ...]}."""

    known = Path(args.work) / "sounds.json"
    if not known.exists():
        raise SystemExit(f"{known} is missing: sounds.py makes it")
    out = {int(n): [tuple(w)] for n, w in json.loads(known.read_text()).items()}
    folder = record.FIGHTERS / fighter
    waves, made = json.loads((folder / "import.json").read_text())["sounds"], json.loads((folder / "sounds.json").read_text())

    def said(name):
        row = made[name]
        if "any" in row:
            return [w for n in row["any"] for w in said(n)]
        return [tuple(waves.get(one["wave"][len("sounds/") : -len(".wav")]) for one in row.get("layers", [row]))]

    out |= {n: said(n) for n in made}
    # Which of his shouts goes with a blow is chance, and so is how a step sounds.
    steps = [n for n in out if n in STEPS or n in made and any(w in out.get(s, []) for w in said(n) for s in STEPS)]
    for some in [[n for n in made if n.startswith("voice-attack") and "+" not in n], steps, *(row["any"] for row in made.values() if "any" in row)]:
        some = [w for n in some for w in out[n]]
        out = {n: w + some if any(one in some for one in w) else w for n, w in out.items()}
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
                if e[0].endswith("strike"):
                    if last and last[0] == e:
                        last[1] = r["t"]
                        continue
                    last = [e, r["t"]]
                    said.append(f"@{number(r['t'])} {e[0]} {e[1]} dmg {e[2]}/{e[3]} react {e[4]}")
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
        for x, y, pic, kind, *_ in r["shots"]:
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
    words = command.get("sequence", [])
    if words[:1] == ["up"] and not hold:  # who doesn't guard would jump
        out, words = [(4, PADS["block"]), (2, PADS["block"] | PADS["up"]), (1, PADS["block"]), (1, 0)], words[1:]
    for word in words:
        out += [(2, PADS[word] | hold), (1, hold)]
    press = command.get("press") or []
    press = [press] if isinstance(press, str) else press
    if press:
        out.append((3, sum(PADS[p] for p in press) | hold))
    return out


OUT_OF_REACH = 600
EVERYBODY = ("basic/", "combo/")  # what is no move of his own
# How a combo's presses are tried: each so many steps after the original's and the last one so many more, or one every so many.
RHYTHMS = ("0,0", "1,0", "2,0", "-1,0", "0,-1", "0,-2", "1,-2", 6, 5, 7, 8, 9, 4)
LATE = 3  # a command's last press comes so many steps after the first one at which the move may begin
COMBO_TAIL = 60
NARROWER = 12  # dots; so much nearer somebody has to be here for a combo
WAITS = range(1, 22)  # how many steps after leaving the ground a move in the air is tried


def play(args, name, wanted, theirs):
    """{take: rows} of a package, with the enemy as far away when the move begins as in `theirs`."""

    first = played(args, name, wanted, theirs, {})
    # Both walk a little while they enter the command, but not equally far.
    off = {t: theirs[t][0]["foe"][0] - r[0]["foe"][0] for t, r in first.items() if r and theirs[t] and not t.startswith(EVERYBODY)}
    ways = [t for t, r in first.items() if r and theirs[t] and "places" in theirs[t][0]]  # a jump is seen from where he is then
    off = {t: d for t, d in off.items() if abs(d) > 1 and not t.endswith(record.MISS) and t not in ways}
    off |= {t: first[t][0]["moved"] for t in ways}
    # Somebody who jumps has to be as high as there when the move begins.
    late = {t: r[0]["start"] - r[0]["before"] for t, r in first.items() if r and theirs[t] and "places" in theirs[t][0]}
    late = {t: n for t, n in late.items() if n != LATE}
    again = [t for t in wanted if t in off or t in late]
    second = played(args, name, again, theirs, off, late) if again else {}
    return {t: second.get(t) or first[t] for t in wanted}


def played(args, name, wanted, theirs, nearer, late={}):
    """The same with the enemy so much farther. A move in the air begins as high as in `theirs`."""

    folder, lines, before = Path(args.packages) / name, [], {}
    air = {p.stem for p in folder.glob("moves/*.json") if {"only_in_air", "grab"} & set(json.loads(p.read_text()))}
    for take, wait in [(t, n) for t in wanted for n in (WAITS if t.split("/")[0] in air else RHYTHMS if t.startswith("combo/") else (6,))]:
        (move, case), wanted_as = take.split("/"), take
        take = f"{take}#{wait}" if move in air or move == "combo" else take
        distance, guard = record.CASES.get(case, (record.NEAR, False))
        if move == "basic":
            distance = 60 if case not in ("walk-forward", "run", "flip-forward") else record.FAR
            tape = [((n + 1) // 2, pads(words)) for n, words in record.BASICS[case]]
            before[take] = 0
        elif move == "combo":
            string, (presses, distance) = record.strings(name)[int(case) - 1], theirs[wanted_as][0]["rhythm"]
            distance -= NARROWER
            if isinstance(wait, str) and len(presses) == len(string):
                later, last = map(int, wait.split(","))
                at = [(p + 1) // 2 + later * (i > 0) + last * (i + 1 == len(string)) for i, p in enumerate(presses)]
            else:
                at = [i * (6 if isinstance(wait, str) else wait) for i in range(len(string))]
            at.append(at[-1] + 6)
            tape = [part for a, b, press in zip(at, at[1:], string) for part in ((2, pads(press)), (b - a - 2, 0))] + [(COMBO_TAIL, 0)]
            before[take] = 0
        else:
            made = json.loads((folder / "moves" / f"{move}.json").read_text())
            tape = script(made["commands"][0], made.get("held", 0))
            if move in air:
                tape = [(3, 0x1000), (wait, 0)] + tape
            before[take] = sum(n for n, _ in tape) - 4 - 3
            tape.append((max(TAIL, len(theirs[wanted_as] or ()) // 2 + 10), 0))
            if case == record.MISS:
                distance = OUT_OF_REACH  # Mythologies' enemies don't duck
            elif theirs[wanted_as]:
                distance = theirs[wanted_as][0]["foe"][0]
        first, line = (theirs[wanted_as] or [{}])[0], ""
        if "places" in first:
            at = [first["start"] + 2 * (n - before[take] - late.get(wanted_as, LATE)) for n in range(sum(n for n, _ in tape))]
            last = first["start"] - 1 if "grab" in made else len(first["places"]) - 1  # until he has him
            at = [first["places"][min(max(i, 0), last)] for i in at]
            line = " " + ";".join(f"{x + nearer.get(wanted_as, 0):.1f},{y:.1f}" for x, y in at)
        lines.append(f"{take} {distance + nearer.get(wanted_as, 0):.0f} {'guard' if guard else 'open'} " + ",".join(f"{n}:{p:x}" for n, p in tape if n) + line)
    done = subprocess.run([args.takes, args.image, str(folder)], input="\n".join(lines) + "\n", capture_output=True, text=True, env=os.environ | {"BYWARD_THREADS": "off"})
    if done.returncode:
        raise SystemExit(f"{name}: {done.stderr[-300:]}")
    out, now = defaultdict(list), None
    for line in done.stdout.splitlines():
        if line.startswith("take "):
            now = line[5:]
        else:
            out[now].append(line)
    ground = json.loads((folder / "character.json").read_text()).get("ground", 119)
    let_go = {p.stem for p in folder.glob("moves/*.json") if "release" in json.loads(p.read_text())["commands"][0]}
    made = {t: native(out[t], n, ground) if not t.startswith(EVERYBODY) else native(out[t], 0, special=range(0x10000)) for t, n in before.items()}
    for t, rows in made.items():
        if rows and "onset" in rows[0] and t.split("/")[0] in let_go:
            rows[0]["onset"] -= 3  # the last of the command is letting go, after the press
    for take in wanted:
        if take.startswith("combo/"):  # the first at which as many blows hit
            tried = [made.pop(f"{take}#{n}") for n in RHYTHMS]
            made[take] = max(tried, key=lambda rows: min(len(hits_of(rows)), len(hits_of(theirs[take]))))
        if take.split("/")[0] in air:
            tried = [(n, made.pop(f"{take}#{n}")) for n in WAITS]
            tried = [r for _, r in tried if len(r) > 1 and r[0]["y"] < -4]
            want = theirs[take][0]["y"] - theirs[take][0]["step"][1] if theirs[take] else -60
            made[take] = min(tried, key=lambda r: abs(r[0]["from"] - want), default=[])
    return {t: made[t] for t in wanted}


def hits_of(rows):
    """[when, how much, what the enemy does then] for every blow that cost him health."""

    return [(b["t"], a["foe"][3] - b["foe"][3], next((r["foe"][2] for r in rows[i + 1 : i + 5] if r["foe"][2] >> 8 == 5), 0))
            for i, (a, b) in enumerate(zip(rows, rows[1:])) if b["foe"][3] < a["foe"][3]]


def extra(name):
    return json.loads(record.EXTRA.read_text()).get(name, {})


def reference(args, name):
    """{take: rows} of the Trilogy, also of moves that a fighter has from another one."""

    folder = Path(args.work) / "records"
    own = json.loads((folder / f"{name}.json").read_text())
    names, body = names_of(name), names_of(name, True)
    shown = {move: {int(k, 16) for k in how.get("shots", []) + how.get("also", [])} for move, how in extra(name).items()}
    high = {move for move, how in extra(name).items() if "foe_when_hit" in how}
    out = {t: donor(v["rows"], names, body, 0 if t.startswith(EVERYBODY) else None, shown.get(t.split("/")[0], ()), t.split("/")[0] in high) for t, v in own.items()}
    for t, v in own.items():
        if t.startswith("combo/"):
            out[t][0]["rhythm"] = v["presses"], v["distance"]
    for move, how in extra(name).items():
        if "like" in how:
            who, theirs = how["like"].split("/")
            other = json.loads((folder / f"{who}.json").read_text())
            for case in (*record.CASES, record.MISS):
                if f"{theirs}/{case}" in other:
                    out[f"{move}/{case}"] = donor(other[f"{theirs}/{case}"]["rows"], names_of(who), names_of(who, True))
    for who in {name} | {how["like"].split("/")[0] for how in extra(name).values() if "like" in how}:
        for take, how in record.takes(who):  # how long after the command the move began
            for t in [take] if who == name else [f"{m}/{take.split('/')[1]}" for m, e in extra(name).items() if e.get("like") == f"{who}/{take.split('/')[0]}"]:
                if out.get(t) and "start" in out[t][0] and not t.startswith(EVERYBODY):
                    out[t][0]["onset"] = (out[t][0]["start"] - record.pressed(how["script"], how.get("air", 0))) / 2
    return out


# ---- Numbers for a table -------------------------------------------------------------
REST = (0x303, 0x301)


def length_of(rows, resting):
    return max((i for i, r in enumerate(rows) if not resting(r)), default=-1) + 1


BURSTS = (0x103, 0x10B, 0x114, 0x207)  # what a projectile becomes when it hits


def kind_of(picture):
    """What it is a picture of: fire-3 is one of fire."""

    return picture.rstrip("0123456789").rstrip("-")


def follows(one, other):
    number = lambda picture: int(picture.rsplit("-", 1)[-1]) if picture[-1:].isdigit() and "-" in picture else 0
    return kind_of(one) == kind_of(other) and number(other) == number(one) + 1


def strange(was, picture):
    """Which of several at one place goes on: the one with the same picture or the next, or the one that begins."""

    if kind_of(was) != kind_of(picture):
        return 0.5 if follows("-0", "-" + picture.rsplit("-", 1)[-1]) else 1
    return 0 if was == picture else 0.1 if follows(was, picture) else 2


def tracks_of(rows, own):
    """The projectiles of a take, each as {step: (x, y, picture)}. `own` is what they are called there."""

    out = []
    for i, r in enumerate(rows):
        left = [s for s in r["shots"] if own(s[3]) or s[3] in BURSTS]
        for t in out:
            x, y, _ = t.get(i - 1, (None, 0, 0))
            if x is None:
                continue
            was = t[i - 1][2]
            bursts = lambda s: s[3] in BURSTS or kind_of(s[2]) != kind_of(was)  # which it does at the enemy
            near = [s for s in left if abs(s[0] - x) < (160 if bursts(s) else 60) and abs(s[1] - y) < 60 and not (strange(was, s[2]) == 2 and (s[3] in BURSTS or abs(s[0] - x) > 35))]
            if near:
                s = min(near, key=lambda s: abs(s[0] - x) + abs(s[1] - y) + strange(was, s[2]))
                left.remove(s)
                t[i] = s[:3]
        out += [{i: s[:3]} for s in left if own(s[3])]
    for t in out:  # in its first tick it may still lie at him with a picture that isn't its own
        a, b, c = (t.get(min(t) + k) for k in range(3))
        if c and all(k in "0123456789abcdef" for k in a[2]) and abs(abs(a[0] - b[0]) + abs(a[1] - b[1]) - abs(b[0] - c[0]) - abs(b[1] - c[1])) > 4:
            del t[min(t)]
    return [t for t in out if len(t) > 1]


SCREEN = 243  # dots; the Trilogy lets two fighters be no farther apart
EDGE = 140  # dots from him; an explosion on the enemy ends nearer or has cost health


def edge_of(ours):
    """The step at which a projectile of ours left the screen, if one did."""

    for t in tracks_of(ours, lambda k: k == "shot"):
        last = max(t)
        if last + 1 < len(ours) and (abs(t[last][0]) > EDGE or t[last][1] < -160):
            return last + 1
    return None


def measure(theirs, ours, own_shot=shot_kinds({}), sounds={}, roped=False, basic=False):
    """How far a take is from the original one. None where there is nothing to compare."""

    if not theirs:
        return {"seen": False}
    edge = edge_of(ours) if ours else None
    first = [next((s[:2] for r in side for s in r["shots"] if own_shot(s[3]) or s[3] == "shot"), None) for side in (theirs, ours)]
    if roped and all(first):  # a rope lies at its head here, and at his hand there
        dx, dy = first[0][0] - first[1][0], first[0][1] - first[1][1]
        moved = lambda e: (e[0], (e[1][0] - round(dx), e[1][1] - round(dy), max(e[1][2], min(e[1][2] + 2 * REACH, e[1][0] - round(dx) - 2)), e[1][3]), *e[2:]) if e[0] == "its strike" else e
        ours = [dict(r, shots=[(s[0] + dx, s[1] + dy, *s[2:]) for s in r["shots"]], events=[moved(e) for e in r["events"]]) for r in ours]
    end = length_of(theirs, lambda r: r["act"] in REST and not (basic and r["pic"].startswith("duck")) or r["act"] == 0 and r["pic"].startswith("stance"))
    # Mythologies takes projectiles away at the edge of the screen: from then on there is nothing to compare.
    if edge and (theirs[0]["foe"][0] > 150 or ours[0]["foe"][0] > 150) and all(r["foe"][3] == ours[0]["foe"][3] for r in ours):
        theirs = [dict(r, foe=theirs[0]["foe"], events=[e for e in r["events"] if e[0] != "its strike"], shots=[]) if r["t"] >= edge else r for r in theirs]
        theirs = [dict(r, events=[e for e in r["events"] if not e[0].startswith("its")]) if r["t"] >= edge else r for r in theirs]
        ours = [dict(r, events=[e for e in r["events"] if e[0] != "its strike"], shots=[]) if i >= edge else r for i, r in enumerate(ours)]
    if ours and ours[0]["foe"][0] > OUT_OF_REACH / 2:
        theirs = [dict(r, foe=theirs[0]["foe"]) for r in theirs]
    halves = theirs[1::2]
    if len(theirs) > 1 and theirs[1]["foe"][3] < theirs[0]["foe"][3]:  # hit in the first tick
        halves[0] = dict(halves[0], foe=theirs[0]["foe"])
    end, out = (end + 1) // 2, {"seen": True, "began": bool(ours)}
    if not ours:
        return out
    ends = length_of(ours, lambda r: r["act"] not in SPECIAL and (r["pic"].startswith(("stance", "turn")) or r["pic"] == "game"))
    out["length"] = [end, ends]
    out["onset"] = [theirs[0].get("onset"), ours[0].get("onset")]
    # A move in the air begins where his jump is by then.
    up, best = [min(r["y"] - r.get("step", (0, 0))[1], 0) if r["y"] < -30 else 0 for r in (theirs[0], ours[0])], None
    for late in (0, 1, -1, 2):
        far, wrong, n, where, turned = [0, 0], 0, 0, 0, 0
        for i in range(max(0, -late), min(end, len(halves), len(ours) - late)):
            b = ours[i + late]
            near = [(abs(r["x"] - b["x"]), abs(min(r["y"], 0) - up[0] - b["y"] + up[1])) for r in theirs[2 * i : 2 * i + 3]]  # within a tick
            off = min(near, key=sum)
            if max(off) > max(far):
                where = i + late
            far = [max(far[0], off[0]), max(far[1], off[1])]
            wrong += b["pic"] not in {t["pic"] for t in theirs[max(0, 2 * i - 1) : 2 * i + 4]}
            turned += b["left"] not in {t["left"] for t in theirs[max(0, 2 * i - 1) : 2 * i + 4]}
            n += 1
        score = far[0] + far[1] + 40 * (wrong + turned) / max(n, 1)
        if best is None or score < best[0] - 0.5:
            best = (score, late, far, wrong, n, where, turned)
    _, late, far, wrong, n, where, turned = best
    out |= {"facing": [turned, n], "late": late, "path": [round(v, 1) for v in far] + [where], "pictures": [wrong, n]}

    def struck(rows, step):
        at = [(i * step, e) for i, r in enumerate(rows) for e in r["events"] if e[0] in ("strike", "its strike")]
        boxes = [e[1] for _, e in at]
        return [at[0][0], at[-1][0], max(boxes, key=boxes.count), len(boxes)] if at else None

    def health(rows, step):
        return [[round(i * step, 1), a["foe"][3] - b["foe"][3]] for i, (a, b) in enumerate(zip(rows, rows[1:]), 1) if b["foe"][3] < a["foe"][3]]

    a, b = struck(theirs, 0.5), struck(ours, 1)
    if a or b:
        out["strike"] = [a, b]
    out["damage"] = [health(theirs, 0.5), health(ours, 1)]
    hit = next((i for i, r in enumerate(halves) if r["foe"][2] != halves[0]["foe"][2] or r["foe"][3] < halves[0]["foe"][3]), None)
    quiet = all(r["foe"][3] == halves[0]["foe"][3] for r in halves)  # only his pose tells that it hit him
    jumps = "places" in theirs[0] and theirs[0]["act"] not in THROWS and not quiet
    mine = next((i for i, r in enumerate(ours) if r["foe"][3] < ours[0]["foe"][3]), None) if jumps else next((i for i, r in enumerate(ours) if r["foe"][3] < ours[0]["foe"][3] or quiet and r["foe"][2] == STRUCK != ours[0]["foe"][2] or abs(r["foe"][0] - ours[0]["foe"][0]) > 3 or abs(r["foe"][1] - ours[0]["foe"][1]) > 3), None)
    if jumps:
        hit = next((i for i, r in enumerate(halves) if r["foe"][3] < halves[0]["foe"][3]), None)
    if theirs[0]["act"] in THROWS:
        hit = mine = 0
    if hit is not None and mine is not None:
        far = [[0], [0]]
        a0, b0 = (side[max(n - 1, 0)]["foe"] for side, n in ((halves, hit), (ours, mine)))  # from where he stood when it hit him
        if theirs[0]["act"] in THROWS:  # he takes him to a place of his own at once
            a0, b0 = (0, theirs[0]["rest"]), (0, 0)
        for i in range(min(len(halves) - hit, len(ours) - mine, 45)):
            a, b = halves[hit + i]["foe"], ours[mine + i]["foe"]
            if a[2] >> 8 == 3 and i > 4 or b[3] <= 0 or b[2] == OWN_WAY:  # he stands again, or jumps for himself
                break
            # The edge of the Trilogy's screen stops whoever flies or slides. Here he may go on, but not less far.
            edge = halves[0]["foe"][0] > 150 or abs(a[0] - halves[hit + i]["x"]) >= SCREEN
            ways = [a[0] - a0[0] - ours[min(max(mine + i + k, 0), len(ours) - 1)]["foe"][0] + b0[0] for k in (-2, -1, 0, 1, 2)]
            far[0].append(min(max(0, w if a[0] > halves[hit + i]["x"] else -w) if edge else abs(w) for w in ways))
            far[1].append(min(abs(a[1] - a0[1] - ours[min(max(mine + i + k, 0), len(ours) - 1)]["foe"][1] + b0[1]) for k in (-2, -1, 0, 1, 2)))
        far = [sorted(v)[int(len(v) * 0.85)] for v in far]  # places held for a tick or two are not always met
        out["enemy"] = [hit, mine] + [round(v, 1) for v in far]
    own = tracks_of(ours, lambda k: k == "shot")
    shots = [{i // 2: s for i, s in t.items() if i % 2} for t in tracks_of(theirs, own_shot)]
    shots, brief = [t for t in shots if len(t) > 1], len(shots)
    if len(own) < len(shots):  # one that hit before it left his hand is an effect here
        shown = {s[2] for t in shots for s in t.values()}
        own += [t for t in tracks_of(ours, lambda k: k in ("effect", "trail")) if t[min(t)][2] in shown][: len(shots) - len(own)]
    if shots or own:
        out["shots"] = [min(brief, max(len(shots), len(own))), len(own)]  # one that hits at once is hardly there
        far = []
        for a, b in zip(shots, own):
            i, j = min(a), min(b)
            best = None
            late = lambda m: (-2, -1, 0, 1, 2) if mine is not None and m >= mine else (-1, 0, 1)  # a step early or late, and the hit another one
            for i2, j2 in {(i, j), (max(i, j), max(i, j))} if abs(i - j) < 2 else {(i, j)}:  # from its own beginning, or at the same time
                n = [k for k in range(min(max(a) - i2, max(b) - j2) + 1) if i2 + k in a and j2 + k in b]
                if not n:
                    continue
                fast = max([abs(a[m + 1][0] - a[m][0]) for m in a if m + 1 in a and kind_of(a[m][2]) == kind_of(a[m + 1][2])] or [0])  # it bursts within a step's way
                foe = lambda side, m: side[min(m, len(side) - 1)]["foe"][0]

                def aside(m, n):
                    off, burst = abs(a[m][0] - b[n][0]), kind_of(a[m][2]) != kind_of(a[min(a)][2]) and any(k in a and k != m and abs(a[k][0] - a[m][0]) + abs(a[k][1] - a[m][1]) < 1 for k in (m - 1, m + 1))
                    if burst and mine is not None and n >= mine:  # on the enemy, who may have been pushed another way
                        off = min(off, abs(a[m][0] - foe(halves, m) - b[n][0] + foe(ours, n)))
                    return max(0, off - fast) if burst else off

                near = lambda k: min((aside(m, j2 + k), abs(a[m][1] - b[j2 + k][1])) for m in (i2 + k + d for d in late(j2 + k)) if m in a)
                off = [round(max(near(k)[c] for k in n), 1) for c in (0, 1)] + [sum(b[j2 + k][2] not in {a[m][2] for m in (i2 + k + d for d in late(j2 + k)) if m in a} for k in n), len(n)]
                best = min(best or [999, 999, 0, 0], off, key=lambda v: v[0] + v[1] + v[2])
            far.append([i, j, *(best or [999, 999, 0, 0]), max(a) - i, max(a) - i if roped or abs(b[max(b)][0]) > EDGE else max(b) - j])  # the Trilogy draws the taut rope in another way, and has no edge
        out["shot"] = far
    # Sounds of the move itself, by the Trilogy's numbers; how a hit sounds is the enemy's.
    out["sounds"] = [sorted([r["t"], n] for r in theirs[: 2 * max(end, ends) + 2] for n in {e[1] for e in r["events"] if e[0] in ("sound", "its sound")} if sounds.get(n, [n]) != [()]),
                     sorted([r["t"], e[1]] for r in ours[: ends + 1] for e in r["events"] if e[0] == "sound" and not all(c in "0123456789abcdef" for c in e[1]))]
    return out


def chained(theirs, ours, string):
    """How a string of a combo differs: when each blow hits, what it costs and how he comes back from the last one."""

    def back(rows, last):
        out = []
        for r in rows:
            if r["t"] >= last and r["pic"].startswith("stance"):
                break
            if r["t"] >= last and out[-1:] != [r["pic"]]:
                out.append(r["pic"])
        return out[1:]

    hits = hits_of(theirs), hits_of(ours)
    ends = [back(rows, h[-1][0]) if h else [] for rows, h in zip((theirs, ours), hits)]
    ends[0] = [p for p in ends[0] if not all(c in "0123456789abcdef" for c in p)]  # how the winner of that round poses
    return {"string": string, "hits": hits, "back": ends, "seen": bool(theirs), "began": bool(ours)}


def broken(m):
    """The same in words. Mythologies has its own numbers for what most blows of a combo cost."""

    (there, here), n, out = m["hits"], len(m["string"]), []
    if len(here) < n:
        out.append(f"{len(here)} of {n} blows hit" + (f", {len(there)} there" if len(there) != len(here) else ", as there"))
    elif len(there) < n:
        out.append(f"the recording has only {len(there)} of the {n} blows")
    between = [[b[0] - a[0] for a, b in zip(h, h[1:])] for h in (there, here)]
    late = [(i + 2, x, y) for i, (x, y) in enumerate(zip(*between)) if abs(x - y) > 3]
    out += [f"blow {i} comes {number(y)} steps after the last one, not {number(x)}" for i, x, y in late]
    if len(there) == len(here) == n and m["back"][0] != m["back"][1]:
        out.append("comes back with " + ", ".join(m["back"][1]) + " not " + ", ".join(m["back"][0]))
    return out


def recordings(events, sounds):
    """Each recording that is heard, on its own: [when, whose, what may be heard]. Some sounds are several at once."""

    out = []
    for at, what in events:
        ways = sounds.get(what) or [(what,)]
        out += [[at, what, {w[0] for w in ways}]] if all(len(w) == 1 for w in ways) else [[at, what, {one}] for one in ways[0]]
    return out


STEPS = (144, 145, 146, 147)  # how feet sound, one by chance
THE_GAMES = {173, 174, 175, 176, 177, 178, 358, 417, 146}  # a swing, a turn in the air and a landing: Mythologies plays its own at the same places


def faults(m, case="far", sounds={}, basic=False):
    """What of it is more than a small difference, in words. How enemies block is the game's own."""

    if not m["seen"]:
        return ["not recorded"]
    if not m["began"]:
        return ["did not begin"]
    if "string" in m:
        return broken(m)
    out = []
    theirs, ours = m.get("onset") or (None, None)  # what everybody does has none
    if not basic and (theirs is None) != (ours is None) or theirs is not None and abs(theirs - ours) > 1:
        out.append(f"begins {number(ours) if ours is not None else '?'} steps after the command, not {number(theirs) if theirs is not None else '?'}")
    if abs(m["length"][0] - m["length"][1]) > (2 if m["length"][0] else 3):
        out.append("length {} not {}".format(m["length"][1], m["length"][0]))
    guard, most = case == "guard", CLOSE if case == "far" and not m["damage"][0] else PUSHED
    if m["path"][0] > most or m["path"][1] > most:
        out.append("path off by {}, {} at {}".format(*m["path"]))
    if m["pictures"][0] > max(1, m["pictures"][1] * 0.08):
        out.append("{} of {} pictures".format(*m["pictures"]))
    if "strike" in m:
        a, b = m["strike"]
        if not a or not b:
            if a or not m["damage"][0]:  # a shock through the ground has no strike there
                out.append("a strike only " + ("there" if a else "here"))
        else:
            if abs(a[0] - b[0]) > 1.5 or abs(a[1] - b[1]) > 2.5:
                out.append(f"strike {b[0]}-{b[1]} not {a[0]}-{a[1]}")
            if (a[3] > 3 or case == "far") and all(any(abs(x - y) > 3 for x, y in zip(box, b[2])) for box in (reaching(a[2]), a[2])):
                out.append(f"box {b[2]} not {a[2]}")
    a, b = ([d[1] for d in side] for side in m["damage"])
    if sum(a) != sum(b) or len(a) != len(b):
        out.append(f"damage {b} not {a}")
    if "enemy" in m and not guard and (m["enemy"][2] > 12 or m["enemy"][3] > 12):
        out.append("enemy off by {}, {}".format(*m["enemy"][2:]))
    if "enemy" in m and abs(m["enemy"][0] - m["enemy"][1]) > 2:
        out.append("enemy reacts at {} not {}".format(m["enemy"][1], m["enemy"][0]))
    if "shots" in m and m["shots"][0] != m["shots"][1]:
        out.append("{} projectiles not {}".format(*m["shots"][::-1]))
    for i, j, x, y, wrong, n, its, mine in m.get("shot", []):
        if abs(i - j) > 1 or x > CLOSE or y > CLOSE or wrong > max(1, n * 0.1):
            out.append(f"projectile at {j} not {i}, off by {x}, {y}, {wrong} of {n} pictures")
        elif abs(its - mine) > 3 + its * 0.15:
            out.append(f"projectile seen for {mine} steps not {its}")
    if m["facing"][0] > max(1, m["facing"][1] * 0.08):
        out.append("looks the other way in {} of {}".format(*m["facing"]))
    a, b = m["damage"]
    if len(a) == len(b) and any(abs(x[0] - y[0]) > 2.5 for x, y in zip(a, b)):
        out.append(f"damage at {[d[0] for d in b]} not {[d[0] for d in a]}")
    a, b = m["sounds"]
    if basic:
        a = [s for s in a if s[1] not in THE_GAMES]
    left, lost = recordings(b, sounds), []
    a = recordings(a, sounds)
    for at, what, may in a:
        same = [s for s in left if abs(s[0] - at) <= 2 and (s[1] == what or s[2] & may)]
        if same:
            left.remove(min(same, key=lambda s: abs(s[0] - at)))
        else:
            lost.append((at, what))
    left = [s for s in left if not any(what == s[1] or s[2] & may for at, what, may in a if abs(at - s[0]) <= 1.5)]  # what hums hums once more
    lost = list(dict.fromkeys(lost))
    if lost or left:
        out.append("sounds: " + ", ".join([f"no {w} at {number(t)}" for t, w in lost] + [f"{w} at {number(t)} too many" for t, w, _ in left]))
    return out


def roped(args, name, move):
    folder = Path(args.packages) / name
    shots = json.loads((folder / "projectiles.json").read_text()) if (folder / "projectiles.json").exists() else {}
    made = folder / "moves" / f"{move}.json"
    return made.exists() and any(f'"projectile": "{n}"' in made.read_text() for n, s in shots.items() if "rope" in s)


def fighter_takes(args, name):
    known, theirs = sounds_of(args, name), reference(args, name)
    only = args.moves[name] if isinstance(args.moves, dict) else args.moves
    wanted = [t for t in theirs if not only or t.split("/")[0] in only]
    ours = play(args, name, wanted, theirs)
    strings = record.strings(name)
    return name, known, {t: chained(theirs[t], ours[t], strings[int(t[6:]) - 1]) if t.startswith("combo/") else measure(theirs[t], ours[t], shot_kinds(extra(name).get(t.split("/")[0], {})), known, roped(args, name, t.split("/")[0]), t.startswith(EVERYBODY)) for t in wanted}


def takes_of(args, names, workers=None):
    """{fighter: {take: measure}} and what the sounds of each play."""

    with ProcessPoolExecutor(workers or os.cpu_count()) as pool:
        done = list(pool.map(fighter_takes, [args] * len(names), names))
    return {name: takes for name, _, takes in done}, {name: known for name, known, _ in done}


def receipt(path, out, known, ordinary=False):
    """What everybody has, or the moves. One line for each take: when the move began after its command, first struck, first hurt and ended, there and here."""

    def pair(a, b):
        return "\t".join("-" if v is None else number(v) for v in (a, b))

    lines = ["fighter\tmove\tcase\tbegins\there\tstrikes\there\thurts\there\tends\there\tdiffers in"]
    for name, takes in sorted(out.items()):
        for take, m in takes.items():
            move, case = take.split("/")
            if take.startswith(EVERYBODY) != ordinary:
                continue
            said = faults(m, case, known[name], ordinary)
            if move == "combo":
                hits = [[h[0] for h in side] for side in m["hits"]]
                first = pair(*(h[0] if h else None for h in hits))
                lines.append("\t".join([name, move, ", ".join(m["string"]), "-\t-", first, first, pair(*(h[-1] if h else None for h in hits)), "; ".join(said) or "nothing"]))
                continue
            times = ["-\t-"] * 4
            if m["seen"] and m["began"]:
                first = [side[0] if side else None for side in m.get("strike", (None, None))]
                hurt = [side[0][0] if side else None for side in m["damage"]]
                times = [pair(*v) for v in (m.get("onset") if m.get("onset") and not ordinary else (None, None), first, hurt, m["length"])]
            lines.append("\t".join([name, move, case, *times, "; ".join(said) or "nothing"]))
    Path(path).write_text("\n".join(lines) + "\n")


def table(args):
    out, known = takes_of(args, [args.fighter] if args.fighter else list(record.numbers()))
    if args.json:
        Path(args.json).write_text(json.dumps(out, indent=1))
    if args.receipt:
        receipt(args.receipt, out, known)
    if args.ordinary:
        receipt(args.ordinary, out, known, True)
    good = every = 0
    for name, takes in out.items():
        for take, m in takes.items():
            if take.startswith(EVERYBODY) and not args.basics:
                continue
            said = faults(m, take.split("/")[1], known[name], take.startswith(EVERYBODY))
            every += 1
            good += not said
            if said:
                print(f"{name} {take}: " + "; ".join(said))
    print(f"{good} of {every} takes are close")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes")
    parser.add_argument("image")
    parser.add_argument("packages")
    parser.add_argument("work")
    parser.add_argument("fighter", nargs="?")
    parser.add_argument("moves", nargs="*")
    parser.add_argument("--table", action="store_true")
    parser.add_argument("--basics", action="store_true")
    parser.add_argument("--json")
    parser.add_argument("--receipt")
    parser.add_argument("--ordinary")
    args = parser.parse_args()
    if args.table or args.json or args.receipt or args.ordinary:
        return table(args)
    theirs = reference(args, args.fighter)
    wanted = [t for t in theirs if not args.moves or t in args.moves or t.split("/")[0] in args.moves]
    ours = play(args, args.fighter, wanted, theirs)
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
