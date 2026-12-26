"""Private. Run the production stage and SOUL import, with the regular probe.

    python3 disarm.py BUILD/probe MKMSZ.z64 CHARACTERS

The Temple Jax cases have no fixture writes. Start at checkpoint 2, walk
left into the monk's attack range, then make five-tick button intervals.
Water and Prison use --put once to isolate distance from currents or guards.
Jade's Temple control moves the enemy once. No edits to health, RNG or rules.
Fortress uses a test seed to put an armed guard at the entrance and the
same approach in Story against the unarmed guard. Both use only pad input.
Run again with BYWARD_THREADS=off for the non-threaded guest path.
"""
from concurrent.futures import ThreadPoolExecutor
from itertools import product
from pathlib import Path
import re
import subprocess
import sys

HP, HK, LP, DOWN = 0x10, 0x20, 0x80, 0x4000
LEFT, RIGHT = 0x8000, 0x2000
# Stage, retry point, approach, ticks, optional position, armed and next kind.
SCENES = {
    "Temple": (0, 2, LEFT, 177, None, 2, 1),
    "Water": (2, 0, RIGHT, 118, (-4335, 7114), 5, 26),
    "Prison": (4, 2, RIGHT, 70, (2617, 192), 21, 21),
    "Fortress": (9, 0, RIGHT, 106, None, 15, 14),
}


def strings(away):
    return ((HP, HP, LP, LP, away | HP),
            (HK, HK, away | HK),
            (HK, HK, DOWN | HP, HP, LP, LP, away | HP))


def check(case):
    scene, story, index = case
    stage, retry, direction, walk, place, armed, after = SCENES[scene]
    seed, options = "abc", "tale" if story else "none"
    if scene == "Fortress":
        if story:
            armed = after
        else:
            seed, options = "hotfix-1034", "enemies,powers"
    fighter = "jade" if index == 3 else "jax"
    if fighter == "jade" and scene == "Temple":
        walk = 110
    combo = ((HP, HP, DOWN | LP, DOWN | HP) if fighter == "jade" else
             strings(RIGHT if direction == LEFT else LEFT)[index])
    settle = 6 if place or fighter == 'jade' else 4
    first = 180 + walk + settle
    runs = [(180, 0), (walk, direction), (settle, 0)]
    for j, pad in enumerate(combo):
        runs.extend([(2, pad), (5 if fighter == "jade" and j == 2 else 3, 0)])
    runs.append((110, 0))
    total = sum(n for n, _ in runs)
    cmd = [probe, rom, "--stage", str(stage), "--retry", str(retry),
           "--seed", seed, "--options", options,
           "--character", str(roster / fighter),
           "--run", ",".join(f"{n}:{pad:x}" for n, pad in runs),
           "--state", ",".join(map(str, range(first - 2, total)))]
    cmd += ["--debris", cmd[-1]]
    if scene == "Fortress":
        cmd += ["--difficulty", "4", "--lives", "10"]
    if place:
        cmd += ["--put", f"{first - 1}:{place[0]}:{place[1]}"]
    elif fighter == "jade" and scene == "Temple":
        cmd += ["--foe", f"{first - 1}:0:-64"]
    result = subprocess.run(cmd, text=True, capture_output=True, timeout=40)
    label = f"{scene} {'Story' if story else 'Randomizer'} {fighter} {index % 3 + 1}"
    if result.returncode:
        return f"{label} failed ({result.returncode}) {result.stderr.strip()}"
    rows = re.findall(r"^(\d+) stage .*?act (\w+) .*?\[(\d+) -?\d+ hp (-?\d+) act (\w+) y (-?\d+)\]",
                      result.stdout, re.M)
    kinds = list(dict.fromkeys(int(r[2]) for r in rows))
    hp = [int(r[3]) for r in rows]
    hits = sum(a > b for a, b in zip(hp, hp[1:]))
    expected = [armed] if armed == after else [armed, after]
    # A high launch can carry the enemy past the last punch. Require
    # contact up to and including that launch, and keep the kick control.
    required = len(combo) - (index in (0, 2))
    debris = [int(n) for n in re.findall(r"^\d+ debris (\d+)$", result.stdout, re.M)]
    transitions = [b for a, b in zip(debris, debris[1:]) if a != b]
    if not debris or debris[0] or transitions != ([] if armed == after else [1, 0]):
        return f"{label} unexpected detached part transitions {transitions}"
    height = [int(r[5]) for r in rows]
    if (armed != after or scene == "Fortress") and (not height or min(height) >= height[0] or height[-1] != height[0]):
        return f"{label} missing launch or landing"
    if scene == "Fortress":
        # Only string two takes the ordinary disarming kick path.
        flight = [(int(r[2]), int(r[5])) for r in rows if r[4] == "503" and int(r[5]) < 0]
        # A recording ending on the first airborne tick must still agree
        # with the pre-fix simulation. Drop once, on the next frame read.
        start = [(14, -20)] if index == 1 else [(armed, -25), (14, -46)]
        if flight[:len(start)] != start or min(height) != (-80 if index == 1 else -117):
            return f"{label} wrong airborne reaction {flight[:2]}"
    if (kinds != expected or hits < required or not any(r[1] == "116" for r in rows)
            or f"steps {total} " not in result.stdout or "missing 0" not in result.stdout):
        return f"{label} unexpected {kinds}, {hits} blows, {list(dict.fromkeys(hp))}"
    if case == ("Temple", True, 0):
        # A corrupt non-sentinel slot must still fail, at the actual access.
        bad = subprocess.run(cmd + ["--set", "380:8021b988=10000000"],
                             text=True, capture_output=True, timeout=40)
        if bad.returncode != 1 or "address 9021b910" not in bad.stderr:
            return f"{label} lost invalid descriptor fault"
    if case == ("Fortress", False, 0):
        # Keep the retail slot offset, change its first word in the test
        # machine. A different bad descriptor must still fault.
        bad = subprocess.run(cmd + ["--set", "300:8026b924=10000000"],
                             text=True, capture_output=True, timeout=40)
        if bad.returncode != 1 or "address 9026b4b0" not in bad.stderr:
            return f"{label} lost invalid descriptor fault"
    return None


if __name__ == "__main__":
    probe, rom, roster = map(Path, sys.argv[1:])
    probe = probe.resolve()
    cases = list(product(SCENES, (True, False), range(3)))
    cases.extend(product(("Temple", "Water", "Fortress"), (True, False), [3]))
    with ThreadPoolExecutor(4) as workers:
        failures = [error for error in workers.map(check, cases) if error]
    print(*failures, sep="\n")
    print(f"{len(cases) - len(failures)} of {len(cases)} disarm scenes passed")
    sys.exit(bool(failures))
