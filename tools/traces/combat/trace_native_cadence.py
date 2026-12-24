"""Compare the native practice core with the stock fight lab, tick by tick.

The core is built twice from temporary copies: as it stands, and with waits
charged three units per tick, which is what controller_dispatch does at two
retraces per step. Neither copy touches the working tree. Each run plays the
same pads, and every strike, reaction and guard is matched against the lab
sequences of trace_fight_reference.py. This measures the current core. It is
not an integration, and a later core may need another edit list.
"""
import argparse
import random
import shutil
import subprocess
import tempfile
from collections import Counter
from pathlib import Path

from layout import read_rom, require
from traces.combat.fight_lab import HK, LK, LP
from traces.combat.trace_fight_log import GUARD, HURT, compare, sequences_for
from traces.combat.trace_fight_reference import MOVES, attack, choices, exchange, reaction_index, runs, tape

ROOT = Path(__file__).resolve().parents[3]
KEYS = {LP: 0x20, HK: 0x40, LK: 0x80}                            # stock bits to the core's KEY_* bits
CHARGE = (
    ("absolute-zero/practice/scheduler.h", "void process_init(Switch transfer);",
     "void process_init(Switch transfer);\nvoid process_charge(void);"),
    ("absolute-zero/practice/process.c", "void process_report(", "void process_charge(void) { scheduler_extra = 2; }\n\n"
     "void process_report("),
    ("absolute-zero/practice/encounter.inc", "            controller_dispatch();",
     "            process_charge();\n            controller_dispatch();"),
    ("absolute-zero/practice/player.c", "for (; ticks; --ticks) {", "for (; ticks > 0; ticks -= 3) {"),
)


def build(work, edits):
    for name in ("byward", "absolute-zero", "config", "src/n64"):
        shutil.copytree(ROOT / name, work / name)
    for name, old, new in edits:
        path = work / name
        source = path.read_text()
        require(source.count(old) == 1, f"{name} no longer has this wait loop. Update CHARGE.")
        path.write_text(source.replace(old, new))
    out, quiet = work / "build", {"check": True, "stdout": subprocess.DEVNULL, "stderr": subprocess.DEVNULL}
    subprocess.run(["cmake", "-S", work / "absolute-zero", "-B", out, "-DAZ_APP=OFF", "-DBYWARD_LIFT=OFF",
                    "-DBUILD_TESTING=OFF"], **quiet)
    subprocess.run(["cmake", "--build", out, "--target", "practice", "-j", "2"], **quiet)
    program = work / "fight_native"
    folders = ("absolute-zero/practice", "absolute-zero/game", "byward/include")
    subprocess.run(["cc", "-std=c11", "-O1", *(f"-I{work / name}" for name in folders),
                    Path(__file__).with_name("fight_native.c"), out / "libpractice.a", out / "byward/libbyward_core.a",
                    "-lm", "-o", program], check=True)
    return program


def solo_pads():
    pads = []
    for _, parts in MOVES:
        pads += [tape(parts, i) for i in range(75)]
    return pads


def duel_pads(seed, count):
    draw, pads = random.Random(seed), []
    while len(pads) < count:
        name, parts = draw.choice([m for m in MOVES if m[0] not in ("walk back", "jump back")])
        pads += [tape(parts, i) for i in range(max(p[1] for p in parts) + draw.choice((8, 16, 24)))]
    return pads[:count]


def play(program, rom, mode, pads):
    text = "\n".join(f"{sum(KEYS.get(1 << i, 1 << i) for i in range(16) if pad >> i & 1):x}" for pad in pads)
    result = subprocess.run([program, rom, mode], input=text, capture_output=True, text=True, check=True)
    rows = {"p": [], "e": []}
    for line in result.stdout.splitlines():
        side, _, action, pose, x, health = line.split()
        rows[side].append((int(action), int(pose), int(x), int(health), 4 if side == "p" else 0))
    return rows


def report(title, logs, sequences):
    total, lengths = Counter(), {}
    for side, log in logs:
        for action, _, _, _, _, state in compare(log, sequences, side):
            what = "hits" if action in HURT else "guards" if action in GUARD else "strikes"
            total[side, what, state] += 1
        for action, count in runs(row[0] for row in log):
            lengths.setdefault((side, action), Counter())[count] += 1
    print(title)
    for side, who in (("p", "player"), ("e", "enemy")):
        for what in ("strikes", "hits", "guards"):
            row = [total[side, what, state] for state in ("whole", "cut short", "other")]
            if sum(row):
                print(f"  {who} {what}: whole {row[0]}, cut short {row[1]}, other {row[2]}")
    return lengths


def expected(path):
    """Attacker's side and action at the moment of a stock hit, to the reaction index it selects."""
    rom, found = read_rom(path), {}
    for _, parts in MOVES:
        for gap in (80, 104, 200):
            r = exchange(rom, parts, gap)
            for hit in r.of(r.fight.enemy, "damage")[:1]:
                strikes = [e for e in r.of(r.fight.player, "strike") if e[0] == hit[0]]
                if strikes:
                    found.setdefault(("p", r.rows[hit[0] - 1][0][0]), reaction_index(rom, strikes[0][3])[0])
    for entry in choices(rom, 0):
        _, _, r = attack(rom, 0, entry)
        for hit in r.of(r.fight.player, "damage")[:1]:
            strike = next(e for e in r.of(r.fight.enemy, "strike") if e[0] == hit[0])
            found.setdefault(("e", r.rows[hit[0] - 1][1][0]), reaction_index(rom, strike[3])[0])
    return found


def due(fights, stock):
    """What the stock game would have played for each hit of the native fights."""
    count = Counter()
    for fight in fights:
        for victim, attacker in (("e", "p"), ("p", "e")):
            before = None
            for own, other in zip(fight[victim], fight[attacker]):
                if before and own[3] < before[3] and own[0] in HURT:
                    index = stock.get((attacker, other[0]))
                    count["not mapped" if index is None else f"{index:02x}"] += 1
                before = own
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    args = parser.parse_args()
    sequences = sequences_for(args.rom, {0, 4}, key=5)
    stock, measured = expected(args.rom), []
    for title, edits in (("core as it stands", ()), ("core with waits charged three per tick", CHARGE)):
        with tempfile.TemporaryDirectory() as directory:
            program = build(Path(directory), edits)
            solo = play(program, args.rom, "solo", solo_pads())
            fights = [play(program, args.rom, "duel", duel_pads(seed, 2400)) for seed in range(4)]
        report(f"{title}, moves alone", [("p", solo["p"])], sequences)
        hits = due(fights, stock)
        measured.append(report(f"{title}, four fights", [(s, f[s]) for f in fights for s in "pe"], sequences))
        print("  stock reaction index due for those hits:", *(f"{k}*{n}" for k, n in sorted(hits.items())))
    print("commonest run length in ticks, as it stands and charged three")
    for key in sorted(measured[0].keys() & measured[1].keys()):
        if key[1] >= 0x100 and key[1] not in (0x302, 0x303, 0x305, 0x307, 0x700):
            print(f"  {key[0]} {key[1]:03x}", *(m[key].most_common(1)[0][0] for m in measured))


if __name__ == "__main__":
    main()
