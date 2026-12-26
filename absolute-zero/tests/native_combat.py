"""Local, no fixtures. python3 tests/native_combat.py BUILD/probe USA-0.z64 [--full]

The default covers the two reported failures, the floor, and one live
contact per native command. --full adds the playable roster, both sides
of every special against every victim, blocked, repeated, mirror and
seeded mixed inputs. --pad2 is the probe's existing private test feed.
"""
from concurrent.futures import ThreadPoolExecutor
from itertools import cycle, islice
import os
import random
import re
import subprocess
import sys

PROBE, ROM = sys.argv[1:3]
ROSTER = (0, 1, 3, 4, 9, 10, 11, 12, 13, 14, 17, 18, 19, 20, 26, 27, 28, 29)
KEYS = (0x14, 0x84, 0x24, 0x44, 0x2014, 0x2084)
# Observed HP lost by Monk with Normal meters, 65 units at tick 60.
# Zeroes have a separate effect check. Cue IDs are game events, no audio.
MOVES = {
    9: ((29, 411), (32, 489)),
    11: ((22, 194), (22, 194), (30, 324), (32, 179)),
    12: ((32, 196), (30, 198), (40, 101), (0, 197)),
    13: ((18, 210), (18, 211)),
    14: ((18, 401), (18, 401)),
    17: ((8, 447), (15, 446)),
    19: ((11, 205), (20, 396), (20, 348), (32, 205)),
    27: ((28, 19), (18, 387), (20, 333), (0, 363), (0, 452), (0, 364)),
    28: ((18, 489), (32, 207), (32, 211), (22, 368), (32, 212), (18, 368)),
    29: ((36, 360), (28, 359), (36, 358)),
}
STATE = re.compile(r"^(\d+) stage 0 act (\w+) x (-?\d+) y (-?\d+) hp (\d+).*? lock \d+"
                   r" \[(\d+) (-?\d+) hp (\d+) act (\w+) y (-?\d+)\]$", re.M)


def tape(seq):
    return ",".join(f"{ticks}:{pad:x}" for ticks, pad in seq)


def run(hero, enemy, seq, samples, behavior=0, *, distance=0, other=None, normal=False):
    args = [PROBE, ROM, "--training", f"{hero:x}:{enemy:x}:{behavior}",
            "--state", ",".join(map(str, samples)), "--run", tape(seq)]
    if distance:
        args += ["--foe", f"60:0:{distance}"]
    if other:
        args += ["--pad2", tape(other)]
    if normal:
        args += ["--meters", "1:1:1", "--listen", "1"]
    p = subprocess.run(args, text=True, capture_output=True, timeout=45)
    assert p.returncode == 0 and "unproven 0 missing 0" in p.stdout, (p.stderr[:300], p.stdout[-250:])
    assert f"steps {sum(t for t, _ in seq)} " in p.stdout
    states = {int(i): row for i, *row in STATE.findall(p.stdout)}
    return states, p.stdout


def check_move(hero, index):
    damage, sound = MOVES[hero][index]
    lift = (hero, index) == (27, 3)
    distance = 255 if lift else 65
    states, out = run(hero, 1, [(70, 0), (2, KEYS[index]), (278, 0)], [69, 74, 100, 340],
                      normal=True, distance=distance)
    start, end = states[69], states[340]
    assert states[74][0] in ("603", "504", "20f", "1d", "21", "10e"), states
    assert f" sound {sound}\n" in out and start[3] == end[3], out
    assert int(start[6]) - int(end[6]) == damage, states
    assert end[0] == end[7] == "303" and end[2] == end[8] == "0", states
    if lift:
        assert states[100][7] == "61e" and int(states[100][8]) < -100, states
    elif (hero, index) == (27, 5):
        assert int(end[5]) < int(start[5]) and "xp 7355" in out, states
    elif not damage:
        assert int(start[1]) < int(start[5]) and int(end[1]) > int(end[5]), states


def matrix(kind, index, victim, rival):
    # A whiff or immunity is permitted. Check both bodies after release,
    # then ask the attacker to jump. Staff Monk may have lost his weapon.
    a, b = (victim, kind) if rival else (kind, victim)
    key = KEYS[index] + (0x6000 if rival and index >= 4 else 0)
    distance = 250 if (kind, index) == (27, 3) else (65, 80, 75, 105, 150, 240)[index]
    press = [(70, 0), (2, key), (265, 0), (4, 0x1000), (100, 0)]
    states, _ = run(a, b, [(441, 0)] if rival else press, [74, 315, 352, 423],
                    distance=distance, other=press if rival else None)
    attack = 7 if rival else 0
    assert states[74][attack] not in ("303", "305") and states[352][attack] == "30a", states
    for i in (315, 423):
        s = states[i]
        assert s[0] == s[7] == "303" and s[2] == s[8] == "0", states


def recovery(hero, tag, sequence, enemy=1, mode=0, distance=0, other=None):
    end = sum(n for n, _ in sequence)
    samples = [end + t for t in (310, 325, 408, 420, 545)]
    tail = [(311, 0), (4, 0x1000), (95, 0), (2, 16), (140, 0)]
    states, out = run(hero, enemy, sequence + tail, samples, mode, distance=distance, other=other)
    # The raw probe deliberately never creates a new room. An ice shatter
    # removes this victim regardless of the health meter. Check the signal
    # consumed by training_tick, whose respawn is tested in installed.c.
    if (hero, enemy, tag) == (4, 9, "mix2"):
        assert re.search(r"room camera -?\d+ scale \d+ ko [1-9]\d+", out), out
        return
    idle, jump, landed, punch, final = (states[i] for i in samples)
    for state in (idle, landed, final):
        assert state[0] == "303" and state[2] == "0", states
    assert jump[0] == "30a" and int(jump[2]) < 0 and punch[0] not in ("303", "305"), states
    assert final[7] == ("700" if mode == 2 else "303") and final[8] == "0", states


def repeats(buttons, count, hold, release):
    return [(n, p) for key in islice(cycle(buttons), count) for n, p in ((hold, key), (release, 0))]


def normals(hero):
    for key in (16, 128, 32, 64):
        for gap in (3, 6, 10):
            yield recovery, hero, f"{key:x}/{gap}", [(65, 0)] + repeats([key], 300 // gap, 1, gap - 1)
    for tag, keys in (
        ("hands", [16, 128]), ("duck", [0x4010, 0x4080, 0x4020, 0x4040]),
        ("back", [0x8010, 0x8080, 0x8020, 0x8040]),
        ("turn", [8192, 8192, 0x3000, 0x2010, 0x2020, 1, 128, 0x8080, 0x8040, 0x9000, 8]),
        ("air", [0x1000, 16, 128, 32, 64]), ("advance", [0x3000, 0x2010, 0x2080, 0x2020, 0x2040]),
    ):
        yield recovery, hero, tag, [(65, 0)] + repeats(keys, 80, 2, 3)
    close = [(65, 0)] + repeats([16, 16, 16, 128, 32, 32, 64, 0x4010, 0x4040], 94, 2, 4)
    for mode in (0, 2):
        yield recovery, hero, f"close{mode}", close, 1, mode, 63
    yield recovery, hero, "throw", [(60, 0), (14, 0x2000), (4, 0), (2, 128)], 1, 0, 65
    yield recovery, hero, "simultaneous", close, hero, 0, 63, close


def mixed(hero, seed):
    rng = random.Random(hero * 1000 + seed)

    def stream(kind):
        keys = (0, 0, 0, 8, 0x10, 0x80, 0x20, 0x40, 0x4000, 0x2000, 0x2010, 0x2080,
                0x3000, 0x1000, 0x2004, 0x4010, 0x8040, 0x8000, 1, *KEYS[:len(MOVES.get(kind, ()))] * 2)
        return [(70, 0)] + [(rng.randint(1, 9), rng.choice(keys)) for _ in range(520)]

    enemy = [hero, 1, 9, 17, 27, rng.choice(ROSTER)][seed]
    return recovery, hero, f"mix{seed}", stream(hero), enemy, 0, 65, stream(enemy)


def floor():
    seq = [(54, 0), (45, 0x3004), (160, 0x2004), (79, 0), (20, 0x9004), (165, 0x8004), (90, 0)]
    states, out = run(4, 1, seq, [54, 92, 196, 268, 387, 600])
    assert len(states) == 6 and int(states[54][1]) < int(states[54][5]) < int(states[92][1])
    assert states[196][1] == states[268][1] == "-6000" and states[268][0] == "303"
    assert int(states[600][1]) < -7000 and states[600][2] == "0"
    for check in ("54 room camera -7695 scale 512", "268 room camera -6290 scale 640", "600 room camera -7525 scale 512"):
        assert check in out, out
    states, _ = run(4, 1, [(65, 0), (180, 0x8004), (100, 0)], [240, 330])
    assert states[240][1] == "-7987" and states[330][:3] == ["303", "-7980", "0"], states


def interrupted_landing():
    # A hit on tick 4829 reverses vertical motion after the feet crossed
    # the floor. The next landing used to be on the lower level at y=1923.
    rng = random.Random(1038)
    keys = (0, 0, 8, 0x2010, 0x80, 0x4010, 0x4040, 0x3000, 0x1000, 0x10, 0x20, 1, 0x2004, 0x40, 0x8020, *KEYS)
    seq = [(rng.randint(2, 8), rng.choice(keys)) for _ in range(1250)] + [(360, 0)]
    states, _ = run(28, 28, seq, [4828, 4829, 4830, 4877, 4913, 5200, 6000], 4)
    assert states[4828][:3] == ["201", "-6000", "33"] and states[4829][0] == "503", states
    assert int(states[4830][2]) < 0, states
    assert all(max(int(s[2]), int(s[8])) < 100 for s in states.values()), states


def trials(full):
    yield floor,
    yield interrupted_landing,
    for k in ROSTER:
        if full:
            yield from normals(k)
            for seed in range(6):
                yield mixed(k, seed)
        elif k in (28, 29):
            yield next(normals(k))
    for kind, moves in MOVES.items():
        for i, key in enumerate(KEYS[:len(moves)]):
            yield check_move, kind, i
            if full:
                for victim in ROSTER:
                    yield matrix, kind, i, victim, True
                    yield matrix, kind, i, victim, False
                yield matrix, kind, i, 2, False
                seq = [(70, 0)] + repeats([key], 90, 2, 9)
                second = [(70, 0)] + repeats([key + (0x6000 if i >= 4 else 0)], 90, 2, 9)
                yield recovery, kind, f"repeat{i}", seq, 1, 0, 65
                yield recovery, kind, f"mirror{i}", seq, kind, 0, 65, second
                yield recovery, kind, f"block{i}", seq, 1, 2, 70


def attempt(case):
    fn, *args = case
    try:
        fn(*args)
    except (AssertionError, KeyError, subprocess.TimeoutExpired) as error:
        return (fn.__name__, args[:2] if fn == recovery else args, str(error)[:450])


if __name__ == "__main__":
    if not __debug__:
        sys.exit("Run without -O to enable checks")
    failures = 0
    cases = list(trials("--full" in sys.argv))
    with ThreadPoolExecutor(int(os.getenv("JOBS", "4"))) as pool:
        for count, failure in enumerate(pool.map(attempt, cases), 1):
            if failure:
                failures += 1
                print(failure, flush=True)
            if count % 250 == 0:
                print(f"{count}/{len(cases)} checked", flush=True)
    print(f"{len(cases)} combat cases, {failures} failures")
    sys.exit(bool(failures))
