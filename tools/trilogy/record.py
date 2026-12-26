"""Record what the Trilogy's fighters do when a player enters their commands.

    record.py IMAGE WORK [--fighter NAME ...] [--only MOVE ...] [--print]

For every move of the packages in absolute-zero/soul/fighters it puts the fighter against another one,
enters the command on the pad and notes every tick until both stand again: against somebody who stands
there, who guards, and who is too far away. The result is WORK/records/NAME.json, for compare.py.
"""

import argparse
import json
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import lab

FIGHTERS = Path(__file__).resolve().parents[2] / "absolute-zero/soul/fighters"
EXTRA = Path(__file__).with_name("commands.json")
OPPONENT = 5  # Stryker
PLACE = 420
GAPS = (8, 6, 7, 9, 5, 10, 4, 12, 14, 2, 17)  # ticks between two presses of a combo that are tried
IDLE = (0, 0x303, 0x301)
SCENERY = (8,)  # what the stage moves

NEAR, FAR = 90, 230
CASES = {"hit": (NEAR, False), "far": (FAR, False), "guard": (NEAR, True)}
MISS = "miss"  # one that commands.json asks for: the enemy ducks under it

# What everybody does. Pads in the words of a command's sequence and the buttons' names.
BASICS = {
    "stance": [(120, "")], "walk-forward": [(60, "forward"), (8, "")], "walk-back": [(60, "back"), (8, "")], "run": [(60, "forward run"), (8, "")],
    "duck": [(24, "down"), (12, "")], "block": [(24, "block"), (12, "")], "duck-block": [(30, "down block"), (12, "")],
    "jump": [(6, "up"), (70, "")], "flip-forward": [(6, "up forward"), (70, "")], "flip-back": [(6, "up back"), (70, "")],
    "high-punch": [(4, "high-punch"), (40, "")], "low-punch": [(4, "low-punch"), (40, "")],
    "high-kick": [(4, "high-kick"), (60, "")], "low-kick": [(4, "low-kick"), (60, "")],
    "roundhouse": [(6, "back high-kick"), (70, "")], "sweep": [(6, "back low-kick"), (70, "")],
    "uppercut": [(14, "down"), (4, "down high-punch"), (60, "")], "duck-punch": [(14, "down"), (4, "down low-punch"), (40, "down")],
    "duck-high-kick": [(14, "down"), (4, "down high-kick"), (40, "down")], "duck-low-kick": [(14, "down"), (4, "down low-kick"), (40, "down")],
    "jump-punch": [(6, "up"), (12, ""), (4, "high-punch"), (60, "")], "jump-kick": [(6, "up"), (12, ""), (4, "high-kick"), (60, "")],
    "flip-punch": [(6, "up forward"), (14, ""), (4, "high-punch"), (60, "")], "flip-kick": [(6, "up forward"), (14, ""), (4, "high-kick"), (60, "")],
}


def numbers():
    """Which fighter of the Trilogy each package is."""

    out = {}
    for d in sorted(FIGHTERS.iterdir()):
        if (d / "import.json").exists():
            out[d.name] = json.loads((d / "import.json").read_text())["fighter"]
    return out


def tape(command, held=0, gap=3):
    """(ticks, buttons) for a command, for somebody who looks to the right."""

    way = {"forward": lab.WAY["right"], "back": lab.WAY["left"], "up": lab.WAY["up"], "down": lab.WAY["down"]}
    press = command.get("press") or []
    press = [press] if isinstance(press, str) else press
    out, hold = [], lab.BUTTON[command["hold"]] if "hold" in command else 0
    if "release" in command:
        hold = lab.BUTTON[command["release"]]
        out.append((max(held, 4), hold))
    if hold and "release" not in command:
        out.append((4, hold))
    for i, word in enumerate(command.get("sequence", [])):
        last = i + 1 == len(command["sequence"])
        out.append((gap, hold | way[word]))
        if not last or press or "release" in command:
            out.append((2, hold))
    if press:
        out.append((4, hold | sum(lab.BUTTON[b] for b in press)))
    out.append((2, 0))
    return out


def pressed(script, air=0):
    """The tick at which a command is complete: its last press, or letting go of a button held for long."""

    last = max(i for i, (_, p) in enumerate(script) if p)
    return air + sum(n for n, _ in script[:last]) + (script[last][0] if script[last][0] > 20 else 0)


def strings(name):
    """What a fighter's combos have him press, with the way held: one list for each end of the trees in his package."""

    def ends(options, so_far):
        for o in options:
            way = {"away": " back", "toward": " forward"}.get(o.get("when"), " " + o["when"] if "when" in o else "")
            now = [*so_far, o["press"] + way]
            yield from ends(o["then"], now) if o.get("then") else [now]

    trees = json.loads((FIGHTERS / name / "character.json").read_text()).get("combos", {})
    return [s for press, options in trees.items() if isinstance(options, list) for s in ends(options, [press])]


def words(script):
    pads = lab.WAY | lab.BUTTON
    way = {"forward": "right", "back": "left"}
    return [(n, sum(pads[way.get(w, w)] for w in text.split())) for n, text in script]


class Recorder(lab.Lab):
    def scene(self, one, script, distance=NEAR, guard=False, two=OPPONENT, most=420, air=0, foe=(), quiet=16):
        """One take, into self.rows. `air` is the tick of a jump at which the command starts."""

        yield from self.load(one, two)
        for _ in range(4):
            yield
        a, b = (self.word(p) for p in lab.PLAYER)
        self.put(a + lab.O_X, PLACE << 16)
        self.put(b + lab.O_X, PLACE + distance << 16)
        self.pad[1] = lab.BUTTON["block"] if guard else 0
        for _ in range(16):
            yield
        pads = [p for n, p in script for _ in range(n)]
        other = [p for n, p in foe for _ in range(n)]
        if air:
            pads = [lab.WAY["up"]] * 6 + [0] * (air - 6) + pads
        self.events()
        self.rows, still = [], 0
        x, y = self.fighter(0)["x"], self.fighter(0)["y"]
        for tick in range(most):
            self.pad[0] = pads[tick] if tick < len(pads) else 0
            if other:
                self.pad[1] = other[tick] if tick < len(other) else 0
            yield
            row = {"me": self.told(self.fighter(0), x, y), "foe": self.told(self.fighter(1), x, y)}
            shots = [self.told(s, x, y) for s in self.others() if s["id"] not in SCENERY]
            events = [e for e in map(self.event, self.events()) if e]
            self.rows.append(row | ({"shots": shots} if shots else {}) | ({"events": events} if events else {}))
            idle = row["me"]["act"] in IDLE and row["foe"]["act"] in IDLE + ((0x700, 0x701) if guard else ()) and not shots and row["me"]["y"] > -1.5 and row["foe"]["y"] > -6
            still = still + 1 if idle and tick > len(pads) + 8 else 0
            if still >= quiet:
                break
        self.pad[0] = self.pad[1] = 0

    @staticmethod
    def told(o, x, y):
        out = {"x": round(o["x"] - x, 2), "y": round(o["y"] - y, 2), "frame": o["frame"], "left": int(o["left"]), "colors": o["colors"], "flags": o["flags"]}
        return out | {"act": o.get("action", o.get("id", 0))} | ({"hp": o["health"]} if "health" in o else {})

    def event(self, e):
        """The ones that say something, as [name, numbers...]."""

        name, a, _, process = e
        hw = lambda at: [lab.signed(self.half(at + 2 * i), 16) for i in range(8)]
        side = self.half(process + lab.P_ID) if process >> 24 == 0x80 else 0
        if name == "strike" and a[0] >> 24 == 0x80:
            return [name, side, *hw(a[0])]
        if name == "box":
            record = self.word(self.word(0x800AFDB0 + 4 * (self.half(a[0] + lab.O_WHO))) + 4 * (a[1] & 0xFFFF))
            return [name, side, *(lab.signed(v, 16) for v in a[2:6]), *hw(record)[4:]] if record >> 24 == 0x80 else None
        if name == "sound2":
            return ["sound", side, a[0]]
        if name == "jump":
            return [name, side, *(round(lab.real(v), 3) for v in a[1:4])]
        if name in ("damage", "shake", "effect", "special", "propel", "quick"):
            return [name, side, *a[:2]]
        return None


def takes(name):
    """(name of the take, arguments of scene) for one fighter."""

    extra = json.loads(EXTRA.read_text()).get(name, {}) if EXTRA.exists() else {}
    for basic, script in BASICS.items():
        near = basic not in ("walk-forward", "run", "flip-forward")
        yield f"basic/{basic}", {"script": words(script), "distance": 60 if near else FAR, "most": 160}
    for i, string in enumerate(strings(name)):
        yield f"combo/{i + 1}", {"script": words([(3, s) for s in string]), "distance": 48}
    for path in sorted((FIGHTERS / name / "moves").glob("*.json")):
        move = json.loads(path.read_text())
        own = extra.get(path.stem, {})
        if own.get("skip"):
            continue
        for case in own.get("cases", CASES):
            distance, guard = CASES.get(case, (NEAR, False))
            foe = "foe_when_hit" if case == "hit" and "foe_when_hit" in own else "foe"
            for i, command in enumerate(own.get("commands", move["commands"][:1])):
                script = words(command) if isinstance(command, list) else tape(command, move.get("held", 0))
                yield f"{path.stem}/{case}{i or ''}", {"script": script, "distance": own.get("distance", {}).get(case, distance), "guard": guard,
                                                "air": own.get("air", 20 if move.get("only_in_air") else 0),
                                                "foe": words([[200, "down"]] if case == MISS else own.get(foe, []))}


def hits(rows):
    left = [r["foe"].get("hp", 0) for r in rows]
    return sum(b < a for a, b in zip(left, left[1:]))


def combo(r, number, how):
    """The scene in a rhythm at which every blow of the string hits, or as many as do: each press as soon after the one before as it counts."""

    gaps, best = [], None
    for n in range(1, len(how["script"]) + 1):
        tried = None
        for gap in GAPS:
            now = [*gaps[: n - 2], gap, GAPS[0]] if n > 1 else [GAPS[0]]
            script = [part for one, after in zip(how["script"], now) for part in (one, (after, 0))]
            yield from r.scene(number, script, how["distance"])
            if tried is None or hits(r.rows) > tried[0]:
                tried = hits(r.rows), now, r.rows
            if tried[0] >= n or n == 1:
                break
        gaps = tried[1]
        best = tried if best is None or tried[0] >= best[0] else best
    starts = [sum(how["script"][k][0] + gap for k, gap in enumerate(best[1][:i])) for i in range(len(best[1]))]
    r.combo = {"distance": how["distance"], "rows": best[2], "presses": starts}


def fighter(job):
    image, work, name, only = job
    number = numbers()[name]
    if not (Path(work) / f"{number:02}-{OPPONENT:02}.state").exists():
        # One process can run the emulator once with a clean start, so a new state costs a child.
        import subprocess, sys
        subprocess.run([sys.executable, __file__, image, work, "--state", str(number)], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    r, out = Recorder(image, work), {}

    def all_of_it():
        for _ in range(80):
            yield
        for take, how in takes(name):
            if only and take.split("/")[0] not in only and take not in only:
                continue
            if take.startswith("combo/"):
                yield from combo(r, number, how)
                out[take] = r.combo
                continue
            yield from r.scene(number, **how)
            out[take] = {"distance": how["distance"], "rows": r.rows}

    r.run(all_of_it())
    path = Path(work) / "records" / f"{name}.json"
    path.parent.mkdir(exist_ok=True)
    if only and path.exists():
        out = json.loads(path.read_text()) | out
    path.write_text(json.dumps(out, separators=(",", ":")))
    return name, [t for t in out if not t.startswith(("basic/", "combo/")) and not any(e[0] in ("special", "propel", "quick") for row in out[t]["rows"] for e in row.get("events", []))]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("image")
    parser.add_argument("work")
    parser.add_argument("--fighter", nargs="*")
    parser.add_argument("--only", nargs="*", default=[])
    parser.add_argument("--state", type=int)
    args = parser.parse_args()
    if args.state is not None:
        r = lab.Lab(args.image, args.work)
        return r.run(r.make(args.state, OPPONENT))
    jobs = [(args.image, args.work, name, args.only) for name in args.fighter or numbers()]
    with ProcessPoolExecutor(max_tasks_per_child=1) as pool:
        for name, silent in pool.map(fighter, jobs):
            print(name, "no move in" if silent else "", *silent, flush=True)


if __name__ == "__main__":
    main()
