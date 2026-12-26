"""Write moves from what the Trilogy did.

    drafter.py WORK REFERENCE CLEAN.z64 MKT.z64 FIGHTER [MOVE ...]           print the drafts
    drafter.py WORK REFERENCE CLEAN.z64 MKT.z64 FIGHTER [MOVE ...] --write   put them into the templates

WORK is the folder of record.py and REFERENCE a checkout of the MKMSZ-Randomizer, as for roster.py.

A draft is a list of motions: the pictures, speeds, strikes and sounds of the recorded move, tick by
tick. The take with an enemy far away gives the move itself. The ones with an enemy in reach give
what follows a hit or a blocked strike, if that is something else, and what happens to him. The same
takes give a projectile's way, pictures, colors and strike.

drafts.json says what a recording can't tell, for each fighter and move:
    by_hand       the template's move stays as it is
    program       the whole program, written by hand
    base          the take that the move is written from, instead of "far"
    put           [{"before" or "after": what a step does, "nth": 0, "steps": [...]}]
    change        [{"do": what a step does, "nth": 0, "set": {...}, "drop": [...]}]
    projectiles   the names of those that it throws, in order
    reaction      the name of what happens to the enemy
    meets         so near to an enemy he goes on as in the take that hit, and only that strikes
    climbs        how high he is when he reaches the enemy, whose distance sets how steep he flies
    either        {number of a sound: another that comes instead by chance}
    waits         he holds still until his projectile has hit, and goes on as in that take
    keep_projectiles, passes, misses
and for a fighter, under "shots", "art", "palettes" and "reactions", entries that are added to the files.
"""

import argparse
import contextlib
import io
import json
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import compare
import record

DRAFTS = Path(__file__).with_name("drafts.json")
CLOSE = 0.06            # places are written with two digits
REST = (0x303, 0x301)   # he stands
DAZED = 0x617
STRAYS = 4               # so many dots may a flight be off the straight way
STAYS = ("shot sound",)
MOST_REACTIONS, MOST_SOUNDS = 6, 27


def tidy(v, digits=3):
    v = round(v, digits)
    return int(v) if v == int(v) else v


def signs(v):
    return (v > 0) - (v < 0)


# ---- One take as ticks --------------------------------------------------------
class Rows(list):
    """The rows of a move, and in `whole` those of the take, in which the enemy may still be busy."""


def ticks(rows):
    """The rows of a move up to its end, with the way of each."""

    last = max((i for i, r in enumerate(rows) if r["act"] not in REST and not (r["act"] == 0 and r["pic"].startswith("stance"))), default=-1)
    if not rows:
        return []
    out, x, y = Rows(), rows[0]["x"] - rows[0]["step"][0], min(rows[0]["y"] - rows[0]["step"][1], 0.0)
    for r in rows[: last + 1]:
        low = max(r["y"], 0.0)  # a picture that is drawn lower than he stands
        out.append(r | {"y": min(r["y"], 0.0), "down": round(low) if low >= 1.5 else 0, "dx": r["x"] - x, "dy": min(r["y"], 0.0) - y, "cut": False})
        x, y = r["x"], min(r["y"], 0.0)
    out.whole = rows
    return out


def same(a, b):
    if abs(a["dx"]) > 40 and abs(b["dx"]) > 40:  # both to the same place beside the enemy
        return a["pic"] == b["pic"]
    return a["pic"] == b["pic"] and a["left"] == b["left"] and abs(a["dx"] - b["dx"]) < 0.3 and abs(a["dy"] - b["dy"]) < 0.3


def near(a, b):
    return a["pic"] == b["pic"] and a["left"] == b["left"] and abs(a["x"] - b["x"]) < 9 and abs(a["y"] - b["y"]) < 9


# ---- Speeds ---------------------------------------------------------------------
def even(rows):
    """Whether one speed brings him within a dot of all these places."""

    mean, off = sum(r["dx"] for r in rows) / len(rows), 0
    for r in rows:
        off += r["dx"] - mean
        if abs(off) > 1:
            return False
    return True


def runs(rows):
    """Pieces with one picture, one speed and one pull: first, last + 1, x, y, gravity, shift x, shift y."""

    out, i = [], 0
    while i < len(rows):
        r = rows[i]
        end = i + 1
        while end < len(rows) and all(rows[end][k] == r[k] for k in ("pic", "left", "down")) and not rows[end]["cut"]:
            end += 1
        while i < end:
            best = None
            for skip in (0, 1):  # with or without a jump of the picture in its first tick
                a = i + skip
                if a >= end:
                    break
                vx, vy = rows[a]["dx"], rows[a]["dy"]
                g = rows[a + 1]["dy"] - vy if a + 1 < end else 0
                if a + 2 < end and abs(rows[a + 2]["dy"] - rows[a + 1]["dy"] - g) > CLOSE:
                    g = 0
                n = a
                while n < end and abs(rows[n]["dx"] - vx) < (CLOSE if abs(vx) < 1 else 2) and abs(rows[n]["dy"] - (vy + g * (n - a))) < CLOSE and even(rows[a : n + 1]):
                    n += 1
                vx = sum(r["dx"] for r in rows[a:n]) / (n - a)
                if skip and n - a < 3:
                    continue
                if n - a >= 3 and g:  # the pull is small, so it is measured over the whole way
                    g = (rows[n - 1]["dy"] - rows[a]["dy"]) / (n - 1 - a)
                if best is None or n > best[1] + 1:
                    best = [i, n, vx, vy - g * skip, g, (rows[i]["dx"] - vx) * skip, (rows[i]["dy"] - vy + g) * skip]
            out.append(best)
            i = best[1]
    return out


def poses(rows, name_of, both, state):
    """Rows to poses. `state` holds what goes on: x, y, g, pic, down, left."""

    out = []
    for a, b, vx, vy, g, sx, sy in runs(rows):
        r, pose = rows[a], {}
        if (r["pic"], r["down"]) != (state["pic"], state["down"]):
            pose |= {"hidden": True} if r["pic"] == "nothing" else {"picture": r["pic"]}
            if r["down"]:
                pose["down"] = r["down"]
            state["pic"], state["down"] = r["pic"], r["down"]
        pose["ticks"] = b - a
        sign = -1 if r["left"] else 1
        if r["left"] != state["left"]:
            pose["turn"] = True
            state["left"] = r["left"]
        if abs(g) < 0.012 and abs(vy) < CLOSE:
            g = vy = 0
        if abs(vx - state["x"]) >= CLOSE:
            pose["x"] = tidy(vx * sign, 2)
            state["x"] = vx
        if abs(vy - state["y"]) >= 0.1 or not vy and not g and state["y"]:
            pose["y"] = tidy(vy, 2)
            state["y"] = vy
        if (b - a > 1 or state["g"] == 99) and abs(g - state["g"]) >= 0.02:
            pose["gravity"] = tidy(g)
            state["g"] = g
        if abs(sx) >= 0.3:
            pose["shift_x"] = tidy(sx * sign, 1)
        if abs(sy) >= 0.3:
            pose["shift_y"] = tidy(sy, 1)
        state["y"] += state["g"] * (b - a)
        said = list(dict.fromkeys(n for n in (name_of(e) for e in r["events"]) if n))
        if said:
            pose["sound"] = both(said)
        out.append(pose)
    return out


# ---- The enemy -------------------------------------------------------------------
def thinned(points, close=2.0):
    """Places between which a straight way is near enough."""

    if len(points) < 3:
        return points
    (t0, x0, y0), (t1, x1, y1) = points[0], points[-1]
    far, at = 0, 0
    for i, (t, x, y) in enumerate(points[1:-1], 1):
        k = (t - t0) / (t1 - t0)
        d = max(abs(x0 + (x1 - x0) * k - x), abs(y0 + (y1 - y0) * k - y))
        if d > far:
            far, at = d, i
    return [points[0], points[-1]] if far <= close else thinned(points[: at + 1], close)[:-1] + thinned(points[at:], close)


def taken(rows, at, end, alone=False):
    """What happened to the enemy between two ticks, as a reaction. Its speeds count away from him, and those of `led` ahead of him.
    The places of `led` count from him, or from where the enemy was if he is thrown about `alone`."""

    if end >= len(rows) and isinstance(rows, Rows):
        rows, end = rows.whole, len(rows.whole)
    foe = [r["foe"] for r in rows[at:end]]
    x0, y0 = rows[at - 1]["foe"][:2]
    away = -1 if x0 < rows[at - 1]["x"] - 1 else 1
    if y0 < -30:  # somebody who was jumping
        y0 = min(foe[-1][1], 0)
    rest = next((i for i, f in enumerate(foe) if i > 4 and f[2] in REST), len(foe))
    foe = foe[:rest]
    if len(foe) < 2:
        return None
    vx = [foe[0][0] - x0] + [b[0] - a[0] for a, b in zip(foe, foe[1:])]
    vy = [foe[0][1] - y0] + [b[1] - a[1] for a, b in zip(foe, foe[1:])]
    level = next((i for i, v in enumerate(vy[1:], 1) if abs(v) > 0.1), 0)
    if foe[0][1] < -30 and level > 8 and min(vx[1:level], key=abs) * away > 0.5:  # pushed on his level in the air, before he falls
        push = sorted(vx[1:level])[level // 2]
        g = max(vy[min(level + 3, len(vy) - 1)] - vy[min(level + 2, len(vy) - 1)], 0.1)
        return {"do": "stagger", "push": tidy(2 * push * away, 1), "steps": round(level / 2), "gravity": tidy(4 * g, 2)}
    up = [i for i, f in enumerate(foe) if f[1] < y0 - 4]
    if not up:
        moving = [i for i, v in enumerate(vx) if abs(v) > 0.3]
        dizzy = sum(f[2] == DAZED for f in foe)
        if dizzy > 20:
            return {"do": "dazed", "steps": round(dizzy / 2)}
        if len(moving) < max(3, len(foe) / 12):
            return {"do": "stand", "steps": max(1, round(len(foe) / 2))}
        pushes = [v for v in vx if abs(v) > 0.3]
        turns = next((i for i, v in enumerate(vx) if i > 6 and v * away < -0.3), 0)
        ends = next((i for i, v in enumerate(vx) if i > turns and abs(v) < 0.05), len(vx))
        pull = (vx[1] - vx[ends - 2]) * away / max(ends - 3, 1)
        if turns and ends - turns > 6 and all(abs(vx[1] * away - pull * (i - 1) - v * away) < 0.3 for i, v in enumerate(vx[1 : ends - 1], 1)):  # pushed off, and drawn to him then
            stop = abs(foe[-1][0] - rows[min(at + ends, len(rows) - 1)]["x"])
            return {"do": "dazed", "steps": round(len(foe) / 2), "push": tidy(2 * vx[1] * away, 1), "pull": tidy(4 * pull, 2), "stop": tidy(stop, 0)}
        if sum(a * b < 0 for a, b in zip(pushes, pushes[1:])) > 6 and abs(foe[-1][0] - x0) < 6:  # held and shaken
            places = [f[0] for f in foe]
            return {"do": "dazed", "steps": round(len(foe) / 2), "sway": tidy((max(places) - min(places)) / 2, 1)}
        sway = sum(1 for a, b in zip(vx, vx[1:]) if a * b < 0)
        if sway > 3:
            return {"do": "dazed", "steps": max(1, round(len(foe) / 2)), "sway": 3}
        near = sorted(vx[i] for i in moving)[len(moving) // 2]
        whole = sum(vx)
        jump = next((i for i, v in enumerate(vx[:4]) if v * away < -15 and near * away > 0), None)
        if jump is not None:  # the blow brings him near at first
            whole = foe[-1][0] - foe[jump][0]
            brought = {"at": tidy(abs(foe[jump][0] - rows[at + jump]["x"]), 0)}
            return {"do": "stagger", "push": tidy(2 * near * away, 1), "steps": max(1, min(99, round(abs(whole / near) / 2)))} | brought
        return {"do": "stagger", "push": tidy(2 * near * away, 1), "steps": max(1, min(99, round(abs(whole / near) / 2)))}
    # The last throw: from the ground back, as long as the pull is the same.
    down = up[-1]  # what follows the last contact with the ground
    if down < 4:
        return None
    g = vy[down] - vy[down - 1]
    if g < 0.05 and down > 8:
        g = vy[down - 3] - vy[down - 4]
    first = down
    while first > 1 and abs(vy[first] - vy[first - 1] - g) < 0.12:  # a shaking screen also moves x
        first -= 1
    g = (vy[down] - vy[first]) / (down - first) if down - first > 2 else g
    if g < 0.05 or down - first < 4:
        return None
    # Where bodies push each other his speed changes on the way: then he is led until it stays the same.
    pace = lambda n: sorted(vx[n + 1 : down] or [0])[max(down - n - 1, 1) // 2]
    strays = lambda n: max(abs(sum(vx[n + 1 : k + 1]) - pace(n) * (k - n)) for k in range(n, down))
    if strays(first) > STRAYS:
        first = next((n for n in range(first, down - 3) if strays(n) <= STRAYS), first)
    if first > 3:
        away = -1 if rows[min(at + first, len(rows) - 1)]["left"] else 1
    fly = {"x": tidy(2 * away * sorted(vx[first + 1 : down])[(down - first - 1) // 2], 1), "y": tidy(2 * vy[first] - 3 * g, 1), "gravity": tidy(4 * g, 2)}
    if first <= 3:
        return {"do": "knockback"} | fly
    alone = alone or rows[at - 1]["foe"][1] > -30 and next((i for i, r in enumerate(rows[at:]) if r["act"] in REST), len(rows)) < first - 4
    if alone:
        away = -1 if x0 < rows[at - 1]["x"] - 1 else 1
        fly["x"] = tidy(2 * away * sorted(vx[first + 1 : down])[(down - first - 1) // 2], 1)
    places, was = [], 0
    if alone:
        points = thinned([(i + 1, (foe[i][0] - x0) * away, min(foe[i][1] - y0, 0)) for i in range(first)])
    else:
        points = thinned([(i + 1, (foe[i][0] - rows[at + i]["x"]) * (-1 if rows[at + i]["left"] else 1), foe[i][1] - y0 - min(rows[at + i]["y"], 0)) for i in range(first)])
    for t, x, y in points:
        if t > was:
            places.append({"ticks": t - was, "x": tidy(x, 0), "y": tidy(y, 0)})
            was = t
    for p, (t, _, y) in zip(places, points[-len(places):]):
        p["pose"] = "fall" if foe[min(t, first) - 1][1] < y0 - 10 else "same"
    for i in range(1, len(places)):  # the same animation goes on
        if places[i]["pose"] == "fall" and places[i - 1]["pose"] in ("fall", "next"):
            places[i]["pose"] = "next"
    if alone:  # what he loses on the way
        for i, n in losses(rows):
            if at + 3 < i <= at + first + 3:
                t, k = 0, 0
                while k + 1 < len(places) and t + places[k]["ticks"] + at <= i:
                    t += places[k]["ticks"]
                    k += 1
                places[k]["damage"] = n
        fly["alone"] = True
    return {"do": "led", "places": [{k: v for k, v in p.items() if v not in ("same",)} for p in places]} | fly


# ---- A whole program ------------------------------------------------------------------
HEADS = 36  # how far below the top of a standing fighter a strike has to reach


def package_box(box, reach=compare.REACH):
    """A strike's box as a package says it. The Trilogy's enemies stand broader, so a blow has to reach a little farther here."""

    return [round(v / s) for v, s in zip(compare.reaching(box, reach), (compare.OWN_X, compare.OWN_Y, compare.OWN_X, compare.OWN_Y))]


def windows(rows):
    """Runs of ticks with one strike: [first, last + 1, strike]."""

    out = []
    for i, r in enumerate(rows):
        for e in r["events"]:
            if e[0] != "strike":
                continue
            if out and out[-1][2] == e and i - out[-1][1] <= 3 and not r["hurt"]:
                out[-1][1] = i + 1
            else:
                out.append([i, i + 1, e])
    return out


def steps_of(program):
    for s in program:
        yield s
        for v in s.values():
            if isinstance(v, list) and v and isinstance(v[0], dict) and "do" in v[0]:
                yield from steps_of(v)


def next_strike(rows, at):
    """The tick at which he is struck again, not only hurt."""

    struck = [i for i, r in enumerate(rows) if any(e[0].endswith("strike") for e in r["events"])]
    return next((i for i, _ in losses(rows) if i > at + 3 and any(i - 4 <= s <= i for s in struck)), None)


def losses(rows):
    """[tick, health that the enemy lost]"""

    return [(i, a["foe"][3] - b["foe"][3]) for i, (a, b) in enumerate(zip(rows, rows[1:]), 1) if b["foe"][3] < a["foe"][3]]


class Template:
    """The files of one fighter, with what the drafts add."""

    def __init__(self, args, name, own):
        sys.path[:0] = [str(record.FIGHTERS), str(Path(args.reference) / "src")]
        import roster
        from mkmszr.fighter_import import sound

        self.name, self.own, self.folder = name, own, record.FIGHTERS / name
        read = lambda n: json.loads((self.folder / n).read_text())
        self.made, self.sounds, self.art, self.shots, self.reactions = (read(f"{n}.json") for n in ("import", "sounds", "art", "projectiles", "reactions"))
        self.effects = read("effects.json")
        mkt = Path(args.mkt).read_bytes()
        self.bank, self.sound_of, self.text = sound.MktSoundBank(mkt), roster.Fighter.sound, roster.text

        class Pictures(roster.Fighter):
            def __init__(self, number, pictures):
                from mkmszr.fighter_import import body_build

                self.mkt, self.id, self.pictures, self.palettes = mkt, number, pictures, {}
                self.donor = body_build.Donor(mkt, number)

        self.pictures = Pictures(self.made["fighter"], self.made["art"])
        self.made["palettes"] |= own.get("palettes", {})
        for n, art in own.get("art", {}).items():  # pictures may be given by their places in the original
            for k in ("flight", "impact", "away"):
                for row in art.get(k, []):
                    if row[0].startswith("0x"):
                        word = int(row[0], 16)
                        row[0], _ = self.pictures.picture(word | (0x80000000 if word >= 0x10000 else 0), n)
        for k, into in (("art", self.art), ("shots", self.shots), ("reactions", self.reactions)):
            for n, v in own.get(k, {}).items():
                into[n] = joined(into.get(n, {}), v)
        self.used, self.new, self.events, self.notes = set(), {n: self.reactions[n] for n in own.get("reactions", {})}, {}, []
        self.frames = compare.names_of(name) | compare.names_of(name, True)
        self.frames = {n: at for at, n in self.frames.items()}
        for n, told in [*own.get("shots", {}).items(), *own.get("reactions", {}).items()]:
            self.numbered(told, n)
        for n in own.get("shots", {}):
            self.numbered(self.shots[n], n)

    def numbered(self, told, name):
        """Sounds may be given by their numbers in the original."""

        for k, v in told.items() if isinstance(told, dict) else enumerate(told) if isinstance(told, list) else ():
            if isinstance(k, str) and k.endswith("sound") and isinstance(v, int):
                told[k] = self.sound(v, name)
            else:
                self.numbered(v, name)

    def sound(self, event, move):
        """The name of a sound, which may be new."""

        if event in self.events:
            return self.events[event]
        other = self.own.get("either", {}).get(str(event))  # one of two, which only some takes show
        if other is not None:
            del self.own["either"][str(event)]
            both = [self.sound(event, move), self.sound(other, move)]
            name = f"{move}-shout"
            self.sounds[name] = {"any": both}
            self.events[event] = self.events[other] = name
            return name
        try:
            row, waves = self.sound_of(self.bank, move, event)
        except Exception:
            self.events[event] = None
            return None
        waves, played = list(waves.values()), {f"sounds/{n}.wav": w for n, w in self.made["sounds"].items()}
        name = next((n for n, s in self.sounds.items() if "any" not in s and [played.get(one.get("wave")) for one in s.get("layers", [s])] == waves), None)
        if name is None:
            n = move
            while n in self.sounds or n in self.made["sounds"]:
                stem, _, k = n.rpartition("-")
                n = f"{stem}-{int(k) + 1}" if k.isdigit() and stem else f"{n}-2"
            row, waves = self.sound_of(self.bank, n, event)
            if not waves:
                self.events[event] = None
                return None
            for one in row.get("layers", [row]):  # what is there already isn't brought twice
                file = one["wave"][len("sounds/") : -len(".wav")]
                there = next((k for k, w in played.items() if w == waves[file]), None)
                if there:
                    one["wave"] = there
                else:
                    self.made["sounds"][file] = waves[file]
            self.sounds[n] = row
            name = n
        self.events[event] = name
        return name

    def both(self, names):
        """One sound of all that begin in the same tick, for a pose starts one."""

        if len(names) < 2 or any("any" in self.sounds[n] for n in names):
            return names[0]
        name = "+".join(names)
        rows = [dict(one) for n in names for one in self.sounds[n].get("layers", [self.sounds[n]])][:4]
        for one in rows:
            if "length" in one:
                one["plays"] = [[0, one.pop("length")]]
        self.sounds[name] = {"layers": rows}
        return name

    def pose(self, pic, move):
        """The name of a picture of the body, which may be new."""

        if pic in self.made["sprites"] or pic == "nothing":
            return pic
        at = self.frames.get(pic) or int(pic, 16)
        name = next((n for n, v in self.made["sprites"].items() if v.get("frame") == hex(at)), None)
        if name is None:
            taken_by = [n for n in self.made["sprites"] if n.startswith(f"{move}-")]
            name = pic if pic in self.frames else f"{move}-{1 + max((int(n.rpartition('-')[2]) for n in taken_by if n.rpartition('-')[2].isdigit()), default=0)}"
            self.made["sprites"][name] = {"frame": hex(at)}
        return name

    def effect(self, move, seen, colors):
        """The name of an effect with these pictures, one for each step."""

        found = []
        for pic in seen:
            if all(c in "0123456789abcdef" for c in pic):
                if pic == "0":
                    return None
                word = int(pic, 16)
                pic, _ = self.pictures.picture(word | (0x80000000 if word >= 0x10000 else 0), f"{move}-fire")
            found.append(pic)
        for name, e in self.effects.items():
            if e["frames"] == found and e["steps"] == 1:
                return name
        name = f"{move}-fire"
        while name in self.effects:
            stem, _, k = name.rpartition("-")
            name = f"{stem}-{int(k) + 1}" if k.isdigit() else f"{name}-2"
        palette = next((n for n, v in self.made["palettes"].items() if v == {"from": hex(colors & 0xFFFFFF)}), name)
        self.made["palettes"][palette] = {"from": hex(colors & 0xFFFFFF)}
        self.effects[name] = {"palette": palette, "frames": found, "steps": 1, "reserve": 4}
        return name

    def reaction(self, made, move, old=None):
        """The name of a reaction like this one."""

        for name, r in self.new.items():
            if r == made or r["do"] == made["do"] == "stagger" and abs(r["push"] - made["push"]) < 0.5 and abs(r.get("steps", 0) - made["steps"]) < 3 and all(r.get(k) == made.get(k) for k in ("gravity", "at")):
                return name
        kept = {k: v for k, v in (self.reactions.get(old) or {}).items() if k == "blink" or k in ("spin", "sway") and self.reactions[old]["do"] == made["do"]}
        name = move
        while name in self.new:
            stem, _, k = name.rpartition("-")
            name = f"{stem}-{int(k) + 1}" if k.isdigit() and stem else f"{name}-2"
        self.new[name] = kept | made if made["do"] in ("stagger", "led", "dazed") else made
        return name


def joined(a, b):
    """A dictionary with the entries of another one, also further down."""

    return a | {k: joined(a[k], v) if isinstance(v, dict) and isinstance(a.get(k), dict) else v for k, v in b.items()}


def corrected(program, own):
    """A draft with the steps that drafts.json adds or changes."""

    for how in own.get("change", []):
        found = [s for s in (program if how.get("outer") else steps_of(program)) if s["do"] == how["do"]]
        step = found[how.get("nth", 0)]
        step.update(how.get("set", {}))
        if "last" in how:
            step["poses"][-1].update(how["last"])
        for k in how.get("drop", []):
            step.pop(k, None)
    for how in own.get("put", []):
        where, name = next((k, how[k]) for k in ("before", "after") if k in how)
        at = [i for i, s in enumerate(program) if s["do"] == name][how.get("nth", 0)]
        program[at + (where == "after") : at + (where == "after")] = how["steps"]
    return program


class Draft:
    def __init__(self, template, move, takes, own):
        self.t, self.name, self.takes, self.own, self.notes = template, move, takes, own, []
        self.shot = compare.shot_kinds(compare.extra(template.name).get(move, {}))
        self.move = json.loads((template.folder / "moves" / f"{move}.json").read_text())
        old = list(steps_of(self.move.get("program", [])))
        self.shots = own.get("projectiles") or [s["projectile"] for s in old if s["do"] == "throw"]
        self.old = next((s["strike"].get("reaction") for s in old if isinstance(s.get("strike"), dict)), None)
        self.strikes = [s["strike"] for s in old if isinstance(s.get("strike"), dict)]
        self.used = 0

    def named(self, e):
        if e[0] != "sound" and not (e[0] == "its sound" and not self.shots):
            return None
        return self.t.sound(e[1], self.name)

    def ticks(self, case):
        rows = ticks(self.takes[case]) if self.takes.get(case) else []
        lost = {i for i, _ in losses(rows)}
        for i, r in enumerate(rows):
            r["hurt"] = i in lost
            r["pic"] = self.t.pose(r["pic"], self.name)
        return rows

    # ---- Strikes ---------------------------------------------------------------
    def strike(self, e, rows=None, at=None, end=None):
        """A strike as recorded, with what it did in the take where it hit."""

        damage, said = e[2], None
        if rows is not None:
            damage = 0 if self.takes_him or self.holds else max(damage, next((n for i, n in losses(rows) if at - 1 <= i <= at + 3), 0))
            made = taken(rows, at, end or len(rows))
            if made:
                said = self.t.reaction(made, self.name, self.old)
        chip = losses(self.ticks("guard"))
        chip = chip[min(self.blows, len(chip) - 1)][1] if chip else 0 if self.takes.get("guard") else e[3]
        self.blows += 1
        if e[4] in (4, 8) and not self.holds:
            said = {4: "sweep", 8: "uppercut"}[e[4]]
        said = self.own.get("reaction", said)
        if said is None:
            self.notes.append(f"no way of the enemy after reaction {e[4]}")
            said = self.old if self.old in self.t.reactions else "hit"
            if said in self.t.reactions:
                self.t.new.setdefault(said, self.t.reactions[said])
        return {"box": package_box(e[1], self.own.get("reach", {}).get("strike", compare.REACH)), "damage": min(damage, 250), "reaction": said} | ({"unblockable": True} if self.grab or self.takes_him else {"blocked_damage": min(chip, 250)} if chip else {})

    def list(self, rows, state, hit=None, blocked=None, reached=None):
        """Motions for these rows, a new one for each strike, projectile and place in the air."""

        cuts, thrown, moved, quakes, seen = {0}, [], {}, {}, set()
        for i, r in enumerate(rows):
            for s in r["shots"]:
                if self.shot(s[3]) and s[3] not in seen:
                    thrown.append(i)
            now = [s[3] for s in r["shots"] if self.shot(s[3])]
            before = [s[3] for s in rows[i - 1]["shots"] if self.shot(s[3])] if i else []
            if i and len(now) > len(before) and i not in thrown:
                thrown.append(i)
            seen |= set(now)
            if abs(r["dx"]) > 40:
                moved[i] = r
            for e in r["events"]:
                if e[0] == "shake":
                    quakes[i] = e
            if any(self.named(e) for e in r["events"]):
                r["cut"] = True
        if reached is not None:  # a throw waits for the next whole step
            thrown = [i - i % 2 for i in thrown]
        shade, trail = self.shadow(rows) if reached is not None else (None, None)
        fires = self.bursts(rows) if reached is not None else {}
        cuts |= set(thrown) | set(moved) | set(quakes) | {shade or 0} | set(fires)
        for i in range(1, len(rows)):  # he comes down, and the floor stops him
            if rows[i]["y"] > -1.2 > rows[i - 1]["y"] and rows[i]["dy"] > 0.5 or rows[i]["y"] >= 0 > rows[i - 1]["y"] and rows[i]["dy"] > 0.3 and i not in cuts and i - 1 not in cuts:
                rows[i]["dy"] += 3
                rows[i]["cut"] = True
                cuts.add(i + 1)
        found = windows(rows)
        lost = [(i, n) for i, n in losses(rows)]
        for k in range(len(found) - 1, -1, -1):  # what is left of a blow that has hit
            w, met = found[k], [i for i, _ in lost]
            if any(w[0] < i <= w[1] + 2 for i in met):
                continue
            if k and not hit and found[k - 1][2] == w[2] and any(w[0] - 4 <= i <= w[0] for i in met):
                found[k - 1][1] = w[1]
                del found[k]
            elif not k and w[0] <= 4 and hit is None and reached is None:
                del found[k]
        for k, w in enumerate(found):
            cuts.add(max((o[1] for o in found[:k]), default=0))
            hits = [i for i, _ in lost if w[0] <= i <= w[1] + 2]
            if hits and k + 1 < len(found):
                w[1] = min(w[1], max(hits[0], w[0] + 1))
            elif hits and w[1] <= hits[0] + 1:
                w[1] = hits[0] + 3  # our steps are longer, and may touch him a little later
        if reached is not None and found and not self.holds and not self.takes_him and lost and not any(w[0] <= lost[0][0] <= w[1] + 4 for w in found) and lost[0][0] > found[-1][1] and rows[lost[0][0] - 2]["foe"][2] in REST:
            found[-1][:2] = [lost[0][0] - 1, lost[0][0] + 1]  # he falls on him, who is hurt when he arrives
        for w in found:  # he may turn with the blow, which has to land where he looked
            for r in rows[w[0] + 1 : w[0] + 3]:
                r["left"] = rows[w[0]]["left"]
        shocks = lost[:1] if reached is not None and not found and not self.shots else []  # the ground shakes, and hurts who stands on it
        cuts |= {i for i, _ in shocks}
        hurts = [(i, n) for i, n in lost if not any(w[0] <= i <= w[1] + 4 for w in found)] if (reached is None or self.takes_him or self.holds) and not hit else []
        cuts |= {i for i, _ in hurts}
        whole = getattr(rows, "whole", [])
        late = [n for i, n in losses(whole) if len(rows) - 1 <= i <= len(rows) + 2 and i not in dict(lost)] if self.holds and not hit else []
        for i in cuts:
            if i < len(rows):
                rows[i]["cut"] = True
        out, order = [], sorted(c for c in cuts if c < len(rows)) + [len(rows)]
        for a, b in zip(order, order[1:]):
            if a in moved:
                foe = moved[a]["foe"]
                beyond = 1 if foe[0] > moved[a]["x"] - moved[a]["dx"] else -1
                looked, off = rows[a - 1]["left"] if a else 0, round((moved[a]["x"] - foe[0]) * beyond)
                stays = looked == moved[a]["left"]
                if stays and 0 <= off < 6:
                    off = -6  # Mythologies' blows reach only somebody ahead
                out.append({"do": "behind", "distance": off or 1} | ({"height": round(-moved[a]["y"])} if moved[a]["y"] < -2 else {})
                           | ({"turns": False} if stays and off > 0 else {}))
                rows[a]["dx"], rows[a]["dy"] = (rows[a + 1]["dx"], rows[a + 1]["dy"]) if a + 1 < len(rows) else (0, 0)
                state["left"] = rows[a]["left"]
            if a in fires:
                out.append(fires[a])
            if trail and a == shade:
                out.append(trail)
            for _ in range(thrown.count(a)):
                if self.shots:
                    out.append({"do": "throw", "projectile": self.shots[min(self.used, len(self.shots) - 1)]})
                self.used += 1
            if a in quakes:
                out.append({"do": "quake", "y": min(abs(quakes[a][1]), 12), "count": min(quakes[a][2], 30) if len(quakes[a]) > 2 else 6, "steps": 1})
            for i, n in shocks:
                if i == a:
                    near = self.ticks("hit")  # far away he slides only to the edge of the screen
                    at = next((k for k, _ in losses(near)), None)
                    made = self.strike(("strike", (440, 66, 440, 56), n, n, 0), *((rows, a, len(rows)) if at is None else (near, at, len(near))))
                    out.append({"do": "strike", "strike": made | {"unblockable": True}, "steps": 1})
            for i, n in hurts:
                if i == a:
                    out.append({"do": "hurt", "damage": n})
            step = {"do": "motion", "poses": poses(rows[a:b], self.named, self.t.both, state)}
            for k, (f, t, e) in enumerate(found):
                if a <= f < b:
                    at = next((i for i, _ in lost if f <= i <= t + 2), None)
                    if hit is not None or reached is not None:
                        made = self.strike(e, *(reached or ()))
                    else:
                        made = self.strike(e, rows, at, next_strike(rows, at)) if at else None
                    if made:
                        step |= {"strike": made} | ({"strike_from": f - a} if f > a else {}) | {"strike_ticks": t - f}
                        if rows[f]["left"] != rows[0]["left"] and all(abs(r["x"]) < 20 for r in rows[: f + 1]):  # he spins
                            step["strikes_behind"] = True
                        if hit:
                            step["hit"] = hit
                        if blocked:
                            step["blocked"] = blocked
            if (self.rope or self.waits) and self.used and hit:
                bare = lambda steps: [s for s in steps if self.rope or s["do"] != "effect"]
                step |= {"until": "projectile", "hit": bare(hit), "blocked": bare(blocked or [{"do": "end"}])}
            if self.own.get("meets") and hit and not a:
                step["meets"] = self.own["meets"]
            aim = self.aimed(rows, a, b) if reached else None
            if aim is not None:
                step["aim"] = aim
            ys = [r["y"] for r in rows[a:b]]
            if reached and self.near and a <= self.met and (a or b >= self.met - 1) and max(abs(r["dx"]) for r in rows[a:b]) > 1 and "aim" not in step:
                step["keeps"] = self.near
            if reached is not None and not a and self.own.get("climbs"):
                step["climbs"] = self.own["climbs"]
            if min(ys) < -1 and (ys[-1] > -1 or b == len(rows)):
                step["lands"] = True
                state |= {"x": 0, "y": 0, "g": 0}
            foe = [r["foe"][0] - r["x"] for r in rows[a:b]]
            if foe and foe[0] * foe[-1] < 0 and max(abs(r["dx"]) for r in rows[a:b]) < 40 or self.own.get("passes"):
                step["passes"] = True
            out.append(step)
        return out + [{"do": "hurt", "damage": n} for n in late]

    def aimed(self, rows, a, b):
        """How far from the enemy a motion ends if its way depends on where he stands."""

        peer = self.ticks("hit")
        if any(abs(r["x"] - q["x"]) > 40 for q, r in zip(rows, rows[1 : a + 1])):
            return None  # he has appeared beside the enemy
        if b > len(peer) or a and abs(rows[a - 1]["x"] - peer[a - 1]["x"]) > 6 or b > self.met + 2:
            return None
        far, near = (r[b - 1]["x"] - r[b - 1]["foe"][0] for r in (rows, peer))
        if abs(rows[b - 1]["x"] - peer[b - 1]["x"]) < 15 or abs(far - near) > 10:
            return None
        return round(near)

    def after(self, base, case):
        """The take of a strike that reached him: its rows, the tick, and whether his own way changes."""

        rows = self.ticks(case)
        hurt = next((i for i, r in enumerate(rows) if i and r["foe"][2] != rows[0]["foe"][2]), None)
        lost = losses(rows)
        if lost and (hurt is None or lost[0][0] < hurt):
            hurt = lost[0][0]
        if lost and (case == "guard" or "foe_when_hit" in self.own):  # he may let go of his guard and turn before
            hurt = lost[0][0]
        if case == "guard" and not lost and rows:  # nothing but his own way tells when it was blocked
            both = min(len(rows), len(base))
            other = next((i for i in range(1, both) if not near(rows[i], base[i]) or rows[i]["act"] != base[i]["act"]), both if len(rows) != len(base) else None)
            hurt = other if other is not None and any(e[0] == "strike" for r in rows for e in r["events"]) else hurt
        if case == "guard" and hurt is not None and not lost:  # the sound of a guard
            struck = next((i for i, r in enumerate(rows) if any(e[0] == "strike" for e in r["events"])), None)
            said = next((i for i, r in enumerate(rows) if struck is not None and i >= struck and any(e[0] == "his sound" for e in r["events"])), None)
            hurt = min(hurt, said) if said is not None else hurt
        burst = lambda r: any(self.shot(s[3]) or s[3] in self.BURSTS for s in r["shots"])
        touch = next((i for i, (a, b) in enumerate(zip(rows, base)) if burst(a) and not burst(b)), None)
        if touch is not None and not any(burst(r) for r in base[:touch]) and (hurt is None or touch < hurt):
            hurt = touch  # a projectile that hasn't left his hand yet
        if hurt is None:
            if rows and not self.own.get("misses"):
                self.notes.append(f"{case}: no reaction")
            return None, None, False
        both = min(len(rows), len(base))
        apart = next((i for i in range(both) if not same(rows[i], base[i])), None if abs(len(rows) - len(base)) < 4 else both)
        if apart is not None and all(near(a, b) for a, b in zip(rows, base)) and abs(len(rows) - len(base)) < 4:
            apart = None  # the enemy's body only stood in his way a little
        if apart is not None and apart < hurt - 1:
            gap = abs(rows[0]["foe"][0] - rows[hurt]["x"])  # their bodies met
            if case == "hit" and all(r["x"] <= b["x"] + 1 and r["dx"] > -4 for r, b in zip(rows[1:hurt], base[1:hurt])) and base[min(hurt, len(base) - 1)]["x"] - rows[hurt]["x"] > 5:
                self.near = max(28, round(gap))
            self.notes.append(f"{case}: another way from tick {apart}, before the hit at {hurt}")
        return rows, hurt, apart is not None

    def pull(self, rows, at):
        """How long the enemy hangs on the rope before he is pulled, and how long he is dazed: into the art and the reaction."""

        ways = [b["foe"][0] - a["foe"][0] for a, b in zip(rows.whole, rows.whole[1:])]
        begins = next((i for i, w in enumerate(ways[at:], at + 1) if w < -2), None)
        shot = self.t.shots[self.shots[0]]
        name = shot["strike"]["reaction"]
        said = self.t.new.setdefault(name, self.t.reactions[name])
        if begins is None:
            return
        tension = self.t.art[shot["art"]]["tension"]
        del tension[1:]
        tension[0][1] = round((begins - at) / 2)
        shot["rope"]["waits"] = False
        if any(e[0] == "sound" for r in rows[at + 1 :] for e in r["events"]):  # his own reel is in his program
            said.pop("sound", None)
            said.pop("sound_after", None)
        # Its place is the head here, and the end at his hand there.
        i, begun = next((i, s) for i, r in enumerate(rows) for s in r["shots"] if self.shot(s[3]))
        box = next(e[1] for r in rows[i:] for e in r["events"] if e[0] == "its strike")
        off = (begun[0] - rows[i]["x"] - shot["at"][0] - shot["speed"], begun[1] - shot["at"][1])
        shot["strike"]["box"] = package_box((round(box[0] + off[0]), round(box[1] + off[1]), *box[2:]))
        ends = next((i for i, w in enumerate(ways) if i > begins and abs(w) < 1), begins)
        rests = next((i for i, r in enumerate(rows.whole) if i > ends and r["foe"][2] in REST), len(rows.whole))
        said["daze"] = round((rests - ends) / 2)

    def program(self):
        # Somebody with a rope waits for what it does: his take without anybody goes on until it meets one.
        self.rope = any("rope" in self.t.shots.get(s, {}) for s in self.shots)
        base = self.ticks(self.own.get("base", "miss" if self.rope else "far")) or self.ticks("hit")
        self.waits = bool(self.own.get("waits"))  # he holds his hand out until it has hit
        self.takes_him = "grab" in self.move
        self.holds = not self.takes_him and any(r["act"] == 0x504 for r in base)
        if base and self.takes_him:  # he has him from the first tick on
            base[0]["events"].insert(0, ("strike", (90, -60, 90, 220), 0, 0, 0))
            self.own = self.own | {"base": "hit"}
            self.move["grab"] = {k: v for k, v in self.move["grab"].items() if k in ("reach_x", "reach_y", "height", "enemy_height")}
        if not base:
            return None
        state = lambda left, new=False: {"pic": None, "down": 0, "x": 0 if new else 99, "y": 0 if new else 99, "g": 0 if new else 99, "left": left}
        ends, reached = {}, None
        self.grab, self.blows, self.near = False, 0, 0
        for case in ("hit", "guard"):
            if case == self.own.get("base"):
                rows, at, _ = (base, 1, None) if self.takes_him else self.after(base, case)
                if rows:
                    reached, self.met = (rows, at, next_strike(rows, at)), at
                continue
            rows, at, other = self.after(base, "far" if self.rope and case == "hit" else case)
            if rows is None or not windows(base) and self.shots and not self.rope and not self.waits:
                continue
            flown = any(self.shot(s[3]) for r in rows[:at] for s in r["shots"])
            if self.waits and flown:
                ends[case] = [s for s in self.list(rows[at + 1 :], state(rows[at]["left"])) if s["do"] != "throw"] + [{"do": "end"}]
                self.used = 0
                continue
            if self.rope:
                if case == "hit":
                    self.pull(rows, at)
                    self.met = at
                ends[case] = [s for s in self.list(rows[at + 2 :], state(rows[at - 1]["left"])) if s["do"] != "throw"] + [{"do": "end"}]
                if case == "hit":  # the last picture stays until the enemy is there
                    last = [s for s in ends[case] if s["do"] == "motion"][-1]
                    pose = last["poses"].pop()
                    ends[case].insert(-1, {"do": "motion", "poses": [pose | {"ticks": 90}], "until": "rope"})
                    if not last["poses"]:
                        ends[case].remove(last)
                self.used = 0
                continue
            if case == "guard" and reached and [n for _, n in losses(rows)] == [n for _, n in losses(reached[0])] != []:
                self.grab = True  # a guard doesn't help him
                continue
            if case == "hit" and self.own.get("meets"):
                at = next(i for i, r in enumerate(rows) if abs(r["foe"][0] - r["x"]) <= self.own["meets"]) + 1
                self.met, other = at, True
            elif case == "hit":
                reached, self.met = (rows, at, next_strike(rows, at)), at
            if other:
                self.used = 0
                played = {e[1] for r in base[max(at - 2, 0) : at + 2] for e in r["events"] if e[0] == "sound"}
                rest = [r | {"events": [e for e in r["events"] if i > 1 or e[0] != "sound" or e[1] not in played]} for i, r in enumerate(rows[at:])]
                if rest:
                    seen = [] if flown else self.touched(rows, at)
                    shown = base[min(at | 1, len(base) - 1)]["left"]
                    ends[case] = seen + [s for s in self.list(rest, state(shown)) if not seen or s["do"] != "throw"] + [{"do": "end"}]
        self.used = 0
        if self.shots:
            self.projectiles()
            self.used = 0
        body = self.list(base, state(0, True), ends.get("hit"), ends.get("guard"), reached or ())
        if ends and not any("strike" in s for s in body):
            self.notes.append("no strike in the base take")
        head = [s for s in self.move.get("program", []) if s["do"] in ("begin", "cooldown")] or [{"do": "begin"}]
        return head + body + [{"do": "end"}]

    SHADOW = 0x104

    def shadow(self, rows):
        """What trails behind him in another color, a picture that catches up with him now and then: its first tick, and the step."""

        track = [(i, *s) for i, r in enumerate(getattr(rows, "whole", rows)) for s in r["shots"] if s[3] == self.SHADOW]
        if not track:
            return None, None
        name = next((s["art"] for s in steps_of(self.move.get("program", [])) if s["do"] == "afterimage"), f"{self.name}-shadow")
        drawn = self.art_rows(name, seen_of(track[::2]), "flight")
        if not drawn:
            return None, None
        self.t.art[name] = {"palette": name, "flight": drawn}
        self.t.used.add(name)
        self.colors(name, track[0][5])
        first, moves = track[0][0], [b[0] for a, b in zip(track, track[1:]) if a[1:3] != b[1:3]]
        step = {"do": "afterimage", "art": name, "steps": round(len(track) / 2)}
        if moves:
            step |= {"every": max(1, round((moves[0] - first) / 2)), "follows": round((moves[-1] - first) / 2)}
        return first, step

    def touched(self, rows, at):
        """What a blow leaves at its place where a projectile of the move would have burst: a step, or none."""

        whole = rows.whole
        first = next((i for i in range(at - 1, min(at + 4, len(whole))) if any(self.shot(s[3]) or s[3] in self.BURSTS for s in whole[i]["shots"])), None)
        if first is None:
            return []
        track = [(first, *next(s for s in whole[first]["shots"] if self.shot(s[3]) or s[3] in self.BURSTS))]
        for i in range(first + 1, len(whole)):
            s = next((s for s in whole[i]["shots"] if s[3] == track[0][4] and abs(s[0] - track[-1][1]) < 9 and abs(s[1] - track[-1][2]) < 9), None)
            if not s:
                break
            track.append((i, *s))
        for r in whole:  # it is in the effect
            r["shots"] = [s for s in r["shots"] if not self.shot(s[3])]
        made = self.t.effect(self.name, [r[3] for r in track[::2]], track[0][5])
        x, y = (track[0][1] - whole[first]["x"]) * (-1 if whole[first]["left"] else 1), track[0][2] - whole[first]["y"]
        return [{"do": "effect", "effect": made, "x": tidy(x, 0), "y": tidy(y, 0)}] if made else []

    BURSTS = (0x10B, 0x10D)

    def bursts(self, rows):
        """Fire and explosions at his own place, which come from no projectile: {tick: step}"""

        out, open_, near = {}, [], lambda a, b: abs(a[0] - b[0]) < 60 and abs(a[1] - b[1]) < 60
        whole = getattr(rows, "whole", rows)
        for i, r in enumerate(whole):
            before = [s for s in whole[i - 1]["shots"] if self.shot(s[3]) or s[3] in self.BURSTS] if i else []
            for s in r["shots"]:
                if s[3] not in self.BURSTS:
                    continue
                t = next((t for t in open_ if t[-1][0] == i - 1 and near(t[-1][1:], s)), None)
                if t:
                    t.append((i, *s))
                elif not any(near(b, s) for b in before) and i < len(rows) and abs(s[0] - r["x"]) < 15:
                    open_.append([(i, *s)])
        for t in open_:
            seen = [r[3] for r in t[::2]]
            made = self.t.effect(self.name, seen, t[0][5])
            if made and len(t) > 6:
                out[t[0][0]] = {"do": "effect", "effect": made, "y": tidy(t[0][2] - rows[t[0][0]]["y"], 0)}
        return out

    # ---- Projectiles --------------------------------------------------------------
    def tracks(self, case):
        """The projectiles of a take: [first tick, rows of (tick, x, y, picture, kind, colors)]"""

        out = []
        for i, r in enumerate(self.takes.get(case) or []):
            left = list(r["shots"])
            for t in out:  # in its first tick it may still lie at him with a picture that isn't its own
                (n, x, y, pic, *_), known = t["rows"][0], self.t.made["art"]
                if len(t["rows"]) > 1 or n != i - 1 or pic in known:
                    continue
                s = min((s for s in left if s[3] == t["kind"]), key=lambda s: abs(s[0] - x) + abs(s[1] - y), default=None)
                if s and abs(s[0] - x) + abs(s[1] - y) > 45:
                    left.remove(s)
                    t["rows"] = [(i, *s)]
            for t in out:
                if t["rows"][-1][0] != i - 1:
                    continue
                if t["rows"][-1][4] == 0x10B:
                    near = [s for s in left if s[3] == 0x10B and abs(s[0] - t["rows"][-1][1]) + abs(s[1] - t["rows"][-1][2]) < 8 and compare.strange(t["rows"][-1][3], s[2]) < 2]
                else:
                    turns = lambda s: s[3] == t["kind"] and bool(s[5]) != bool(t["rows"][-1][6]) and abs(s[0] - t["rows"][-1][1]) < 150  # a picture turns about its own middle
                    near = [s for s in left if turns(s) or (abs(s[0] - t["rows"][-1][1]) < 45 and abs(s[1] - t["rows"][-1][2]) < 45 and s[3] == t["rows"][-1][4]
                        or s[3] in (t["kind"], 0x103, 0x10B) and (r["foe"][3] < self.takes[case][i - 1]["foe"][3] or self.takes[case][i - 1]["foe"][3] < self.takes[case][i - 2]["foe"][3] or s[3] == 0x10B))]
                if near:
                    s = min(near, key=lambda s: abs(s[0] - t["rows"][-1][1]) + abs(s[1] - t["rows"][-1][2]) + compare.strange(t["rows"][-1][3], s[2]))
                    left.remove(s)
                    t["rows"].append((i, *s))
            out += [{"kind": s[3], "rows": [(i, *s)]} for s in left if self.shot(s[3])]
        way = lambda a, b: abs(a[1] - b[1]) + abs(a[2] - b[2])
        for t in out:
            r = t["rows"]
            if len(r) > 2 and r[0][3] not in self.t.made["art"] and abs(way(r[0], r[1]) - way(r[1], r[2])) > 4:
                del r[0]
        return [t for t in out if len(t["rows"]) > 1] or out

    def projectiles(self):
        for n, name in enumerate(dict.fromkeys(self.shots)):
            shot = self.t.shots[name]
            if self.own.get("keep_projectiles") or any(k in shot for k in ("rope", "homing", "wrap")):
                continue
            far, hit = self.tracks("far"), self.tracks("hit")
            n = self.shots.index(name)
            if n >= len(far):
                self.notes.append(f"{name}: not in the far take")
                continue
            if "blast" in shot and shot.get("floor") == "bounce":
                self.bomb(name, shot, far[n]["rows"], hit[n]["rows"] if n < len(hit) else [])
                continue
            self.projectile(name, shot, far[n]["rows"], hit[n]["rows"] if n < len(hit) else None)

    BLAST = 0x114

    def bomb(self, name, shot, far, hit):
        """A shell that hurts nobody on its way, lies where it stops rolling, and bursts after its time."""

        rows, begins = self.takes["far"], far[0][0]
        case, struck = next(((c, w) for c in ("hit", "far") for w in [losses(self.takes[c])] if w), (None, None))
        bursts = lambda rows: next((i for i, r in enumerate(rows) for s in r["shots"] if s[3] == self.BLAST), None)
        end = bursts(rows)
        if case is None or end is None:
            self.notes.append(f"{name}: no blast")
            return
        first = 2 * (begins // 2) + 1
        flight = [r for r in far if r[4] == far[0][4] and r[0] < end]
        steps = [self.place(flight, t) for t in range(first - 2, first + 14, 2)]
        vx, vy = [b[0] - a[0] for a, b in zip(steps, steps[1:])], [b[1] - a[1] for a, b in zip(steps, steps[1:])]
        g = (vy[-1] - vy[1]) / (len(vy) - 2)
        new = {k: v for k, v in shot.items() if k not in ("speeds", "speed", "impact", "sound", "floor_sound", "floor_sound_2")}
        new |= {"at": [tidy(steps[0][0] - rows[begins]["x"], 1), tidy(steps[0][1] - rows[begins]["y"], 1)], "speed": tidy(vx[1], 1), "y": tidy(vy[1] - 2 * g, 1), "gravity": tidy(g, 2)}
        new["bounce"], new["rolls"], new["life"] = 39, 48, (end - first) // 2 + 1
        new["strike_from"] = new["life"] + 1
        new["speed_for"] = round(abs(rows[begins]["foe"][0] - rows[begins]["x"]))
        lies = flight[-1][2]
        new["foot"] = tidy(125 - lies, 0)
        source, at = self.takes[case], struck[0][0]
        e = next(e for r in rows + source for e in r["events"] if e[0] == "its strike")
        made, blocked = taken(source, at, len(source)), losses(self.takes["guard"])
        burst = [(i, *s) for i, r in enumerate(source) for s in r["shots"] if s[3] == self.BLAST]
        x, y, width, height = e[1]
        wide = (x + compare.REACH, y, width + 2 * compare.REACH, height)  # it has no front and back
        blast = {"box": package_box(wide), "damage": struck[0][1], "blocked_damage": blocked[0][1] if blocked else struck[0][1], "reaction": self.t.reaction(made, "blast", "blast")}
        new["strike"], new["blast"] = blast, blast
        said = [e[1] for r in source[max(bursts(source) - 2, 0) : bursts(source) + 3] for e in r["events"] if e[0] == "its sound"]
        new["impact"] = {"y": tidy(burst[0][2] - lies, 0)}
        if said and self.t.sound(said[0], name):
            new["impact"]["sound"] = self.t.sound(said[0], name)
        rolls = [e[1] for r in rows[begins : end - 4] for e in r["events"] if e[0] == "its sound"]
        rolls = [n for n in (self.t.sound(e, name) for e in rolls[:2]) if n]
        new |= dict(zip(("floor_sound", "floor_sound_2"), rolls))
        self.drawn(name, shot["art"], flight, first, burst)
        self.t.shots[name] = new

    def art_rows(self, name, seen, key):
        """[picture, ticks] to rows of an art, with pictures that may be new."""

        out = []
        for pic, steps, _ in seen:
            if all(c in "0123456789abcdef" for c in pic) and pic != "0":
                word = int(pic, 16)
                pic, _ = self.t.pictures.picture(word | (0x80000000 if word >= 0x10000 else 0), name if key == "flight" else f"{name}-hit")
            elif pic not in self.t.made["art"] and pic in self.t.made["sprites"]:  # his own body
                at = self.t.made["sprites"][pic].get("frame")
                pic = next((n for n, v in self.t.made["art"].items() if v == {"frame": at}), f"{name}-{pic}")
                self.t.made["art"][pic] = {"frame": at}
            elif pic not in self.t.made["art"]:
                self.notes.append(f"{name}: picture {pic} is not among the art")
                return None
            out.append([pic, steps])
        return out

    @staticmethod
    def place(track, tick):
        """Where it is at a tick, also a little before and after what was seen."""

        rows = {r[0]: r for r in track}
        if tick in rows:
            return rows[tick][1], rows[tick][2]
        a, b = (track[0], track[min(1, len(track) - 1)]) if tick < track[0][0] else (track[-1], track[-min(2, len(track))])
        n = max(abs(b[0] - a[0]), 1)
        way = ((b[1] - a[1]) / n, (b[2] - a[2]) / n) if tick < track[0][0] else ((a[1] - b[1]) / n, (a[2] - b[2]) / n)
        return a[1] + way[0] * (tick - a[0]), a[2] + way[1] * (tick - a[0])

    def contact(self, case, track):
        """A track cut where it met the enemy: what comes before and after, and how it goes on."""

        rows = self.takes[case]
        free = rows[track[0][0]]["foe"][2] in REST + (0x700, 0x701)  # an earlier one may still move him
        met = next((i for i, *_ in track if rows[i]["foe"][3] < rows[max(i - 1, 0)]["foe"][3] or free and rows[i]["foe"][2] not in REST + (0x700, 0x701)), None)
        other = next((r[0] for r in track if r[4] != track[0][4]), None)  # it has become something else
        said = next((i for i, *_ in track if case == "guard" and any(e[0] == "his sound" for e in rows[i]["events"])), None)
        met = min((n for n in (met, other, said) if n is not None), default=None)
        if met is None:
            return track, [], None
        before, after = [r for r in track if r[0] < met], [r for r in track if r[0] >= met]
        # The blow counts a tick before anything of it shows.
        if before and len(after) > 1:
            x, y = self.place(before, after[0][0])
            if abs(after[0][1] - x) < 2 and abs(after[0][2] - y) < 2 and after[0][3] == before[-1][3]:
                before.append(after.pop(0))
        return before, after, rows[after[0][0]]["foe"] if after else None

    def projectile(self, name, shot, far, hit):
        begins = far[0][0]
        him = self.takes["far"][begins]
        flight, after, _ = self.contact("far", far)
        if len(flight) < 2:
            self.notes.append(f"{name}: too short a flight")
            return
        new, first = dict(shot), 2 * (begins // 2) + 1  # the tick that our first step shows
        steps = [self.place(flight, t) for t in range(first - 2, max(flight[-1][0], first) + 1, 2)]  # the first is where it would come from
        vx, vy = [b[0] - a[0] for a, b in zip(steps, steps[1:])], [b[1] - a[1] for a, b in zip(steps, steps[1:])]
        if shot.get("from", "him") == "him":
            new["at"] = [tidy(steps[0][0] - him["x"], 1), tidy(steps[0][1] - him["y"], 1)]
        else:
            new["at"] = [tidy(steps[0][0] - him["foe"][0], 1), tidy(steps[0][1] - (json.loads((self.t.folder / "character.json").read_text()).get("ground", 119) - 119), 1)]
        new.pop("turned", None)
        if bool(flight[-1][6]) != bool(self.takes["far"][begins]["left"]):
            new["turned"] = True
        for k in ("speeds", "quick_speeds", "speed", "through", "y", "gravity", "checks", "strike_from", "steer", "y_speeds"):
            if k not in ("y", "gravity") or shot.get("floor") != "bounce":
                new.pop(k, None)
        steady = sorted(vx)[len(vx) // 2]
        if all(abs(v - steady) < 0.6 for v in vx):
            new["speed"] = tidy(steady, 1)
        elif min(vx) > -0.3:
            speeds = [max(v, 0) for v in vx]
            while len(speeds) > 1 and abs(speeds[-1] - speeds[-2]) < 0.4:
                speeds.pop()
            new["speeds"] = [tidy(v, 1) for v in speeds[:60]]
        else:
            turns = next(i for i, v in enumerate(vx) if v < 0)
            new["speed"] = tidy(sorted(vx[:turns] or [0])[turns // 2], 1)
            self.notes.append(f"{name}: comes back at step {turns}")
        if shot.get("floor") != "bounce":
            g = (vy[-1] - vy[0]) / (len(vy) - 1) if len(vy) > 3 else 0
            if abs(g) < 0.04 or max(abs(vy[0] + g * i - v) for i, v in enumerate(vy)) > 1:
                g = 0
                if max(vy) - min(vy) > 1 and "homing" not in new:
                    falls = [v if abs(v) >= 0.3 else 0 for v in vy]
                    while len(falls) > 1 and abs(falls[-1] - falls[-2]) < 0.4:
                        falls.pop()
                    new["y_speeds"], vy = [tidy(v, 1) for v in falls[:60]], [0]
                    if not falls[-1] and abs(vx[-1]) < 0.3:  # it stays there until it is over
                        new["life"] = len(vx)
            for k, v in (("y", tidy((vy[0] if g else sorted(vy)[len(vy) // 2]) - g, 1)), ("gravity", tidy(g, 2))):
                if v:
                    new[k] = v
        # The strike, from the take that hit.
        source, order = self.takes.get("hit") or [], n_of(self.shots, name)
        struck = [e for r in (source[hit[0][0] :] if hit else []) + self.takes["far"][begins:] + source for e in r["events"] if e[0] in ("strike", "its strike")]
        flying = [e[1] for r in self.takes["far"][begins:] for e in r["events"] if e[0] == "its strike"]
        e = next((s for s in struck if s[1] == max(flying, key=flying.count)), struck[0]) if len(flying) > 3 else struck[0] if struck else None
        high = self.takes["far"][0]["y"] < compare.AIRBORNE and "foe_when_hit" in compare.extra(self.t.name).get(self.name, {})
        if e and not high and not any(k in new for k in ("y", "gravity")):  # Mythologies' enemies aren't as tall
            low = new["at"][1] + e[1][1] + e[1][3]
            if HEADS - 21 < low < HEADS - 8:
                e = (e[0], (*e[1][:3], e[1][3] + round(HEADS - low)), *e[2:])
        lost, old = losses(source), shot["strike"]
        met = next((i for i, r in enumerate(source) if i >= (hit[0][0] - 1 if hit else 0) and r["foe"][2] not in REST), None) if not lost else None
        if e and (lost or met):
            at = met if met else min(lost, key=lambda k: abs(k[0] - (hit[-1][0] if hit else k[0])))[0] if order else lost[0][0]
            made = taken(source, at, next_strike(source, at) or len(source))
            before = self.t.shots.get(self.shots[order - 1], {}) if order else {}
            if made and made["do"] == "stand" and before.get("art") == shot["art"]:
                made, old = None, before["strike"]  # the first one has pushed him to the edge of the screen
            chip = losses(self.takes.get("guard") or [])
            chip = chip[min(order, len(chip) - 1)][1] if chip else 0 if self.takes.get("guard") else e[3]
            new["strike"] = {"box": package_box(e[1], self.own.get("reach", {}).get("projectile", compare.REACH)), "damage": max(s[2] for s in struck) or next((n for i, n in lost if i == at), 0), "blocked_damage": chip, "reaction": old["reaction"]}
            if made and made["do"] in ("stagger", "dazed"):
                self.shaken(made, source, at, name)
            if met and old["reaction"] not in self.t.reactions:
                pass  # one of the game's
            elif made:
                new["strike"]["reaction"] = self.t.reaction(made, name, old["reaction"])
            elif old["reaction"] in self.t.reactions:
                self.t.new.setdefault(old["reaction"], self.t.reactions[old["reaction"]])
            if not chip:
                new["strike"].pop("blocked_damage")
            if met and "blocked_damage" in old:
                new["strike"]["blocked_damage"] = 0
            self.early(new, far, flight, first, e[1])
        elif not e:
            self.notes.append(f"{name}: no strike seen")
        # After the hit: it flies on, or it stays at its place, at the enemy or with him, and may fly off then.
        near = self.contact("hit", hit) if hit else ([], [], None)
        case, (before, after, foe) = ("hit", near) if near[1] else ("far", self.contact("far", far))
        told = {k: v for k, v in shot.get("impact", {}).items() if k not in ("at", "x", "y", "follow", "turned", "away_x", "away_y", "away_turned", "away_at", "away_sound", "speed", "blocked_sound", "blocked_from", "blocked_x")}
        told.pop("sound", None)
        rest, away = after, None
        if after:
            way = [(b[1] - a[1], b[2] - a[2]) for a, b in zip(after, after[1:])]
            alike = [abs(w[0] - steady / 2) < 0.6 for w in way[:12]]
            if len(way) > 5 and all(alike) and steady > 2:
                new["through"], rest = True, []
            else:
                leaves = next((i for i, w in enumerate(way) if i > 3 and w[0] < -4 and all(abs(q[0] - w[0]) < 1 for q in way[i : i + 6])), None)
                if leaves:
                    away, rest = way[min(leaves + 2, len(way) - 1)], after[:leaves]
                    if bool(after[leaves][6]) == bool(rest[-1][6]):
                        rest = after[: leaves + 1]
                    else:
                        told["away_turned"] = True
                        told["away_at"] = tidy(after[leaves][1] - rest[-1][1] - away[0], 0)
                    said = [e[1] for r in self.takes[case][after[leaves][0] - 1 : after[leaves][0] + 2] for e in r["events"] if e[0] == "its sound"]
                    if said and self.t.sound(said[0], name):
                        told["away_sound"] = self.t.sound(said[0], name)
                    art = self.t.art[shot["art"]]
                    seen = seen_of(after[leaves :: 2])
                    if not {s[0] for s in seen} <= {r[3] for r in flight}:  # its back has pictures of its own
                        art["away"] = self.art_rows(shot["art"] + "-away", around(seen), "flight")
                kept = rest[0]
                from_foe = [a[1][0][1] - a[2][0] for a in (near, self.contact("far", far)) if a[1] and a[2]]
                jumps = [a[1][0][1] - a[0][-1][1] for a in (near, self.contact("far", far)) if a[1] and a[0]]
                turned = bool(after[0][6]) != bool(flight[-1][6])
                spread = lambda v: max(v) - min(v) if len(v) > 1 else 99
                at_him = not jumps or spread(from_foe) < (1.5 if len(jumps) > 1 else 3) or len(jumps) > 1 and spread(from_foe) + 3 < spread(jumps) or turned and spread(jumps) > 3
                if at_him:
                    told["at"] = "enemy"
                    told["x"] = tidy(from_foe[0] * (-1 if turned else 1), 0)
                    if not turned:
                        told["turned"] = False
                else:
                    told["x"] = tidy(jumps[0], 0)
                    if turned:
                        told["turned"] = True
                deeper = [a[1][0][2] - a[0][-1][2] for a in (near, self.contact("far", far)) if a[0] and a[1]] or [0]
                if abs(deeper[0]) > 2:
                    told["y"] = tidy(deeper[0], 0)
                if abs(told["x"]) < 2 and not at_him:
                    told.pop("x")
                n = min(6, len(rest) - 1)
                if n > 2 and abs(rest[-1][1] - kept[1]) > 8:
                    own, his = rest[n][1] - rest[1][1], self.takes[case][rest[n][0]]["foe"][0] - self.takes[case][rest[1][0]]["foe"][0]
                    told |= {"follow": True} if n == 6 and abs(own - his) < 3 else {"speed": tidy(own / (n - 1) * 2, 1)}
                if away:
                    told["away_x"], told["away_y"] = tidy(2 * away[0], 1), tidy(2 * away[1], 1)
        self.drawn(name, shot["art"], flight, first, rest)
        if rest and "impact" in self.t.art[shot["art"]]:
            told.pop("effect", None)
        # What it says on its way, which isn't how it hits.
        flies = {e[1] for r in self.takes["far"][begins : flight[-1][0]] for e in r["events"] if e[0] == "its sound"}
        heard = [self.t.sound(e[1], name) for r in self.takes[case][max((after or flight)[0][0] - 1, 0) : (after or flight)[0][0] + 2] for e in r["events"] if e[0] == "its sound" and e[1] not in flies] if after else []
        if heard and heard[0]:
            told["sound"] = heard[0]
        back = self.tracks("guard")
        guarded = back[order]["rows"] if order < len(back) else []
        back = self.contact("guard", guarded)[1] if guarded else []
        if guarded and (self.takes.get("guard") or [{}])[0]:
            rows, lost = self.takes["guard"], [i for i, _ in losses(self.takes["guard"])]
            i = min([k for k in lost if k >= guarded[0][0] - 2] or [(back or guarded)[0][0]])
            dull = [e[1] for r in rows[max(i - 1, 0) : i + 3] for e in r["events"] if e[0] == "its sound" and e[1] not in flies]
            dull = [n for n in map(lambda e: self.t.sound(e, name), dull) if n and n not in (told.get("sound"), new.get("sound"))]
            if dull:
                told["blocked_sound"] = dull[0]
        if back and rest and not away and case == "hit":  # a guard may show less of it, and in another place
            shown, whole = [r[3] for r in back], [r[3] for r in rest]
            k = next((k for k, pic in enumerate(shown[:4]) if pic in whole[2:] and pic != whole[0]), None)
            if k is not None:
                told["blocked_from"] = round(whole.index(shown[k]) / 2)
            if told.get("at") == "enemy":
                off = (back[0][1] - self.takes["guard"][back[0][0]]["foe"][0]) - (rest[0][1] - self.takes["hit"][rest[0][0]]["foe"][0])
            else:
                last = lambda rows, at: ([r[1] for r in rows if r[0] < at] or [0])[-1]
                off = (back[0][1] - last(guarded, back[0][0])) - (rest[0][1] - last(hit, rest[0][0]))
            if len(back) > 3 and abs(off) > 6 and abs(back[3][1] - back[1][1]) < 3:
                told["blocked_x"] = tidy(told.get("x", 0) + off, 0)
        way = [(b[1] - a[1], b[2] - a[2]) for a, b in zip(back[2:], back[3:])]
        for k in ("blocked_x", "blocked_y", "blocked_at"):
            new.pop(k, None)
        if len(way) > 4 and way[0][0] < -2 and all(abs(w[0] - way[0][0]) + abs(w[1] - way[0][1]) < 1 for w in way[:8]):
            new["blocked_x"], new["blocked_y"] = tidy(2 * way[0][0], 1), tidy(2 * way[0][1], 1)
            before = [r for r in guarded if r[0] < back[0][0]][-1:]
            aside = [back[0][k] - before[0][k] for k in (1, 2)] if before else [0, 0]
            if abs(aside[0]) + abs(aside[1]) > 30 and "away" not in self.t.art[shot["art"]]:  # it leaves from the enemy, not from where it was
                new["blocked_at"] = [tidy(v, 0) for v in aside]
        new.pop("impact", None)
        if told:
            new["impact"] = told
        begun = [self.t.sound(e[1], name) for r in self.takes["far"][begins : begins + 2] for e in r["events"] if e[0] == "its sound"]
        new.pop("sound", None)
        if begun and begun[0]:
            new["sound"] = begun[0]
        # What it says again and again on its way.
        said = [(t, e[1]) for t, r in enumerate(self.takes["far"]) if begins + 1 < t < flight[-1][0] for e in r["events"] if e[0] == "its sound"]
        said = [(t, e) for t, e in said if [k for _, k in said].count(e) > 2]
        once = [(t, e[1]) for t, r in enumerate(self.takes["far"]) if begins + 2 <= t < flight[-1][0] for e in r["events"] if e[0] == "its sound"]
        for k in ("hum", "hum_every", "hum_at"):
            new.pop(k, None)
        if len(once) == 1 and self.t.sound(once[0][1], name):
            new["hum"], new["hum_at"] = self.t.sound(once[0][1], name), max(1, round((once[0][0] - begins) / 2))
        elif said:
            hum = self.t.sound(said[0][1], name)
            if hum:
                at = [t for t, e in said if e == said[0][1]]
                new["hum"], new["hum_every"] = hum, round((at[-1] - at[0]) / (len(at) - 1)) / 2
                new["hum_every"] = tidy(new["hum_every"])
        self.t.shots[name] = new

    def shaken(self, made, rows, at, name):
        """What is heard again and again, or a little later, while the enemy suffers from it."""

        said = [(t, e[1]) for t, r in enumerate(rows) if at < t < at + 2 * made["steps"] - 1 for e in r["events"] if e[0] == "its sound"]
        said = [(t, e) for t, e in said if t > at + 3 or [k for _, k in said].count(e) > 2]
        if not said or not self.t.sound(said[0][1], name):
            return
        at_all = [t for t, e in said if e == said[0][1]]
        made["sound"], made["sound_after"] = self.t.sound(said[0][1], name), max(1, round((at_all[0] - at) / 2))
        if len(at_all) > 2:
            made["sound_every"] = round((at_all[-1] - at_all[0]) / (len(at_all) - 1) / 2)

    def early(self, new, far, flight, first, usual):
        """The boxes of its first ticks, where they aren't yet those of its flight."""

        for k in ("checks", "strike_from"):
            new.pop(k, None)
        rows, checks = self.takes["far"], []
        for n in range(1, 16):
            shown = first + 2 * (n - 1)
            if shown >= len(rows):
                return
            here = [(t, e[1]) for t in (shown - 1, shown) for e in rows[t]["events"] if e[0] == "its strike"]
            other = [(t, b) for t, b in here if b != usual]
            if here and not other:
                break
            if n == 15:
                return
            if other:
                t, box = other[-1]
                kind = flight[0][4]
                at = next((s[:2] for s in rows[t]["shots"] if s[3] == kind), self.place(flight, t))
                x, y = self.place(flight, shown - 2)
                way = 1 if not flight[0][6] else -1
                checks.append({"step": n, "box": package_box((round(box[0] + (at[0] - x) * way), round(box[1] + at[1] - y), *box[2:]), self.own.get("reach", {}).get("projectile", compare.REACH))})
        if n > 1:
            new["strike_from"] = n
        if checks:
            new["checks"] = checks

    def drawn(self, name, called, flight, first, rest):
        """The pictures of the flight and of what follows, one for each step."""

        art = self.t.art[called]
        if called in self.t.own.get("art", {}):
            return
        if called in self.t.used:
            return self.burst(called, rest)
        self.t.used.add(called)
        for k in ("impact", "impact_palette"):
            art.pop(k, None)
        by_tick = {r[0]: r for r in flight}
        seen = seen_of([by_tick.get(t) or min(flight, key=lambda r: abs(r[0] - t)) for t in range(first, max(flight[-1][0], first) + 1, 2)])
        loop = loop_of(seen)
        if loop:
            begin, size = loop
            lasts = [sum(s[1] for s in seen[begin + k * size : begin + (k + 1) * size]) for k in range(3)]
            if lasts[1] == lasts[2] != lasts[0]:  # the first round is shorter
                begin += size
            around = 2 * size if len(seen) >= begin + 2 * size + 1 else size  # two rounds, since a picture may last a step more in one of them
            seen = seen[: begin + around]
        else:
            begin = len(seen) - 1
        made = self.art_rows(called, seen, "flight")
        if made:
            art["flight"] = made
            art.pop("loop", None)
            if begin:
                art["loop"] = begin
            self.colors(called, flight[-1][5])
        self.burst(called, rest)

    def burst(self, called, rest):
        """The pictures of what follows a hit, which projectiles with the same art share."""

        art = self.t.art[called]
        if not rest or "impact" in art:
            return
        made = self.art_rows(called, seen_of(rest[::2]), "impact")
        if made:
            art["impact"], art["impact_palette"] = made, f"{called}-hit"
            self.colors(f"{called}-hit", rest[0][5])

    def colors(self, name, at):
        if at and at >> 24 == 0x80:
            self.t.made["palettes"][name] = {"from": hex(at & 0xFFFFFF)}


def n_of(names, name):
    return names.index(name)


def loop_of(seen):
    """Where pictures begin to repeat, and after how many: or None.

    Two whole rounds say it. A flight that ends at the edge of the screen before that still says it
    when a round of pictures that all differ begins again."""

    def goes(begin, size):
        return all(seen[k][0] == seen[k + size][0] for k in range(begin, len(seen) - size))

    for begin in range(len(seen)):
        for size in range(1, (len(seen) - begin) // 2 + 1):
            if goes(begin, size) and (size > 1 or len(seen) == 1):
                return begin, size
    for begin in range(len(seen)):
        for size in range(3, len(seen) - begin):
            names = [s[0] for s in seen[begin : begin + size]]
            if goes(begin, size) and (len(set(names)) == size or len(seen) - begin - size >= 3):
                return begin, size
    return None


def around(seen):
    """One round of pictures that go on and on."""

    loop = loop_of(seen)
    return seen[loop[0] : loop[0] + loop[1]] if loop else seen


def seen_of(track):
    out = []
    for t, x, y, pic, kind, colors, left in track:
        if not out or out[-1][0] != pic:
            out.append([pic, 0, colors])
        out[-1][1] += 1
    return [tuple(o) for o in out]


# ---- Writing ----------------------------------------------------------------------------
def told(v, indent=0, width=110):
    flat = json.dumps(v, ensure_ascii=False)
    if len(flat) + indent <= width or not isinstance(v, (dict, list)):
        return flat
    pad = " " * (indent + 2)
    if isinstance(v, dict):
        inner = ",\n".join(f"{pad}{json.dumps(k)}: {told(x, indent + 2, width)}" for k, x in v.items())
        return "{\n" + inner + "\n" + " " * indent + "}"
    return "[\n" + ",\n".join(pad + told(x, indent + 2, width) for x in v) + "\n" + " " * indent + "]"


STEPS, STOCK_RUN = compare.STEPS, 2  # the steps for each picture that everybody runs with


def running(t, rows):
    """The pictures of his run at their own pace, his footsteps, and what he shouts when he begins. True if anything changed."""

    path = t.folder / "animations.json"
    shown = json.loads(path.read_text())
    old = [p for p in shown["run"][0] if isinstance(p, str)]
    cycle = list(dict.fromkeys(old))
    pics = [r["pic"] for r in rows]
    at = [i for i in range(1, len(rows)) if pics[i] != pics[i - 1] and pics[i] in cycle]
    ticks = sorted(b - a for a, b in zip(at, at[1:]))[len(at) // 2 - 1]
    first = cycle.index(pics[at[0]])
    heard = [(i, e[1]) for i, r in enumerate(rows) for e in r["events"] if e[0] == "sound"]
    feet = sorted({(first + round((i - at[0]) / ticks)) % len(cycle) for i, n in heard if n in STEPS and i <= at[-1]})
    shout = next((t.sound(n, "voice-run") for i, n in heard if i < at[0] and n not in STEPS), None)
    steps = [t.sound(n, "step-1") for n in STEPS[::2]]
    if feet and all(steps):
        t.sounds["step"] = {"any": steps}
    turns = 1 if len(cycle) * ticks % 2 == 0 else 2  # his pace may be half a step off the game's
    when = [2 * k // ticks for k in range(turns * len(cycle) * ticks // 2)]
    out, before = [{"rate": 1}] if ticks % 2 or ticks == 2 else [{"rate": ticks // 2}], None
    if ticks % 2 == 0:
        when = range(len(cycle))
    if shout:
        out.append({"sound": shout})
    top = len(out)
    for k in when:
        if k != before and k % len(cycle) in feet and all(steps):
            out.append({"sound": "step"})
        out.append(cycle[(first + k) % len(cycle)])
        before = k
    shown["run"] = [out + [{"loop": top}]]
    path.write_text(t.text(shown) + "\n")
    path = t.folder / "character.json"
    path.write_text(t.text(json.loads(path.read_text()) | {"run_rate": STOCK_RUN}) + "\n")


def shouting(t, takes):
    """Who gives no shout with his blows has only the swing in that place of his voice, which the game plays anyway."""

    path = t.folder / "character.json"
    made = json.loads(path.read_text())
    shouts = made["voices"].get("attack")
    if not shouts:
        return
    shouts = {t.sounds[n]["wave"] for n in ([shouts] if isinstance(shouts, str) else shouts)}
    heard = {e[1] for k, rows in takes.items() if k.startswith("basic/") for r in rows for e in r["events"] if e[0] == "sound"} - compare.THE_GAMES
    if not any(t.sounds[n].get("wave") in shouts for n in filter(None, (t.sound(n, "shout") for n in heard))):
        del made["voices"]["attack"]
        path.write_text(t.text(made) + "\n")


def fighter(args, name, moves):
    drafts = json.loads(DRAFTS.read_text()) if DRAFTS.exists() else {}
    own = drafts.get(name, {})
    extra = compare.extra(name)
    theirs = compare.reference(args, name)
    t = Template(args, name, own)
    done = {}
    for path in sorted((t.folder / "moves").glob("*.json")):
        said = extra.get(path.stem, {}) | own.get(path.stem, {})
        whole = json.loads(path.read_text())
        takes = {k.split("/")[1]: rows for k, rows in theirs.items() if k.split("/")[0] == path.stem and rows}
        by_hand = said.get("by_hand") or not {"program", "grab"} & set(whole) or not takes or moves and path.stem not in moves
        if by_hand:
            print(f"{name}/{path.stem}:", "by hand" if said.get("by_hand") else "no draft")
            for s in steps_of(whole.get("program", [])):
                for strike in [s.get("strike")] + [t.shots[s["projectile"]].get(k) for k in ("strike", "blast") if s["do"] == "throw"]:
                    if isinstance(strike, dict) and strike.get("reaction") in t.reactions:
                        t.new.setdefault(strike["reaction"], t.reactions[strike["reaction"]])
            continue
        d = Draft(t, path.stem, takes, said)
        program = said["program"] if "program" in said else corrected(d.program() or [], said)
        print(f"{name}/{path.stem}:", "; ".join(dict.fromkeys(d.notes)) or "ok")
        for s in steps_of(said.get("program", [])):
            for strike in [s.get("strike")] + [t.shots[s["projectile"]].get(k) for k in ("strike", "blast") if s["do"] == "throw"]:
                if isinstance(strike, dict) and strike.get("reaction") in t.reactions:
                    t.new.setdefault(strike["reaction"], t.reactions[strike["reaction"]])
        if program:
            done[path] = d.move | {"program": program}
    for n, v in own.get("shots", {}).items():  # what is said by hand counts
        t.shots[n] = {k: v for k, v in joined(t.shots[n], v).items() if v is not None}
    for shot in t.shots.values():
        for k in ("strike", "blast"):
            r = shot.get(k, {}).get("reaction")
            if r in t.reactions:
                t.new.setdefault(r, t.reactions[r])
    if len(t.new) > MOST_REACTIONS:
        print(f"{name}: {len(t.new)} reactions, {MOST_REACTIONS} fit: {', '.join(t.new)}")
    if not args.write:
        for path, whole in done.items():
            print(told(whole["program"]))
        print(told({"reactions": t.new, "projectiles": t.shots}))
        return
    for path, whole in done.items():
        path.write_text(told(whole) + "\n")
    running(t, theirs["basic/run"])
    shouting(t, theirs)
    # Sounds that nothing plays any more would only take room.
    used = json.dumps([json.loads(p.read_text()) for p in (t.folder / "moves").glob("*.json")] + [t.shots, t.new, json.loads((t.folder / "character.json").read_text()),
                                                                                                      json.loads((t.folder / "animations.json").read_text())])
    keep = {n for n in t.sounds if json.dumps(n) in used}
    while any(n not in keep for k in keep for n in t.sounds[k].get("any", [])):
        keep |= {n for k in keep for n in t.sounds[k].get("any", [])}
    t.sounds = {n: s for n, s in t.sounds.items() if n in keep}
    waves = json.dumps(t.sounds)
    t.made["sounds"] = {n: w for n, w in t.made["sounds"].items() if f'"sounds/{n}.wav"' in waves}
    drawn = json.dumps([t.art, t.effects])
    t.made["art"] = {n: v for n, v in t.made["art"].items() if json.dumps(n) in drawn}
    if len(t.made["sounds"]) > MOST_SOUNDS:
        print(f"{name}: {len(t.made['sounds'])} recordings")
    for n, v in (("import", t.made), ("sounds", t.sounds), ("art", t.art), ("effects", t.effects)):
        (t.folder / f"{n}.json").write_text(t.text(v) + "\n")
    (t.folder / "projectiles.json").write_text(told(t.shots) + "\n")
    (t.folder / "reactions.json").write_text(told(t.new) + "\n")


def told_by(args, name):
    with contextlib.redirect_stdout(io.StringIO()) as said:
        fighter(args, name, args.moves)
    return said.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for n in ("work", "reference", "clean", "mkt", "fighter"):
        parser.add_argument(n)
    parser.add_argument("moves", nargs="*")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    if args.fighter != "all":
        fighter(args, args.fighter, args.moves)
        return
    with ProcessPoolExecutor() as pool:
        for said in pool.map(told_by, [args] * len(record.numbers()), record.numbers()):
            print(said, end="")


if __name__ == "__main__":
    main()
