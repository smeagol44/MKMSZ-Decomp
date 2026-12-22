"""Compare fights logged from the whole running game with the fight lab.

The logs come from `tools/runtime/cadence.c --fight`, an emulator run of the
stock ROM. Every attack, reaction and block in a log is matched step by step
(action number and animation stream position) with what fight_lab.py
produced for the same fighter kind. The report counts sequences that follow
the lab to its end, those cut short by a hit, a defeat or another action, and
the rest. Travel is counted apart, because body separation moves close fighters.
"""
import argparse
import csv
from collections import Counter
from itertools import product
from multiprocessing import Pool

from unicorn import UcError

from layout import read_rom
from traces.combat.fight_lab import Fight
from traces.combat.trace_fight_reference import (BLOCKS, CROUCH, FILES, IDLE, MOVES, Record, attack, choices,
                                                 exchange, names, reaction, tape)

HURT, GUARD = {0x503, 0x507, 0x50B}, {0x700, 0x701}
TRAVEL = 2.0                                                     # pixels, for 16.16 rounding and flips


def onset(action):
    """Actions that begin a strike or a hit reaction. Guards show as lost health instead."""
    return 0x100 <= action < 0x300 or action in HURT


def steps(path, side):
    """One row per frame-loop pass: the last retrace before the counter restarts."""
    with open(path, newline="") as handle:
        log = list(csv.DictReader(handle))
    out = []
    for row, following in zip(log, log[1:]):
        if int(following["extra"]) > int(row["extra"]):
            continue
        if row["mode"] != "0" or row["state"] != "2" or not row[f"{side}_action"]:
            out.append(None)
            continue
        out.append((int(row[f"{side}_action"], 16), int(row[f"{side}_stream"]), int(row[f"{side}_x"]),
                    int(row[f"{side}_hp"]), int(row[f"{side}_kind"])))
    return out


def trim(rows, key=6):
    """From the first strike to the return to standing or crouching."""
    out = []
    for row in rows:
        if out and row[0] in (IDLE, CROUCH):
            break
        if out or onset(row[0]):
            out.append((row[0], row[key], row[1]))
    return out


def library(job):
    """Labelled lab sequences for one fighter kind, keyed by stream (6) or pose (5)."""
    path, kind, part, *key = job
    key = key[0] if key else 6
    rom, name, out = read_rom(path), names(), []
    if part == "move":
        label, parts = kind
        f = Fight(rom, x=(0, 0), enemy=False)
        for _ in range(3):
            f.step()
        alone = Record(f)
        for i in range(60):
            alone.step(tape(parts, i))
        against = [exchange(rom, parts, gap, guard=guard)
                   for gap, guard in product((80, 200) if "jump" in label else (70, 104), (False, True))]
        found = [trim([row[0] for row in r.rows], key) for r in (alone, *against)]
        return 4, [(label, rows) for rows in found if rows]
    if part == "attacks":
        for entry in choices(rom, kind):
            for gap, lands in product((90, 110, 130, 150, 180, 210, 240), (True, False)):
                try:
                    r = attack(rom, kind, entry, gap=gap, lands=lands)[2]
                except (ValueError, UcError):
                    continue
                out.append((name.get(entry, f"{entry:08x}"), trim([row[1] for row in r.rows], key)))
    else:
        victims = ("player", "crouching player") if kind == 4 else ("enemy", "sweeping enemy")
        for victim in victims[:1 if kind != 4 and part >= BLOCKS else 2]:
            try:
                _, kept, _ = reaction(rom, part, victim, 0 if kind == 4 else kind)
            except (ValueError, UcError):
                continue
            out.append((f"reaction {part:02x}", [(r[0], r[key], r[1]) for r in kept]))
    return kind, [(label, rows) for label, rows in out if rows]


def common(log, at, rows):
    """Steps in which the log follows a lab sequence, and whether it travels as far."""
    count = 0
    while count < len(rows) and at + count < len(log) and log[at + count] and \
            log[at + count][:2] == rows[count][:2]:
        count += 1
    last = max(count - 1, 0)
    return count, abs(abs(log[at + last][2] - log[at][2]) - abs(rows[last][2] - rows[0][2])) <= TRAVEL * 256


def compare(log, sequences, side):
    """Yield (first action, best label, steps matched, steps in the lab, same travel, state)."""
    previous = None
    for i, row in enumerate(log):
        lost = row and previous and row[3] < previous[3]
        fresh = row and (onset(row[0]) and (not previous or row[0] != previous[0] or row[0] in HURT and lost)
                         or row[0] in GUARD and lost)
        previous = row
        if not fresh:
            continue
        found = []
        if row[0] in GUARD and side == "e":
            i += 1                                               # its process ran before the player's strike
        for label, rows in sequences.get(row[4], ()):
            count, travel = common(log, i, rows)
            if count:
                found.append((count == len(rows), count, travel, -len(rows), label))
        if not found:
            yield row[0], "none", 0, 0, False, "other"
            continue
        whole, count, travel, length, label = max(found)
        after = log[i + count] if i + count < len(log) else None
        last = log[i + count - 1]
        # Lost health, defeat or another strike ends a sequence early.
        cut = not after or after[3] < last[3] or after[3] <= 0 or onset(after[0]) and after[0] != last[0]
        yield row[0], label, count, -length, travel, "whole" if whole else "cut short" if cut else "other"


def sequences_for(rom, kinds, key=6):
    """The whole lab library for these fighter kinds."""
    # A jump attack can start at any height, so its remaining arc varies.
    air = [(label, (parts[0], (press, press, parts[1][2]))) for label, parts in MOVES
           if "jump" in label and len(parts) > 1 for press in range(3, 16)]
    jobs = [(rom, move, "move", key) for move in (*MOVES, *air)]
    jobs += [(rom, k, "attacks", key) for k in kinds - {4}]
    jobs += [(rom, k, index, key) for k in kinds for index in (*range(0x2F), *range(BLOCKS, BLOCKS + 0x1B))]
    sequences = {}
    with Pool() as pool:
        for kind, found in pool.imap_unordered(library, jobs):
            sequences.setdefault(kind, []).extend(found)
    return sequences


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("logs", nargs="+")
    parser.add_argument("--rest", action="store_true", help="list the sequences that do not match")
    args = parser.parse_args()
    logs = [(path, side, steps(path, side)) for path in args.logs for side in "pe"]
    kinds = {row[4] for _, _, log in logs for row in log if row} & set(FILES)
    sequences = sequences_for(args.rom, kinds)
    total, near, rest = Counter(), Counter(), Counter()
    for path, side, log in logs:
        for action, label, count, length, travel, state in compare(log, sequences, side):
            total[side, state] += 1
            total[side, "hits" if action in HURT else "guards" if action in GUARD else "strikes", state] += 1
            near[side] += travel and state != "other"
            if state == "other":
                rest[side, f"{action:03x}", label, count, length] += 1
    for side, who in (("p", "player"), ("e", "enemy")):
        print(who, *(f"{state} {total[side, state]}" for state in ("whole", "cut short", "other")),
              f"same travel {near[side]}")
        for what in ("strikes", "hits", "guards"):
            print(" ", what, *(f"{state} {total[side, what, state]}" for state in ("whole", "cut short", "other")))
    if args.rest:
        for key, count in rest.most_common():
            print(count, *key)


if __name__ == "__main__":
    main()
