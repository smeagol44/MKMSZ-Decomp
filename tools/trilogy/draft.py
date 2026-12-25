"""Write a move's program from what the Trilogy did.

    draft.py WORK FIGHTER [MOVE ...]          print the drafts
    draft.py WORK FIGHTER [MOVE ...] --write  put them into the templates

A draft is a list of motions: the pictures, speeds, strikes and sounds of the recorded move, tick by
tick. The take with an enemy far away gives the move itself. The ones with an enemy in reach give
what follows a hit or a blocked strike, if that is something else. drafts.json holds what a
recording can't tell and how a draft is changed.
"""

import argparse
import json
from pathlib import Path

import compare
import record

DRAFTS = Path(__file__).with_name("drafts.json")
CLOSE = 0.06  # places are written with two digits


def tidy(v, digits=3):
    v = round(v, digits)
    return int(v) if v == int(v) else v


# ---- One take as ticks --------------------------------------------------------
class Ticks:
    """Pictures, steps of way and events of a take, up to the end of the move."""

    def __init__(self, rows, sounds):
        out, x, y, left = [], 0.0, 0.0, None
        busy = False
        for i, r in enumerate(rows):
            idle = r["act"] in record.IDLE
            if idle and busy:
                break
            busy |= not idle
            left = r["left"] if left is None else left
            out.append({"pic": r["pic"], "dx": r["x"] - x, "dy": r["y"] - y, "x": r["x"], "y": r["y"], "left": r["left"], "events": r["events"], "shots": r["shots"], "foe": r["foe"]})
            x, y = r["x"], r["y"]
        self.rows, self.sounds = out, sounds
        self.idle_x = rows[len(out)]["x"] - x if len(rows) > len(out) else 0

    def __len__(self):
        return len(self.rows)


def same(a, b):
    return a["pic"] == b["pic"] and a["left"] == b["left"] and abs(a["dx"] - b["dx"]) < 0.3 and abs(a["dy"] - b["dy"]) < 0.3


# ---- Speeds ---------------------------------------------------------------------
def runs(rows):
    """[first, last + 1, x, y, gravity, shift x, shift y] pieces with one picture, one speed and one pull."""

    out, i = [], 0
    while i < len(rows):
        r = rows[i]
        end = i + 1
        while end < len(rows) and rows[end]["pic"] == r["pic"] and rows[end]["left"] == r["left"] and not rows[end]["cut"]:
            end += 1
        while i < end:
            best = None
            for skip in (0, 1):  # with or without a jump of the picture in its first tick
                if i + skip >= end:
                    break
                a = i + skip
                vx, vy = rows[a]["dx"], rows[a]["dy"]
                g = rows[a + 1]["dy"] - vy if a + 1 < end else 0
                if a + 2 < end and abs(rows[a + 2]["dy"] - rows[a + 1]["dy"] - g) > CLOSE:
                    g = 0
                n = a
                while n < end and abs(rows[n]["dx"] - vx) < CLOSE and abs(rows[n]["dy"] - (vy + g * (n - a))) < CLOSE:
                    n += 1
                if skip and n - a < 3:
                    continue
                if n - a >= 3 and g:  # the pull is small, so measure it over the whole way
                    g = (rows[n - 1]["dy"] - rows[a]["dy"]) / (n - 1 - a)
                if best is None or n > best[1] + 1:
                    best = [i, n, vx, vy, g, rows[i]["dx"] - vx if skip else 0, rows[i]["dy"] - (vy - g) if skip else 0]
                    if skip:
                        best[3] = vy - g
            out.append(best)
            i = best[1]
    return out


def poses(rows, sounds, state):
    """Rows to poses. `state` holds the speeds that go on: x, y, gravity, picture, left."""

    out = []
    for a, b, vx, vy, g, sx, sy in runs(rows):
        r = rows[a]
        pose = {}
        if r["pic"] != state["pic"]:
            pose["picture"] = state["pic"] = r["pic"]
        pose["ticks"] = b - a
        sign = -1 if r["left"] else 1
        if r["left"] != state["left"]:
            pose["turn"] = True
            state["left"] = r["left"]
        if abs(vx - state["x"]) >= CLOSE:
            pose["x"] = tidy(vx * sign, 2)
            state["x"] = vx
        if abs(g) < 0.012 and abs(vy) < CLOSE:
            g = vy = 0
        if abs(vy - state["y"]) >= CLOSE * 1.5 or (vy == 0) != (abs(state["y"]) < 1e-6) and b - a > 1:
            pose["y"] = tidy(vy, 2)
            state["y"] = vy
        if abs(g - state["g"]) >= 0.02:
            pose["gravity"] = tidy(g)
            state["g"] = g
        if abs(sx) >= 0.3:
            pose["shift_x"] = tidy(sx * sign, 1)
        if abs(sy) >= 0.3:
            pose["shift_y"] = tidy(sy, 1)
        state["y"] += state["g"] * (b - a)
        heard = [sounds[e[1]] for e in r["events"] if e[0] == "sound" and e[1] in sounds]
        if heard:
            pose["sound"] = heard[0]
        for more in heard[1:]:
            if pose["ticks"] > 1:
                pose["ticks"] -= 1
                out.append(pose | {"ticks": 1})
                pose = {"ticks": pose["ticks"], "sound": more}
        out.append(pose)
    return out


# ---- Strikes -----------------------------------------------------------------------
def package_box(box):
    return [round(v / s) for v, s in zip(box, (compare.OWN_X, compare.OWN_Y, compare.OWN_X, compare.OWN_Y))]


def windows(rows):
    """Runs of ticks with one strike: [first, last + 1, strike]."""

    out = []
    for i, r in enumerate(rows):
        for e in r["events"]:
            if e[0] != "strike":
                continue
            if out and out[-1][2] == e and i - out[-1][1] <= 3:
                out[-1][1] = i + 1
            else:
                out.append([i, i + 1, e])
    return out


# ---- A whole program ------------------------------------------------------------------
class Draft:
    def __init__(self, fighter, move, takes, own):
        self.takes, self.own, self.notes = takes, own, []
        made = json.loads((record.FIGHTERS / fighter / "import.json").read_text())
        self.move = json.loads((record.FIGHTERS / fighter / "moves" / f"{move}.json").read_text())
        self.sounds = {}
        for name, event in made["sounds"].items():
            for e in event if isinstance(event, list) else [event]:
                self.sounds.setdefault(e, name)
        self.shots = own.get("projectiles") or [s["projectile"] for s in steps(self.move.get("program", [])) if s["do"] == "throw"]

    def ticks(self, case):
        rows = self.takes.get(case)
        return Ticks(rows, self.sounds) if rows else None

    def strike(self, e, reaction=None):
        said = self.own.get("reactions", {}).get(str(e[4])) or REACTIONS.get(str(e[4]))
        if said is None:
            self.notes.append(f"reaction {e[4]}")
            said = "hit"
        out = {"box": package_box(e[1]), "damage": e[2], "reaction": said}
        if e[3]:
            out["blocked_damage"] = e[3]
        return out

    def list(self, rows, state, hit=None, blocked=None, first=True):
        """Motions for these rows, a new one for each strike and each projectile."""

        cuts, thrown, seen = {0}, [], 0
        for i, r in enumerate(rows):
            n = len([s for s in r["shots"] if s[3] == 0x700])
            for _ in range(seen, n):
                thrown.append(i)
                cuts.add(i)
            seen = n
            r["cut"] = i in cuts or any(e[0] == "sound" and e[1] in self.sounds for e in r["events"])
        found = windows(rows)
        for a, b, e in found:
            # Between two strikes the first one ends.
            cuts.add(max((w[1] for w in found if w[1] <= a), default=0))
        for i in cuts:
            if i < len(rows):
                rows[i]["cut"] = True
        out, order = [], sorted(c for c in cuts if c < len(rows)) + [len(rows)]
        for a, b in zip(order, order[1:]):
            for _ in range(thrown.count(a)):
                out.append({"do": "throw", "projectile": self.shots[min(self.used, len(self.shots) - 1)] if self.shots else "?"})
                self.used += 1
            step = {"do": "motion", "poses": poses(rows[a:b], self.sounds, state)}
            for f, t, e in found:
                if a <= f < b:
                    step |= {"strike": self.strike(e), "strike_from": f - a, "strike_ticks": t - f}
                    if hit:
                        step["hit"] = hit
                    if blocked:
                        step["blocked"] = blocked
                    hit = blocked = None
            if any(r["y"] < -1 for r in rows[a:b]) and rows[b - 1]["y"] > -1 and b < len(rows) + 1:
                step["lands"] = True
            out.append(step)
        return out

    def after(self, base, case):
        """What follows a strike that reached him, or None if it is what follows a miss."""

        t = self.ticks(case)
        if not t:
            return None, None
        at = next((i for i, r in enumerate(t.rows) if any(e[0] == "react" or e[0] == "strike" for e in r["events"]) and i and r["foe"][2:4] != t.rows[i - 1]["foe"][2:4]), None)
        hurt = next((i for i, r in enumerate(t.rows) if i and r["foe"][2] != t.rows[0]["foe"][2]), None)
        apart = next((i for i in range(min(len(t), len(base))) if not same(t.rows[i], base.rows[i])), None if len(t) == len(base) else min(len(t), len(base)))
        if hurt is None:
            self.notes.append(f"{case}: no reaction")
            return None, None
        if apart is None:
            return None, hurt
        if apart < hurt:
            self.notes.append(f"{case}: another way from tick {apart}, before the hit at {hurt}")
        return t.rows[hurt:], hurt

    def program(self):
        self.used = 0
        base = self.ticks(self.own.get("base", "far")) or self.ticks("hit")
        if not base or not len(base):
            return None
        for r in base.rows:
            r["cut"] = False
        first = base.rows[0]
        face = self.takes[next(iter(self.takes))][0]["left"]
        ends = {}
        for case in ("hit", "guard"):
            if case == self.own.get("base"):
                continue
            rows, at = self.after(base, case)
            if rows:
                b = base.rows[min(at, len(base) - 1)]
                state = {"pic": None, "x": 0, "y": 0, "g": 0, "left": self.ticks(case).rows[max(at - 1, 0)]["left"]}
                used = self.used
                ends[case] = self.list(rows, state) + [{"do": "end"}]
                self.used = used
        state = {"pic": None, "x": 0, "y": 0, "g": 0, "left": 0}
        body = self.list(base.rows, state, ends.get("hit"), ends.get("guard"))
        if (ends.get("hit") or ends.get("guard")) and not any("strike" in s for s in body):
            self.notes.append("no strike in the base take")
        head = [s for s in self.move.get("program", []) if s["do"] in ("begin", "cooldown")] or [{"do": "begin"}]
        return head + body + [{"do": "end"}]


def steps(program):
    for s in program:
        yield s
        for v in s.values():
            if isinstance(v, list) and v and isinstance(v[0], dict) and "do" in v[0]:
                yield from steps(v)


REACTIONS = {}


# ---- Writing ----------------------------------------------------------------------------
def told(v, indent=0, width=110):
    flat = json.dumps(v, ensure_ascii=False)
    if len(flat) + indent <= width or not isinstance(v, (dict, list)):
        return flat
    pad = " " * (indent + 2)
    if isinstance(v, dict):
        inner = ",\n".join(f"{pad}{json.dumps(k)}: {told(x, indent + 2 + 0, width)}" for k, x in v.items())
        return "{\n" + inner + "\n" + " " * indent + "}"
    return "[\n" + ",\n".join(pad + told(x, indent + 2, width) for x in v) + "\n" + " " * indent + "]"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("work")
    parser.add_argument("fighter")
    parser.add_argument("moves", nargs="*")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    drafts = json.loads(DRAFTS.read_text()) if DRAFTS.exists() else {}
    REACTIONS.update(drafts.get("reactions", {}))
    theirs = compare.reference(args, args.fighter)
    for path in sorted((record.FIGHTERS / args.fighter / "moves").glob("*.json")):
        if args.moves and path.stem not in args.moves:
            continue
        own = drafts.get(args.fighter, {}).get(path.stem, {})
        takes = {t.split("/")[1]: rows for t, rows in theirs.items() if t.split("/")[0] == path.stem and rows}
        if not takes or own.get("skip") or "program" not in json.loads(path.read_text()):
            print(f"{args.fighter}/{path.stem}: no draft")
            continue
        d = Draft(args.fighter, path.stem, takes, own)
        program = d.program()
        print(f"{args.fighter}/{path.stem}:", "; ".join(dict.fromkeys(d.notes)) or "ok")
        if args.write and program:
            path.write_text(told(d.move | {"program": program}) + "\n")
        elif program:
            print(told(program))


if __name__ == "__main__":
    main()
