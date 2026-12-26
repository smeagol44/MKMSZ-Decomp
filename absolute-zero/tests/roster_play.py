#!/usr/bin/env python3
"""Private: play every installed character without a window.

  roster_play.py PROBE MKMSZ.z64 PACKAGES moves|combos|random|places|rivals|around [ID ...]
      [--seed N] [--steps N] [--stages 0,1,2]

Inputs come from the packages themselves, so this works for any character.

moves   Enters each move at some distances from the first enemy. It has to start.
        Shows the most damage from its start on, or "-" if it isn't a strike.
combos  Enters each string of a character's combos close to the first enemy and
        looks for a timing at which every press hits.
random  Plays by chance: walks, jumps, attacks and all moves, also mirrored and
        in the air, on each stage. The program has to reach the last step, and
        without entering code that it doesn't know.
places  Picks something up, climbs a rope up and down, hangs from a ledge and
        balances on the post. He has to do the same as the game's own fighter at
        about the same time, show his own pictures for it and stand on the ground.
        Lists how many dots he was away from where the game's fighter does the same, and what he
        showed, in order. For standing: the lowest dot of each picture, down from the ground.
rivals  Stands in for Temple's Scorpion while the next one of the list fights
        him by chance. Both have to show their own pictures only.

around  Does each move with two enemies near, at a wall and at a ledge, also twice and
        four times. Afterwards the game's bodies have to push each other apart again
        (a move or a flight lets them pass), nobody may be lost, killed by his own
        landing or put behind the wall, and two who stand in each other have to part.
        Lists how often the move began in the eight scenes.

Exits with 1 if a move doesn't start (moves), a string can't be finished or a run ends early.
"""
import argparse
import concurrent.futures
import json
import os
import random
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

WAY = {"forward": 0x2000, "back": 0x8000, "up": 0x1000, "down": 0x4000}
BUTTON = {"high-punch": 0x10, "low-punch": 0x80, "high-kick": 0x20, "low-kick": 0x40, "block": 8, "run": 4}
HELD_WAY = {"away": 0x8000, "toward": 0x2000, "up": 0x1000, "down": 0x4000}
WAIT = 200  # the first inputs after a stage opens start no moves
STARTED = {"603", "60b"}
HELD = {"504"}  # an air throw of the older kind; a newer one is a move with a program
STOCK_WALK = 0x2ECC / (65536 / 24)  # dots of the game's own fighter in a step
STANDS = -4604  # where the first enemy waits
NEAR = (64, 72, 56, 78, 48)  # half dots between two whose blows make a string
SPACES = (7, 5, 9, 11, 13, 16)


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


class Player:
    def __init__(self, probe, image, folder, seed):
        self.probe, self.image, self.folder, self.seed = probe, image, folder, seed

    def run(self, name, tape, states, stage=0, more=()):
        """The lines of the states, and why the run isn't good, if it isn't."""

        with tempfile.TemporaryDirectory() as out:
            done = subprocess.run(
                [self.probe, self.image, "--stage", str(stage), "--seed", self.seed, "--options", "powers", "--character", str(self.folder / name),
                 "--run", ",".join(f"{steps}:{pad:x}" for steps, pad in tape), "--state", ",".join(map(str, states)), "--poses", str(WAIT), "--out", out, *more],
                capture_output=True, text=True, timeout=600)
        text = done.stdout + done.stderr
        lines = [line for line in done.stdout.splitlines() if " act " in line and " pose " not in line]
        if done.returncode or "unproven 0 missing 0" not in text:
            return lines, f"exit {done.returncode}: {text[-200:].strip()}"
        game = re.search(r"^(\d+) pose game.*", done.stdout, re.M)
        return lines, f"shows the game's own fighter: {game[0]}" if game else ""


def health(lines):
    found = [re.search(r"\[1 \S+ hp (\d+)", line) for line in lines]
    return [int(m[1]) for m in found if m]


def losses(lines):
    values = health(lines)
    return [a - b for a, b in zip(values, values[1:]) if a > b]


def pressed(command):
    keys = command.get("press", [])
    return sum(BUTTON[k] for k in (keys if isinstance(keys, list) else [keys]))


def entry(move, command, mirrored=False):
    """The input of a move."""

    tape, held = [], BUTTON[command["hold"]] if "hold" in command else 0
    if "release" in command:
        tape.append((move.get("held", 60) // 2 + 12, BUTTON[command["release"]]))
    if held:  # first, or he would jump
        tape.append((3, held))
    words = command.get("sequence", [])
    if words[:1] == ["up"] and not held:  # who doesn't guard would jump
        tape, words = tape + [(4, 8), (2, 8 | WAY["up"]), (1, 8), (1, 0)], words[1:]
    for word in words:
        pad = WAY[word]
        tape += [(2, (pad ^ 0xA000 if mirrored and pad & 0xA000 else pad) | held), (1, held)]
    if pressed(command):
        tape.append((3, pressed(command) | held))
    return tape


def walked(player, name, steps):
    """How long he walks as far as the game's own fighter in so many steps, and how long he waits before it to be there with him."""

    walk = round(steps * STOCK_WALK / read(player.folder / name / "character.json").get("walk", {}).get("forward", STOCK_WALK))
    return max(steps - walk, 0), walk


def length(tape):
    return sum(steps for steps, _ in tape)


def moves(player, name):
    good, lines = True, []
    for move in read(player.folder / name / "character.json")["moves"]:
        made = read(player.folder / name / "moves" / f"{move}.json")
        ways = [(walk, []) for walk in (344, 336, 320, 300, 326, 350, 354, 358, 346, 340, 348, 330)] + [(340, [(30, 0)])]
        if made.get("only_in_air"):
            ways = [(walk, [(3, 0x1000), (wait, 0)]) for wait in (18, 14, 3) for walk in (300, 330, 344, 350)]
        if "grab" in made:
            ways = [(walk, [(still, 0), (2, 0x1000), (wait, 0)]) for walk in (360, 370, 349, 368, 372, 366, 364, 356)
                    for still in (4, 1, 2) for wait in (4, 6, 8)]
        started, most, wrong = False, 0, ""
        for walk, before in ways:
            if started and most:
                break
            rest, walk = walked(player, name, walk)
            tape = [(WAIT + rest, 0), (walk, 0x2000), (0 if "grab" in made else 10, 0)] + before + entry(made, made["commands"][0])
            tape = [t for t in tape if t[0]]
            at = length(tape)
            states, fault = player.run(name, tape + [(100, 0)], range(at - 2, at + 98, 2))
            actions = [re.search(r" act (\S+)", s)[1] for s in states]
            ice = [int(re.search(r" mana (\d+)", s)[1]) for s in states]
            grabs = "grab" in made
            begun = [i for i, act in enumerate(actions) if act in (HELD | STARTED if grabs else STARTED)]
            if not begun and not grabs and not any(act in HELD for act in actions):
                begun = [i for i in range(1, len(ice)) if ice[i] < ice[i - 1]]  # some leave his action as it is
            if begun:  # damage before it is another attack's
                started = True
                most = max(most, sum(losses(states[max(begun[0] - 1, 0):])))
            wrong = wrong or fault
        good &= started and not wrong
        lines.append(f"{name}\t{move}\t{'started' if started else 'NOT STARTED'}\t{most or '-'}\t{wrong}")
    return good, lines


def combos(player, name):
    trees, lines, good = read(player.folder / name / "character.json").get("combos", {}), [], True

    def play(place, string):
        rest, walk = walked(player, name, 260)
        tape = [(WAIT + rest, 0), (walk, WAY["forward"]), (4, 0)]  # until the first enemy is there, who hasn't seen him
        first = length(tape) - 1
        put = ("--put", f"{first}:{STANDS - place}:0")
        for press, when, space in string:
            tape += [(2, BUTTON[press] | HELD_WAY.get(when, 0)), (space - 2, 0)]
        return losses(player.run(name, tape + [(50, 0)], range(first, length(tape) + 45), more=put)[0])

    def follow(place, options, string, said):
        nonlocal good
        for option in options:
            best = None
            for space in SPACES:
                now = string[:-1] + [string[-1][:2] + (space,), (option["press"], option.get("when", ""), 10)]
                hits = play(place, now)
                if best is None or len(hits) > len(best[1]):
                    best = now, hits
                if len(hits) >= len(now):
                    break
            now, hits = best
            text = f"{said}, {option['press']}" + (f" ({option['when']})" if "when" in option else "")
            whole = len(hits) >= len(now)
            good &= whole
            if whole and option.get("then"):
                follow(place, option["then"], now, text)
            else:
                lines.append(f"{name}\t{text}\t{len(hits)} of {len(now)}\t{hits}")

    for press, options in trees.items():
        if isinstance(options, list):
            # Where the first two blows are one string, whose second takes less, and nobody guards.
            second = (options[0]["press"], options[0].get("when", ""), 10)
            place = next((p for space in SPACES for p in NEAR if len(hits := play(p, [(press, "", space), second])) > 1 and 5 < hits[0] > hits[1]), NEAR[0])
            follow(place, options, [(press, "", 10)], press)
    return good, lines


def chance(player, name, stage, steps):
    rng, made = random.Random(f"{player.seed}{name}{stage}"), []
    for move in read(player.folder / name / "character.json")["moves"]:
        definition = read(player.folder / name / "moves" / f"{move}.json")
        made += [(definition, command) for command in definition["commands"]]
    tape = [(WAIT, 0)]
    while length(tape) < steps:
        x = rng.random()
        if x < 0.3:
            tape.append((rng.randint(5, 40), 0x2000 if rng.random() < 0.75 else 0x8000))
        elif x < 0.36:
            tape.append((rng.randint(5, 30), 0x2004))
        elif x < 0.44:
            tape += [(3, 0x1000 | (0x2000 if rng.random() < 0.6 else 0)), (rng.randint(1, 12), 0), (2, rng.choice([0x10, 0x20, 0x40, 0x80])), (rng.randint(4, 16), 0)]
        elif x < 0.6:
            for _ in range(rng.randint(1, 5)):
                tape += [(2, rng.choice([0x10, 0x20, 0x40, 0x80, 0x4010, 0x4020, 0x8020, 0x8040])), (rng.randint(1, 5), 0)]
        elif x < 0.64:
            tape.append((rng.randint(5, 20), 8))
        elif made:
            move, command = rng.choice(made)
            if move.get("only_in_air") or "grab" in move or rng.random() < 0.1:
                tape += [(3, 0x1000), (rng.randint(2, 10), 0)]
            tape += entry(move, command, rng.random() < 0.2) + [(rng.randint(2, 40), 0)]
    end = length(tape) - 1
    states, wrong = player.run(name, tape, [end], stage)
    return not wrong, [f"{name}\tstage {stage}\t{length(tape)} steps\t{wrong or 'good'}"]


# Where, what to put there, the input, from which step on, and which pictures belong to which action.
PLACES = {
    "pickup": (0, ["--put", "320:-3780:0"], "321:0,40:2,40:0", 322, {"30c": "pickup"}),
    "rope": (0, ["--put", "320:-3451:1923"], "350:0,60:1000,20:0,60:4000,1:0", 356, {"30a": "rope-climb"}),
    "ledge": (1, ["--put", "320:1700:29,345:1809:29"], "350:0,2:2000,24:3004,60:0,10:1000", 372, {"30f": "ledge-hang"}),
    "post": (0, ["--put", "320:940:0"], "350:0,{rest}:0,{walk}:2000,20:3000,20:0", 390, {"30d": "balance"}),
}
WALKED = 30  # steps of the game's own fighter on his way to the post
LATE, OFF = 10, 6  # so many steps and dots may he differ from the game's own fighter: a long arm reaches sooner


def told(player, name, where):
    """What is shown and done, step by step."""

    stage, setup, tape, since, _ = PLACES[where]
    who = ["--character", str(player.folder / name)] if name else []
    rest, walk = walked(player, name, WALKED) if name else (0, WALKED)
    tape = tape.format(rest=1 + rest, walk=walk)
    done = subprocess.run([player.probe, player.image, "--stage", str(stage), "--seed", player.seed, "--options", "powers", *who, *setup,
                           "--run", tape, "--poses", str(since)], capture_output=True, text=True, timeout=600)
    rows = [re.match(r"(\d+) pose (\S+) act (\S+) pad \S+ x (-?\d+) y (-?\d+)", line) for line in done.stdout.splitlines()]
    rows = [(int(m[1]), m[2], m[3], int(m[4]), int(m[5])) for m in rows if m]
    return rows, "" if not done.returncode and "unproven 0 missing 0" in done.stdout else f"exit {done.returncode}: {done.stderr[-200:].strip()}"


def acts(rows):
    out = []
    for step, _, act, x, y in rows:
        if not out or out[-1][1] != act:
            out.append((step, act, x, y))
    return out


def places(player, name):
    good, lines = True, []
    package = player.folder / name
    animations, origins = read(package / "animations.json"), read(package / "origins.json")["sprites"]
    for where, (*_, wanted) in PLACES.items():
        rows, wrong = told(player, name, where)
        mine, stock = acts(rows), acts(player.stock[where])
        for some in (mine, stock):  # whom an enemy hits in the end depends on a few dots
            while some and some[-1][1].startswith("5"):
                some.pop()
        if not wrong and any(shown == "game" for _, shown, *_ in rows):
            wrong = "shows the game's own fighter"
        if not wrong and [a[1] for a in mine] != [a[1] for a in stock]:
            wrong = f"does {' '.join(a[1] for a in mine)} and not {' '.join(a[1] for a in stock)}"
        for a, b in zip(mine, stock):
            if not wrong and (abs(a[0] - b[0]) > LATE or abs(a[3] - b[3]) > OFF or abs(a[2] - b[2]) > OFF):
                wrong = f"{a[1]} at step {a[0]}, {a[2:]} and not at {b[0]}, {b[2:]}"
        for act, animation in wanted.items():
            seen = {shown for _, shown, doing, *_ in rows if doing == act}
            his = {f if isinstance(f, str) else f.get("quick") for phase in animations.get(animation, []) for f in phase}
            if not wrong and not (seen & his):
                wrong = f"{act} shows {' '.join(sorted(seen))}"
        good &= not wrong
        act = next(iter(wanted))
        shown = [(step, what) for step, what, doing, *_ in rows if doing == act]
        shown = [what for i, (_, what) in enumerate(shown) if not i or what != shown[i - 1][1]]
        apart = max((max(abs(a[2] - b[2]), abs(a[3] - b[3])) for a, b in zip(mine, stock)), default=0)
        lines.append(f"{name}\t{where}\t{wrong or 'good'}\t{apart}\t{' '.join(shown)}")
    ground = read(package / "character.json").get("ground", 119)

    def lowest(sprite):
        return struct.unpack(">I", (package / "sprites" / f"{sprite}.png").read_bytes()[20:24])[0] - origins[sprite][1] - ground

    first = animations["stance"][0][0]
    feet = lowest(first)
    picks = [f if isinstance(f, str) else f.get("quick") for phase in animations["pickup"] for f in phase]
    picks = [f for f in dict.fromkeys(picks) if f in origins]
    good &= -6 <= feet <= 1
    lines.append(f"{name}\tstands\t{'good' if -6 <= feet <= 1 else 'BAD'}, {feet} (the game's own fighter: -3)\t0\t{' '.join(f'{f}:{lowest(f)}' for f in dict.fromkeys([first, *picks]))}")
    return good, lines


def rivals(player, name):
    """He stands in for Temple's Scorpion, against the next one in the list."""

    rng, tape = random.Random(f"{player.seed}{name}"), [(200, 0)]
    while length(tape) < player.steps:
        x = rng.random()
        if x < 0.45:
            tape.append((rng.randint(5, 60), rng.choice([0x8000, 0x8000, 0x2000])))
        elif x < 0.55:
            tape += [(3, rng.choice([0x1000, 0x9000, 0x3000])), (rng.randint(4, 14), 0), (2, rng.choice([0x20, 0x40])), (20, 0)]
        elif x < 0.6:
            tape.append((rng.randint(10, 40), 0x4000))
        else:
            tape += [(2, rng.choice([0x10, 0x20, 0x40, 0x80, 0x4010, 0x4010, 0x8010])), (rng.randint(3, 25), 0)]
    other = player.ids[(player.ids.index(name) + 1) % len(player.ids)]
    done = subprocess.run([player.probe, player.image, "--stage", "0", "--retry", "3", "--seed", player.seed, "--options", "powers",
                           "--character", str(player.folder / other), "--rival", str(player.folder / name),
                           "--run", ",".join(f"{s}:{p:x}" for s, p in tape), "--poses", "0", "--heal", "60"], capture_output=True, text=True, timeout=600)
    shown = re.findall(r"^\d+ rival (\S+) act (\S+)$", done.stdout, re.M)
    wrong = "" if not done.returncode and "unproven 0 missing 0" in done.stdout else f"exit {done.returncode}: {(done.stdout + done.stderr)[-200:].strip()}"
    if not wrong and any(what == "game" for what, _ in shown):
        wrong = f"shows the game's own fighter in {' '.join(sorted({act for what, act in shown if what == 'game'}))}"
    if not wrong and len({what for what, _ in shown}) < 10:
        wrong = "was hardly seen"
    if not wrong and re.search(r" pose game ", done.stdout):
        wrong = f"{other} shows the game's own fighter"
    return not wrong, [f"{name}\tagainst {other}\t{len({what for what, _ in shown})} pictures in {len({act for _, act in shown})} actions\t{wrong or 'good'}"]


PUSH_PAUSE = "802e83e0"  # half a word: for so many steps the game leaves bodies alone that are close
WALL, LEDGE = (9, -1090), (1, 730)  # stage and where he stands, in half dots
WALL_AT, REACH = -1251, 40  # a body may look into the wall as far as the game's own
PIT = 500  # deeper than this he has gone over the ledge, which is a death of the game's own; it takes enemies away sooner
SHARES = 20  # so many steps may two stand in each other: the game parts them slowly
THROWN = 64  # for so many steps bodies pass each other after a throw of the game's own
FREE = re.compile(r"[123]")  # actions of somebody who isn't in a move, a hit or a fall


def around_scene(player, name, move, scene):
    """How often the move began, and what is wrong."""

    kind, times, near, side = scene
    made = read(player.folder / name / "moves" / f"{move}.json")
    airborne = made.get("only_in_air") or "grab" in made
    before = [(3, 0x1000), (5, 0)] if airborne else []
    mirrored = kind == "wall"
    keys = before + entry(made, made["commands"][0], mirrored)
    # He has to have walked, or his first command counts for nothing.
    tape = [(350, 0), (8, 0x8000 if mirrored else 0x2000), (8, 0), (8, 0x2000 if mirrored else 0x8000), (30, 0)]
    since, foes = length(tape), []
    if kind == "crowd":
        stage, puts = 9, ["320:1560:0"]
    else:
        stage, at = WALL if mirrored else LEDGE
        puts = [f"320:{at if mirrored else 100}:0"]
        tape += [(4, 0x8000 if mirrored else 0x2000), (16, 0)]
    for i in range(times):
        start = length(tape) + 1
        if kind == "crowd":
            for when in (start + 1,) if airborne else (start + 1, start + 8 + length(keys)):  # on his level, so not while he jumps
                foes += [f"{when}:0:{near}", f"{when}:1:{side}"]
            tape += [(12, 0), *keys, (130 if i + 1 == times else 25, 0)]
        else:
            puts.append(f"{start}:{at}:0")
            foes.append(f"{start}:0:{near}")
            tape += [(8, 0), *keys, (110, 0)]
    steps = range(since, length(tape) - 1)
    more = ["--put", ",".join(puts), "--foe", ",".join(foes), "--heal", "5", "--dump", ",".join(f"{s}:{PUSH_PAUSE}=1" for s in steps)]
    done = subprocess.run([player.probe, player.image, "--stage", str(stage), "--seed", player.seed, "--options", "powers", "--character", str(player.folder / name),
                           "--run", ",".join(f"{s}:{pad:x}" for s, pad in tape), "--state", ",".join(map(str, steps)), *more], capture_output=True, text=True, timeout=600)
    if done.returncode or "unproven 0 missing 0" not in done.stdout:
        return 0, f"exit {done.returncode}: {(done.stdout + done.stderr)[-200:].strip()}"
    pauses = [int(line.strip()[:4], 16) for line in done.stdout.splitlines() if re.match(r"\s+[0-9a-f]{8}$", line)]
    rows = []
    for line in done.stdout.splitlines():
        if m := re.match(r"(\d+) stage \d+ act (\S+) x (-?\d+) y (-?\d+) hp (-?\d+)", line):
            rows.append((int(m[1]), m[2], int(m[3]), int(m[4]), int(m[5]),
                         [(int(x), int(hp), act, int(y)) for x, hp, act, y in re.findall(r"\[\d+ (-?\d+) hp (-?\d+) act (\w+) y (-?\d+)\]", line)]))
    if len(pauses) != len(rows) or not any(enemies for *_, enemies in rows):
        return 0, "no enemy was there"
    began = sum(b[1] in STARTED | HELD and a[1] not in STARTED | HELD for a, b in zip(rows, rows[1:]))
    quiet = shared = thrown = 0
    for pause, last, (step, act, x, y, hp, enemies) in zip(pauses, [rows[0], *rows], rows):
        free = FREE.match(act) or act == "0"
        quiet = quiet + 1 if free and all(FREE.match(e[2]) or e[2] == "0" for e in enemies) else 0
        thrown = THROWN if act in HELD else thrown - 1
        if quiet > 3 and pause and thrown < 0:
            return began, f"step {step}: bodies still pass each other"
        if y > PIT:
            break
        if not hp:
            return began, f"step {step}: he dies"
        if mirrored and min([x, *(e[0] for e in enemies)]) < WALL_AT - REACH:
            return began, f"step {step}: somebody is behind the wall"
        gone = [e for e in last[5] if e[1] > 0 and abs(e[0] - x) < 600 and e[3] < PIT / 2]
        if len(enemies) < len(last[5]) and len(gone) == len(last[5]):
            return began, f"step {step}: an enemy is lost"
        inside = [e for e in enemies if abs(e[0] - x) < 66 and abs(e[3] - y) < 20 and e[1] > 0 and FREE.match(e[2])]
        shared = shared + 1 if inside and free and not pause else 0
        if shared > SHARES:
            return began, f"step {step}: two stand in each other"
    return began, ""


def around(player, name):
    scenes = [("crowd", times, near, side) for near, side in ((100, 170), (90, -60), (260, 150)) for times in (1, 2)]
    scenes += [("wall", 4, -110, 0), ("ledge", 4, 120, 0)]
    good, lines = True, []
    for move in read(player.folder / name / "character.json")["moves"]:
        results = [around_scene(player, name, move, scene) for scene in scenes]
        wrong = [f"{scene[0]} {scene[1:]}: {fault}" for scene, (_, fault) in zip(scenes, results) if fault]
        good &= not wrong
        lines.append(f"{name}\t{move}\tbegan {' '.join(str(began) for began, _ in results)}\t{'; '.join(wrong) or 'good'}")
    return good, lines


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("probe")
    parser.add_argument("image")
    parser.add_argument("packages", type=Path)
    parser.add_argument("what", choices=("moves", "combos", "random", "places", "rivals", "around"))
    parser.add_argument("ids", nargs="*")
    parser.add_argument("--seed", default="abc")
    parser.add_argument("--steps", type=int, default=1500)
    parser.add_argument("--stages", default="0,1,2,3,4,5,8,9")
    args = parser.parse_args()
    ids = args.ids or sorted(p.parent.name for p in args.packages.glob("*/character.json"))
    player, good, count = Player(args.probe, args.image, args.packages, args.seed), 0, 0
    player.ids, player.steps = ids, args.steps
    if args.what == "places":
        player.stock = {where: told(player, "", where)[0] for where in PLACES}
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        if args.what == "random":
            jobs = [pool.submit(chance, player, i, int(s), args.steps) for i in ids for s in args.stages.split(",")]
        else:
            jobs = [pool.submit({"moves": moves, "combos": combos, "places": places, "rivals": rivals, "around": around}[args.what], player, i) for i in ids]
        for job in jobs:
            fine, lines = job.result()
            good, count = good + fine, count + 1
            print(*lines, sep="\n", flush=True)
    print(f"{good} of {count} good")
    return good != count


if __name__ == "__main__":
    sys.exit(main())
