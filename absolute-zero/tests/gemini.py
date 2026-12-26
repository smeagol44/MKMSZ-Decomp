"""Local only. python3 tests/gemini.py BUILD/probe MKMSZ.z64 CHARACTERS [--sweep | --local-sweep]

Use a clean SOUL extraction. The close tests set distance once with --foe.
No health, timing, RNG or attack fixtures. All other setups use inputs only.
"""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import random
import re
import subprocess
import sys

probe, rom, roster = map(Path, sys.argv[1:4])
jax = roster / "jax"


def run(*args, fails=False, rewind=False):
    env = dict(os.environ)
    if rewind:
        env["BYWARD_THREADS"] = "off"
    p = subprocess.run([probe, rom, *args], text=True, capture_output=True, timeout=90, env=env)
    if fails:
        assert p.returncode == 1 and "cannot place item" in p.stderr, (args, p.stderr)
    else:
        assert not p.returncode and "unproven 0 missing 0" in p.stdout, (args, p.stdout[-300:], p.stderr)
    return p.stdout


def fight(kinds, tape, states, *args, **kwargs):
    return run("--training", kinds, "--run", tape, "--state", states, *args, **kwargs)


def mirror():
    both = ("--character", jax, "--rival", jax, "--meters", "1:1:1")
    # Each side faces the other. A facing-relative back, forward, HP.
    first = "52:0,8:8000,3:0,2:8000,1:0,2:2000,1:0,2:10,60:0"
    second = "65:0,2:2000,1:0,2:8000,1:0,2:10"
    case = ("4:12:0", first, "72,77,79,90", *both, "--pad2", second)
    log = fight(*case, "--listen", "1")
    for marker in ("77 pair 1:1 shots 1:1 energy 139:140", "73 sound 159", "74 sound 590",
                   "79 stage 0 act 503", "hp 150", "hp 316 act 503", "90 pair 0:0 shots 0:0"):
        assert marker in log, (marker, log)
    # An extra button or a valid command on one pad must not complete the other.
    wrong = fight("4:12:0", first, "77", *both, "--pad2", "65:0,2:8000,1:0,2:2000,1:0,2:10")
    assert "shots 1:0" in wrong and "energy 139:166" in wrong, wrong
    assert "shots 0:1" in fight("4:12:0", "120:0", "77", *both, "--pad2", second)
    assert "shots 1:1" in fight("4:12:4", first.replace("52:0", "40:0"), "65", *both)
    hashes = []
    for step in ("0", "7"):
        log = fight(*case, "--memory", "1", "--rewind", step, rewind=True)
        hashes.append(re.search(r"memory (\w+) after", log)[1])
    assert hashes[0] == hashes[1], hashes
    print("Jax mirror, simultaneous damage, independent sound events, controls and rewind passed", flush=True)


def practice():
    near = ("--foe", "60:0:64")
    normal = ("--meters", "1:1:1")
    press = "62:0,2:10,105:0"
    for kind, health, after in (("0", 83, 83), ("1", 67, 67), ("2", 69, 83)):
        out = fight("4:1:0", press, "74,150", *near, "--meters", "1:" + kind + ":1")
        assert f"hp {health} act 503" in out and f"hp {after} act 303" in out and "xp 7355" in out, out
    assert "hp 72 act 503" in fight("1:1:0", press, "74", *near, *normal)
    assert "act 30a y -" in fight("4:1:1", "100:0", "65")
    assert "hp 80 act 700" in fight("4:1:2", press, "73", *near, *normal)
    follow = fight("4:1:3", "210:0", "95,200")
    assert follow.count("x -7775 ") == 2 and follow.count("[1 -7689 ") == 2, follow
    assert "hp 155 mana" in fight("4:1:4", "120:0", "81", *normal)
    # A native Sub-Zero uses the unmodified stock combo and finisher even
    # when the human character installs a different tree into kind 4.
    for player in ((), ("--character", jax), ("--character", roster / "cyrax")):
        out = fight("4:4:4", "155:0", "100", *normal, *player)
        assert "hp 115 mana" in out and "hp 166 act 116" in out, out
    freeze = fight("4:1:0", "62:0,2:4000,2:2000,2:80,174:0", "90,140,230")
    assert freeze.count("hp 83 act 610") == 2 and "hp 83 act 303" in freeze, freeze
    throw = fight("4:1:0", "60:0,14:2000,4:0,2:80,130:0", "82,90,170")
    assert throw.count("act 504") == 4 and "y -107" in throw and "hp 83 act 303" in throw, throw
    for hero in ("0", "1", "3", "9", "b", "14", "1a", "1b", "1d"):
        # No ground throw entry, or an enemy-only pair. Finish the low punch
        # without dispatching null or stranding the dummy in a held action.
        result = fight(hero + ":1:0", "60:0,14:2000,4:0,2:80,180:0", "245", "--foe", "76:0:55")
        assert "act 504" not in result and result.count("[") == 1 and "245 stage 0 act 303" in result, result
    out = fight("4:1:0", "66:0,10:2,36:0,10:2,48:0", "64,72,136", "--drop", "60:5,108:13")
    assert "floor 1" in out and "floor 0 slots 4 4 1 6 17" in out, out
    full = fight("4:1:0", "160:0", "67", "--drop", ",".join(f"{i}:1" for i in range(60, 69)), fails=True)
    assert "floor ff" in full, full
    # These are the N64 popup counts, which need not equal the number of buttons.
    for body, buttons, gap, hits, xp in (("9", "20 20", 7, 2, 3), ("9", "10 10 80 40 20", 6, 5, 9),
                                       ("11", "20 10 10 10", 5, 4, 7), ("1b", "10 10 8010", 7, 3, 5),
                                       ("1b", "20 10", 5, 2, 3), ("1c", "10 4010 10 10", 7, 3, 5),
                                       ("1c", "20 10 10", 5, 3, 5)):
        tape = "62:0," + "".join(f"2:{k},{gap - 2}:0," for k in buttons.split()) + "120:0"
        out = fight(body + ":1:0", tape, "155", *near)
        assert f"hits {hits} xp {xp}" in out and "hp 83 act 303" in out, out
    # Same Jax string. On Monk, compare the airborne reaction and recovery.
    # On Fast Monk the fifth hit kills on Normal, cutting the string short.
    tape = "62:0,2:20,3:0,2:20,3:0,2:4010,3:0,2:10,3:0,2:80,3:0,2:80,3:0,2:8010,120:0"
    for kind, rules, hp, xp in (("1", normal, 30, 12), ("1", (), 83, 12), ("a", (), 41, 48)):
        out = fight("4:" + kind + ":0", tape, "110,155", *near, "--character", jax, *rules)
        assert f"hp {hp} act 503 y -67" in out and f"hp {hp} act 303" in out and f"hits 6 xp {xp}" in out, out
    ko = fight("4:a:0", tape, "110", *near, "--character", jax, *normal)
    assert "hp 0 act 502" in ko and "hits 5 xp 20" in ko, ko
    for kind in ("b", "c", "d", "e", "13", "1b", "1c"):
        out = fight(kind + ":1:0", "70:0,3:14,126:0", "74,195", *normal)
        assert "74 stage 0 act 603" in out and "195 stage 0 act 303" in out and "xp 7355" in out, out
        assert not re.search(r"195 .*?\[1 .* hp 83 ", out), out
    out = run("--stage", "0", "--retry", "3", "--seed", "Gemini", "--options", "tale,independent",
              "--character", roster / "rayden", "--rival", jax, "--run", "400:0", "--state", "80,125,360")
    assert "hp 150 mana" in out and "hp 332 act 603" in out, out
    print("Training policies, inventory limits, combat, combos, native techniques and Temple replacement passed", flush=True)


def humans():
    mirror = ("--character", jax, "--rival", jax, "--meters", "1:1:1")
    first = "52:0,8:8000,5:0,2:8000,1:0,2:2000,1:0,2:10,70:0"
    second = "65:0,2:2000,1:0,2:8000,1:0,2:10,70:0"
    log = fight("4:12:5", first, "77,80,90", *mirror, "--pad2", second, "--listen", "1")
    for marker in ("75 sound 590", "75 sound 159", "80 pair 1:1 shots 1:1 energy 140:140",
                   "hp 150 mana 140", "hp 150 act 603", "90 pair 0:0 shots 0:0"):
        assert marker in log, log
    wrong = "65:0,2:8000,1:0,2:2000,1:0,2:10,70:0"
    assert "shots 1:0 energy 140:166" in fight("4:12:5", first, "80", *mirror, "--pad2", wrong)
    # Sai Blast requires 40 move-clock units, or 20 simulation ticks.
    # At starting distance the first shot can already hit on its spawn tick.
    mileena = roster / "mileena"
    sai = ("--character", mileena, "--rival", mileena, "--meters", "1:1:1")
    short, full = "62:0,19:10,112:0", "62:0,20:10,112:0"
    for a, b, cost, shots in ((short, short, "166:166", "0:0"), (short, full, "166:138", "0:1"),
                              (full, short, "138:166", "1:0"), (full, full, "138:138", "1:1")):
        log = fight("4:12:5", a, "84,93,135", *sai, "--pad2", b)
        assert f"84 pair 0:0 shots 0:0 energy {cost}" in log and f"93 pair {shots} shots {shots}" in log, log
        if shots == "1:1":
            assert log.split("135 stage 0")[-1].count("hp 139") == 2, log
    normal = ("--meters", "1:1:1", "--pad2")
    close = ("--foe", "60:0:64", *normal)
    hit, guard = "62:0,2:10,105:0", "60:0,40:8,70:0"
    trade = fight("4:4:5", hit, "74,130", *close, hit)
    assert trade.count("act 503") == 2 and trade.count("hp 150") == 4 and trade.count("act 303") == 2, trade
    for a, b in ((hit, guard), (guard, hit)):
        log = fight("4:4:5", a, "73,130", *close, b)
        assert log.count("hp 163") == 2 and log.count("hp 166") == 2 and "act 700" in log, log
    throw, wait = "78:0,2:80,132:0", "212:0"
    for a, b in ((throw, wait), (wait, throw)):
        log = fight("4:4:5", a, "82,172", "--foe", "76:0:63", *normal, b)
        assert log.count("act 504") == 2 and log.count("act 303") == 2 and "hp 136" in log, log
        assert "act 504" not in fight("4:4:5", a, "82", *normal, b)
    freeze = fight("4:4:5", "250:0", "82,140,230", *normal, "62:0,2:4000,2:8000,2:80,182:0")
    assert freeze.count("act 610") == 2 and "230 stage 0 act 303" in freeze and "energy 166:137" in freeze, freeze
    polar = "130:0,2:8000,2:0,2:2000,2:0,2:2000,2:0,4:10,140:0"
    log = fight("4:4:5", "320:0", "152,180,269", *normal, polar)
    assert "energy 166:2" in log and "180 stage 0 act 503" in log and "269 stage 0 act 303" in log, log
    for buttons, action, energy in (("20c8", "210", "166"), ("2098", "215", "72")):
        slide = fight("4:4:5", "310:0", "140,160,210", *normal, f"130:0,5:{buttons},162:0")
        assert f"act {action}" in slide and f"energy 166:{energy}" in slide and "160 stage 0 act 50b" in slide, slide
    air = fight("4:4:5", "196:0", "77,100,117", *normal, "60:0,2:1,25:0,2:1,17:0,2:1000,4:0,2:20,82:0")
    assert "face 0:0" in air and "face 0:1" in air and "act 10b y -" in air, air
    print("Human trades, charges, negative commands, guards, throws, air attack, manual turn and freeze passed", flush=True)


def local_sweep():
    native = [0, 1, 3, 4, 9, 10, 11, 12, 13, 14, 17, 18, 19, 20, 26, 27, 28, 29]
    characters = native + sorted(p for p in roster.iterdir() if (p / "character.json").is_file())
    assert len(characters) >= 46
    n = len(characters)
    # Exercise mirror and exchanged ownership with identical logical input
    # sequences. Each side gets its own seeded stream followed by release.
    keys = (0, 0, 0, 0, 0x8004, 0x2004, 0x8010, 0x2010, 0x2080, 0x1000, 0x3000, 0x9000,
            0x4000, 0x4020, 0x4010, 0x4040, 0x14, 0x84, 0x24, 0x44, 1, 8, 0x88, 16, 32, 64, 128, 8192, 32768)

    def tape(seed):
        rng = random.Random(seed)
        return "62:0," + ",".join(f"{rng.randint(1, 6)}:{rng.choice(keys):x}" for _ in range(260)) + ",240:0"

    def trial(i):
        seed = i if i < 3*n else i - 2*n
        a = characters[seed % n]
        b = a if seed < n else characters[(seed * 7 + seed // n + 9) % n]
        left, right = tape(seed), tape(seed + 1234)
        if i >= 3*n:
            a, b, left, right = b, a, right, left
        options = []
        if isinstance(a, Path):
            options.extend(("--character", a))
            a = 4
        if isinstance(b, Path):
            options.extend(("--rival", b))
            b = 18
        steps = sum(int(p.split(":")[0]) for p in left.split(","))
        log = fight(f"{a:x}:{b:x}:5", left, str(steps), *options, "--pad2", right, "--memory", "1")
        assert f"{steps} stage 0" in log and "missing 0" in log, log[-400:]
        return steps, int(re.search(r"regions \d+ bytes (\d+)", log)[1])

    with ThreadPoolExecutor(4) as pool:
        results = list(pool.map(trial, range(n * 5)))
    print(f"{len(results)} local pairs, {sum(r[0] for r in results)} ticks, largest final region total "
          f"{max(r[1] for r in results)} bytes", flush=True)


def sweep():
    rng = random.Random(145)
    tape = "55:0," + ",".join(f"{rng.randint(1, 8)}:{rng.choice([0, 0, 0, 0, 0x2010, 32, 128, 64, 8, 4, 8192, 8192, 32768, 4096, 16384, 12288, 16400, 1, 16]):x}" for _ in range(330))
    native = [0, 1, 3, 4, 9, 10, 11, 12, 13, 14, 17, 18, 19, 20, 26, 27, 28, 29]
    fighters = sorted(p for p in roster.iterdir() if (p / "character.json").is_file())
    assert fighters
    cases = [(k, 1, 0) for k in native] + [(4, k, 4) for k in native + [2]] + [(4, 2, 0), (4, 1, 1)]
    cases += [(fighters[i - 1], k, 4) for i, k in enumerate(fighters)] + [(k, k, 4) for k in fighters]
    cases += [(k, jax, 4) for k in native] + [(jax, k, 4) for k in native]

    def trial(case):
        h, e, behavior = case
        args = []
        if isinstance(h, Path):
            args += ["--character", h]
            h = 4
        if isinstance(e, Path):
            args += ["--rival", e]
            e = 18
        out = fight(f"{h:x}:{e:x}:{behavior}", tape, "60,440,1000,1300", *args, "--memory", "1")
        assert "steps 1451 " in out and out.count(" stage 0 ") == 4, out[-400:]
        return int(re.search(r"regions \d+ bytes (\d+)", out)[1])

    def contact(k):
        # Sustained contact selects a different stream from ordinary walking.
        walk = fight(f"{k:x}:1:0", "62:0,2:10,68:0,25:2000,10:0,2:20,80:0,2:1000,70:0",
                     "75,176,258,310", "--foe", "60:0:64,164:0:64", "--meters", "1:1:1")
        assert not re.search(r"^75 .*?\[1 .* hp 83 ", walk, re.M), walk
        assert "258 stage 0 act 30a" in walk and "310 stage 0 act 303" in walk, walk
        for direction in ("2000", "2004"):
            out = fight(f"{k:x}:1:0", f"60:0,240:{direction},60:0,120:8004,60:0,50:4000,120:8,120:0",
                        "90,300,490,615,815")
            assert out.count("[") == 5 and "815 stage 0 act 303" in out, out

    with ThreadPoolExecutor(4) as pool:
        list(pool.map(contact, native))
        print(f"{len(native)} native punch, jump and sustained walk/run contact cases passed", flush=True)
        sizes = list(pool.map(trial, cases))
    print(f"{len(cases)} stability cases x 1,451 steps, largest final region total {max(sizes)} bytes")


if __name__ == "__main__":
    humans()
    if "--local-sweep" in sys.argv[4:]:
        local_sweep()
        sys.exit(0)
    mirror()
    practice()
    if "--sweep" in sys.argv[4:]:
        sweep()
