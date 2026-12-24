#!/usr/bin/env python3
"""Private: the same input to two versions of the characters, step by step.

One side is `probe` of commit 156ea5e with its compiled fighters, the other one
this version's with their packages.

  parity.py OLD_PROBE PROBE MKMSZ.z64 MKT.z64 PACKAGES [CASES.tsv]
      [--random FIRST LAST STAGE] [--steps N] [--padded] [--find] [--only TEXT]

CASES.tsv (docs/campaigns/soul/soul1/moves.tsv) has an input for each move
against an enemy who is hit, guards or is missed, with the outcome and a digest
that a replay has to reproduce. An input counts only if the move really starts.
The enemies of the first stage never guard against these moves on their own, so
a guard is staged: the enemy's action is set to the game's own guard (0x700)
from the first step in the column "guard" to the last one, in both versions.
--find looks for such inputs and writes the file to the standard output.
--random plays by chance instead, with the seeds FIRST to LAST - 1.
--padded is a control: it gives Cyber Smoke's pictures the blank columns and
rows of the old importer, in a copy of the package (needs Pillow).

Compared are, at every step: the line of the state (health, mana, lives, the
player's action and both fighters' health), and 30 places of the game's actor
pool with position, speed, clock, flags and kind. Left out are the words that
hold addresses or numbers of loaded pictures and animations (LEFT_OUT): each
version builds its own tables. Both get the Trilogy image, which also brings
"Toasty!" and the voices, so these extras are the same on both sides.
"""
import argparse
import concurrent.futures
import hashlib
import json
import os
import random
import re
import shutil
import subprocess
import sys
import tempfile

NUMBER = {"sektor": 1, "reptile": 2, "rayden": 3, "cyber-smoke": 4}
FORWARD, BACK, UP, DOWN = 0x2000, 0x8000, 0x1000, 0x4000
HIGH_PUNCH, LOW_PUNCH, HIGH_KICK, LOW_KICK, BLOCK, RUN = 0x10, 0x80, 0x20, 0x40, 8, 4
# Directions first, then what is pressed last; or the input itself.
MOVES = {
    "sektor": {
        "double-missile": ((BACK, BACK, FORWARD), LOW_PUNCH), "homing-missile": ((FORWARD, DOWN, BACK), HIGH_PUNCH),
        "straight-missile": ((FORWARD, FORWARD), LOW_PUNCH), "teleport-uppercut": ((FORWARD, FORWARD), LOW_KICK)},
    "reptile": {
        "acid-spit": ((FORWARD, FORWARD), HIGH_PUNCH), "elbow-dash": ((BACK, FORWARD), LOW_KICK),
        "fast-forceball": ((FORWARD, FORWARD), HIGH_PUNCH | LOW_PUNCH), "invisibility": ((UP, DOWN), HIGH_KICK),
        "slow-forceball": ((BACK, BACK), HIGH_PUNCH | LOW_PUNCH)},
    "rayden": {
        "lightning": ((DOWN, FORWARD), LOW_PUNCH), "reverse-lightning": ((DOWN, BACK), LOW_PUNCH),
        "shocker": [(72, FORWARD | HIGH_PUNCH)], "teleport": ((DOWN, UP), 0), "torpedo": ((BACK, BACK, FORWARD), 0)},
    "cyber-smoke": {
        "air-throw": [(2, UP), (8, 0), (3, BLOCK)], "invisibility": ((UP, UP), RUN, BLOCK),
        "spear": ((BACK, BACK), LOW_PUNCH), "teleport-uppercut": ((FORWARD, FORWARD), LOW_KICK)},
}
POOL, PLACES, SIZE = 0x8010BD20, 30, 0x118
LEFT_OUT = {0x68, 0x6C, 0x70, 0x74, 0x84, 0x9C, 0x108, 0x10C, 0x114}
BLOCKED = 0x802ECD88  # the last contact was blocked
STARTED = {"603", "60b"}  # the player's action in a special move, and in one from the air
THROWN = {"504"}          # and in Cyber Smoke's throw, which has no action before it holds someone
CONTROLLERS, CONTROLLER = 0x80111EAC, 0x720  # the list's head, the size of one: timer and action at 0x6A8, slot at 0x6D8
TOUCHLESS = {"invisibility", "teleport"}
FIRST = 200           # special moves don't start in the first steps of a stage


def turned(pad):
    return pad & ~(FORWARD | BACK) | (BACK if pad & FORWARD else 0) | (FORWARD if pad & BACK else 0)


def move(fighter, name, left=False):
    what = MOVES[fighter][name]
    if isinstance(what, list):
        return [(n, turned(p) if left else p) for n, p in what]
    keys, last, held = (*what, 0)[:3]
    out = []
    for i, key in enumerate(keys):
        out.append((2, (turned(key) if left else key) | held))
        if last or i < len(keys) - 1:
            out.append((1, held))
    return out + ([(3, last | held)] if last else [])


def text(tape):
    return ",".join(f"{n}:{pad:x}" for n, pad in tape)


def steps_of(tape):
    return sum(int(part.split(":")[0]) for part in tape.split(","))


def chance(fighter, seed, length):
    """Moves, steps, blows, blocks and jumps, drawn from the seed."""
    r, tape, total = random.Random(seed), [(FIRST, 0)], FIRST
    while total < length:
        k = r.random()
        if k < .33:
            name = r.choice(list(MOVES[fighter]))
            left = r.random() < .35
            part = move(fighter, name, left) + [(r.choice((5, 20, 40)), 0)]
        elif k < .55:
            part = [(r.randint(10, 60), r.choice((FORWARD, FORWARD, FORWARD, BACK, FORWARD | RUN)))]
        elif k < .75:
            part = []
            for _ in range(r.randint(1, 6)):
                part += [(2, r.choice((HIGH_PUNCH, LOW_PUNCH, HIGH_KICK, LOW_KICK))), (r.randint(1, 8), 0)]
        elif k < .85:
            part = [(r.randint(5, 30), r.choice((BLOCK, BLOCK, BLOCK | DOWN))), (5, 0)]
        elif k < .93:
            part = [(3, r.choice((UP, UP | FORWARD, UP | BACK))), (r.randint(3, 12), 0),
                    (3, r.choice((HIGH_PUNCH, HIGH_KICK, LOW_KICK, LOW_PUNCH, BLOCK))), (20, 0)]
        else:
            part = [(12, DOWN), (3, DOWN | r.choice((HIGH_PUNCH, HIGH_KICK, LOW_KICK, LOW_PUNCH))), (12, 0)]
        tape += part
        total += sum(n for n, _ in part)
    return text(tape)


class NoEnd(Exception):
    """A run that hangs, as the drawing of 156ea5e can (see the report)."""


class Side:
    def __init__(self, a, old):
        self.a, self.old = a, old

    def command(self, fighter, tape, stage):
        a = self.a
        who = ["--fighter", str(NUMBER[fighter])] if self.old else ["--character", os.path.join(a.packages, fighter)]
        return [a.old if self.old else a.new, a.rom, "--stage", str(stage), "--seed", "abc", "--options", "powers", "--donor", a.mkt,
                "--run", tape] + who

    def enemy(self, fighter, tape, step):
        """The first enemy's controller. Its place depends on the fighter."""
        near = [0x800F9880 + i * CONTROLLER for i in range(-32, 32)]
        dump = ",".join(f"{step}:{at:x}=1" for at in [CONTROLLERS] + [n + o for n in near for o in (0, 0x6D8)])
        lines = subprocess.run(self.command(fighter, tape, 0) + ["--dump", dump], capture_output=True, text=True, timeout=120).stdout
        head, *rest = (int(w, 16) for w in re.findall(r"^    ([0-9a-f]{8})$", lines, re.M))
        after, slot = dict(zip(near, rest[::2])), dict(zip(near, rest[1::2]))
        while head and slot[head] >> 16 != 2:
            head = after[head]
        return head

    def play(self, fighter, tape, steps, stage, guard=""):
        words = SIZE // 4 * PLACES
        dump = ",".join(f"{s}:{POOL:x}={words},{s}:{BLOCKED:x}=1" for s in steps)
        run = self.command(fighter, tape, stage) + ["--state", ",".join(map(str, steps)), "--dump", dump]
        if guard:
            first, last = map(int, guard.split("-"))
            enemy = self.enemy(fighter, tape, first)
            run += ["--set", ",".join(f"{s}:{enemy + 0x6A8:x}=700" for s in range(first, last + 1))]
        try:
            done = subprocess.run(run, capture_output=True, text=True, timeout=120)
        except subprocess.TimeoutExpired:
            raise NoEnd("the old version" if self.old else "this version") from None
        if done.returncode:
            sys.exit(done.stdout[-300:] + done.stderr[-300:])
        lines = done.stdout.splitlines()
        states = [line for line in lines if re.match(r"\d+ stage", line)]
        data = [int(w, 16) for line in lines if re.match(r"\s+[0-9a-f]{8}(\s|$)", line) for w in line.split()]
        out = []
        for i, state in enumerate(states):
            pool = data[i * (words + 1):(i + 1) * (words + 1)]
            kept = [w for j, w in enumerate(pool[:words]) if j * 4 % SIZE not in LEFT_OUT]
            out.append((state, kept, pool[words] >> 16))
        if len(out) != len(steps):
            sys.exit(f"{len(out)} of {len(steps)} steps: {lines[-1]}")
        return out


def digest(played):
    d = hashlib.sha256()
    for state, pool, _ in played:
        d.update(state.encode())
        d.update(b"".join(w.to_bytes(4, "big") for w in pool))
    return d.hexdigest()[:16]


def outcome(name, played):
    """What the move did and in which step, or None if the input didn't start it."""
    actions = [re.search(r"act (\w+)", line)[1] for line, _, _ in played]
    begun = next((i for i, action in enumerate(actions) if action in (THROWN if name == "air-throw" else STARTED)), None)
    if begun is None:
        return None, 0
    if name in TOUCHLESS:
        return "done", begun
    if name == "air-throw":
        return "hit", begun
    enemies = [re.search(r"\[(\d+) \S+ hp (\d+)", line) for line, _, _ in played]
    kind = enemies[begun] and enemies[begun][1]
    for i in range(max(begun, 1), len(played) - 1):  # the memory is read before a step, the state after it
        if played[i + 1][2] and not played[i][2]:
            return "guard", i
        now, before = enemies[i], enemies[i - 1]
        if now and before and now[1] == before[1] == kind and int(now[2]) < int(before[2]):
            return "hit", i
    return "miss", begun


def window(fighter, name, tape):
    """From the first input of the move to 150 steps later."""
    total = steps_of(tape)
    return list(range(total - 150 - sum(n for n, _ in move(fighter, name)), total))


def compare(a, fighter, tape, steps, stage=0, guard=""):
    old, new = (Side(a, k).play(fighter, tape, steps, stage, guard) for k in (True, False))
    bad = [s for s, x, y in zip(steps, old, new) if x[:2] != y[:2]]
    return old, new, bad


def find(a):
    """The first input for each outcome of a move, from many approaches."""
    print("fighter\tmove\toutcome\tsteps\tdigest\tguard\tinput")
    side, approaches = Side(a, False), [0, *range(300, 500, 20)]

    def show(fighter, name, what, played, guard, tape):
        print(fighter, name, what, len(played), digest(played), guard, tape, sep="\t", flush=True)

    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        for fighter, moves in MOVES.items():
            for name in moves:
                if a.only not in f"{fighter}/{name}":
                    continue
                seen, wanted = {}, {"done"} if name in TOUCHLESS else {"hit"} if name == "air-throw" else {"hit", "miss"}
                for wait in range(4, 200, 7):
                    tapes = [text([(FIRST, 0)] + ([(walk, FORWARD)] if walk else []) + [(wait, 0)] + move(fighter, name) + [(150, 0)])
                             for walk in approaches]
                    for tape, played in zip(tapes, pool.map(lambda t: side.play(fighter, t, window(fighter, name, t), 0), tapes)):
                        what, step = outcome(name, played)
                        if what:
                            seen.setdefault(what, (tape, played, step))
                    if wanted <= set(seen):
                        break
                for what, (tape, played, step) in sorted(seen.items()):
                    show(fighter, name, what, played, "", tape)
                if "hit" in seen and "guard" not in seen and name != "air-throw":
                    tape, _, step = seen["hit"]
                    steps = window(fighter, name, tape)
                    guard = f"{steps[0]}-{steps[step]}"
                    played = side.play(fighter, tape, steps, 0, guard)
                    show(fighter, name, outcome(name, played)[0], played, guard, tape)


def padded(packages, folder):
    """A copy of Cyber Smoke whose pictures are as large as in the old version.

    Its recipe put up to three blank columns and rows before a picture, so that
    more of its blocks repeat and pack better. The game measures them too.
    """
    from PIL import Image
    here = os.path.dirname(os.path.abspath(__file__))
    old = subprocess.run(["git", "-C", here, "show", "156ea5e:absolute-zero/randomizer/fighters/cyber_smoke.inc"],
                         capture_output=True, text=True, check=True).stdout
    rows = old[old.index("_frames[] = {"):].split("\n};")[0]
    blank = {int(r[0], 16): (int(r[1]), int(r[2])) for r in re.findall(r"\{(0x\w+), 0x0, \d+, (\d+), (\d+), ", rows)}
    with open(os.path.join(here, "../soul/fighters/cyber-smoke/import.json"), encoding="utf-8") as f:
        sprites = json.load(f)["sprites"]
    to = os.path.join(folder, "cyber-smoke")
    shutil.copytree(os.path.join(packages, "cyber-smoke"), to)
    with open(os.path.join(to, "origins.json"), encoding="utf-8") as f:
        origins = json.load(f)
    for name, plan in sprites.items():
        left, top = blank[int(plan["frame"], 16)]
        path = os.path.join(to, "sprites", name + ".png")
        picture = Image.open(path)
        larger = Image.new("P", (picture.width + left, picture.height + top), 0)
        larger.putpalette(picture.getpalette())
        larger.paste(picture, (left, top))
        larger.save(path, **{k: v for k, v in picture.info.items() if k == "transparency"})
        x, y = origins["sprites"][name]
        origins["sprites"][name] = [x + left, y + top]
    with open(os.path.join(to, "origins.json"), "w", encoding="utf-8") as f:
        json.dump(origins, f)


def main():
    p = argparse.ArgumentParser()
    for name in ("old", "new", "rom", "mkt", "packages"):
        p.add_argument(name)
    p.add_argument("cases", nargs="?")
    p.add_argument("--random", nargs=3, type=int)
    p.add_argument("--steps", type=int, default=1500)
    p.add_argument("--find", action="store_true")
    p.add_argument("--only", default="")
    p.add_argument("--padded", action="store_true")
    a = p.parse_args()
    if a.padded:
        with tempfile.TemporaryDirectory() as folder:
            padded(a.packages, folder)
            a.packages, a.only = folder, "cyber-smoke"
            return play(a)
    return play(a)


def play(a):
    if a.find:
        return find(a)
    if a.random:
        jobs = [(f, "random", str(seed), chance(f, seed, a.steps), a.random[2], None, "")
                for f in MOVES if a.only in f for seed in range(*a.random[:2])]
    else:
        rows = [line.rstrip("\n").split("\t") for line in open(a.cases, encoding="utf-8")][1:]
        jobs = [(f, m, what, tape, 0, value, guard) for f, m, what, _, value, guard, tape in rows if a.only in f"{f}/{m}"]

    def one(job):
        fighter, name, what, tape, stage, value, guard = job
        steps = list(range(FIRST + 5, steps_of(tape), 5)) if a.random else window(fighter, name, tape)
        try:
            old, new, bad = compare(a, fighter, tape, steps, stage, guard)
        except NoEnd as side:
            return True, f"{fighter}\t{name}\t{what}\t{len(steps)} steps\t-\t-\t-\t{side} never ends"
        wrong = value and (digest(old) != value or digest(new) != value or outcome(name, new)[0] != what)
        note = f"first at step {bad[0]}" if bad else "not as recorded" if wrong else "equal"
        return bool(bad or wrong), f"{fighter}\t{name}\t{what}\t{len(steps)} steps\t{len(bad)} different\t{digest(old)}\t{digest(new)}\t{note}"

    failed = 0
    with concurrent.futures.ThreadPoolExecutor(max(os.cpu_count() // 2, 1)) as pool:
        for wrong, line in pool.map(one, jobs):
            failed += wrong
            print(line, flush=True)
    print(f"{len(jobs)} inputs, {failed} differ")
    return failed != 0


if __name__ == "__main__":
    sys.exit(main())
