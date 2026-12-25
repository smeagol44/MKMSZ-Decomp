#!/usr/bin/env python3
"""Private: play every installed character without a window.

  roster_play.py PROBE MKMSZ.z64 PACKAGES moves|combos|random [ID ...]
      [--seed N] [--steps N] [--stages 0,1,2]

Inputs come from the packages themselves, so this works for any character.

moves   Enters each move at some distances from the first enemy. It has to start.
        Shows the most damage from its start on, or "-" if it isn't a strike.
combos  Enters each string of a character's combos close to the first enemy and
        looks for a timing at which every press hits.
random  Plays by chance: walks, jumps, attacks and all moves, also mirrored and
        in the air, on each stage. The program has to reach the last step, and
        without entering code that it doesn't know.

Exits with 1 if a move doesn't start, a string can't be finished or a run ends early.
"""
import argparse
import concurrent.futures
import json
import os
import random
import re
import subprocess
import sys
import tempfile
from pathlib import Path

WAY = {"forward": 0x2000, "back": 0x8000, "up": 0x1000, "down": 0x4000}
BUTTON = {"high-punch": 0x10, "low-punch": 0x80, "high-kick": 0x20, "low-kick": 0x40, "block": 8, "run": 4}
HELD_WAY = {"away": 0x8000, "toward": 0x2000, "up": 0x1000, "down": 0x4000}
WAIT = 200  # the first inputs after a stage opens start no moves
STARTED = {"603", "60b"}
HELD = {"504"}  # an air throw
# Steps of walking, waiting and walking again that end close to the first enemy while he can be hit.
CLOSE = ((342, 12, 5), (346, 48, 7))
SPACES = (7, 5, 9, 11, 13, 16)


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


class Player:
    def __init__(self, probe, image, folder, seed):
        self.probe, self.image, self.folder, self.seed = probe, image, folder, seed

    def run(self, name, tape, states, stage=0):
        """The lines of the states, and why the run isn't good, if it isn't."""

        with tempfile.TemporaryDirectory() as out:
            done = subprocess.run(
                [self.probe, self.image, "--stage", str(stage), "--seed", self.seed, "--options", "powers", "--character", str(self.folder / name),
                 "--run", ",".join(f"{steps}:{pad:x}" for steps, pad in tape), "--state", ",".join(map(str, states)), "--out", out],
                capture_output=True, text=True, timeout=600)
        text = done.stdout + done.stderr
        lines = [line for line in done.stdout.splitlines() if " act " in line]
        if done.returncode or "unproven 0 missing 0" not in text:
            return lines, f"exit {done.returncode}: {text[-200:].strip()}"
        return lines, ""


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
    for word in command.get("sequence", []):
        pad = WAY[word]
        tape += [(2, pad ^ 0xA000 if mirrored and pad & 0xA000 else pad), (1, 0)]
    if held:
        tape.append((3, held))
    if pressed(command):
        tape.append((3, pressed(command) | held))
    return tape


def length(tape):
    return sum(steps for steps, _ in tape)


def moves(player, name):
    good, lines = True, []
    for move in read(player.folder / name / "character.json")["moves"]:
        made = read(player.folder / name / "moves" / f"{move}.json")
        ways = [(walk, []) for walk in (344, 336, 320, 300, 326, 350, 354, 358)] + [(340, [(30, 0)])]
        if made.get("only_in_air"):
            ways = [(walk, [(3, 0x1000), (wait, 0)]) for wait in (18, 14, 3) for walk in (300, 330, 344, 350)]
        if "grab" in made:
            ways = [(360, [(4, 0), (2, 0x1000), (wait, 0)]) for wait in (4, 6, 8)]
        started, most, wrong = False, 0, ""
        for walk, before in ways:
            if started and most:
                break
            tape = [(WAIT, 0), (walk, 0x2000), (0 if "grab" in made else 10, 0)] + before + entry(made, made["commands"][0])
            tape = [t for t in tape if t[0]]
            at = length(tape)
            states, fault = player.run(name, tape + [(100, 0)], range(at - 2, at + 98, 2))
            actions = [re.search(r" act (\S+)", s)[1] for s in states]
            ice = [int(re.search(r" mana (\d+)", s)[1]) for s in states]
            grabs = "grab" in made
            begun = [i for i, act in enumerate(actions) if act in (HELD if grabs else STARTED)]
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
        tape = [(WAIT, 0), (place[0], 0x2000), (place[1], 0), (place[2], 0x2000), (1, 0)]
        first = length(tape) - 4
        for press, when, space in string:
            tape += [(2, BUTTON[press] | HELD_WAY.get(when, 0)), (space - 2, 0)]
        return losses(player.run(name, tape + [(50, 0)], range(first, length(tape) + 45))[0])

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
            place = next((p for p in CLOSE if play(p, [(press, "", 10)]) and max(play(p, [(press, "", 10)])) > 5), CLOSE[0])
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


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("probe")
    parser.add_argument("image")
    parser.add_argument("packages", type=Path)
    parser.add_argument("what", choices=("moves", "combos", "random"))
    parser.add_argument("ids", nargs="*")
    parser.add_argument("--seed", default="abc")
    parser.add_argument("--steps", type=int, default=1500)
    parser.add_argument("--stages", default="0,1,2,3,4,5,8,9")
    args = parser.parse_args()
    ids = args.ids or sorted(p.parent.name for p in args.packages.glob("*/character.json"))
    player, good, count = Player(args.probe, args.image, args.packages, args.seed), 0, 0
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        if args.what == "random":
            jobs = [pool.submit(chance, player, i, int(s), args.steps) for i in ids for s in args.stages.split(",")]
        else:
            jobs = [pool.submit(moves if args.what == "moves" else combos, player, i) for i in ids]
        for job in jobs:
            fine, lines = job.result()
            good, count = good + fine, count + 1
            print(*lines, sep="\n", flush=True)
    print(f"{good} of {count} good")
    return good != count


if __name__ == "__main__":
    sys.exit(main())
