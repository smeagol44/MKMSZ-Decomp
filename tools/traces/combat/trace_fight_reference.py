"""Numeric reference for stock moves, enemy attacks, hit reactions and blocks.

Every figure comes from fight_lab.py running the stock code at two retraces
per step. `--write DIR` saves the four tables that native work can test
against. `--check DIR` reproduces them. A step is one frame-loop pass, 1/30
second at the nominal cadence.

The attack and reaction tables force a process onto a fighter, so they show
what that process does, not that the game reaches it in that situation. The
move table starts from pad words.
"""
import argparse
import csv
import io
import struct
from functools import partial
from itertools import product
from multiprocessing import Pool
from pathlib import Path

from unicorn import UcError
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1

from layout import read_rom, require, rows
from traces.combat.fight_lab import (BLOCK, CURRENT, DAMAGE, DISPATCH, DOWN, EXTRA, HK, HP, INSTALL,
                                     LEFT, LK, LP, REACTIONS, RIGHT, RUN, STRIKE, UP, Fight)

GUARD_RETURN, SELECT, INSTALL_REACTION, RESUME = 0x80053A98, 0x8002FE54, 0x8002E078, 0x8007CB84
PLAYER_PROCESS, ENEMY_DECIDE = 0x80028F3C, 0x80003B54            # where every action returns to
RESIDENT = 0x7FFFF400                                            # address minus ROM offset
IDLE, CROUCH = 0x303, 0x302
STAND, ENTER_BLOCK, SWEEP = 0x8004E0C0, 0x80032810, 0x80006A84   # only waits, guards, sweeps
BLOCKS = 0x40                                                    # first block index of REACTIONS
# The pointer slot of each kind at 800B14C0 and the stage code that loads a file into it.
# Kinds 1B and 1C use files 93 and 1E instead in stage selector 8, not measured here.
FILES = {0x0: "88", 0x1: "89", 0x2: "8A", 0x3: "8B", 0x4: "87", 0x5: "8D", 0x8: "99", 0xA: "20",
         0xC: "21", 0xD: "1F", 0xE: "22", 0xF: "23", 0x11: "95", 0x13: "1D", 0x14: "8E", 0x15: "8F",
         0x16: "90", 0x17: "91", 0x1A: "8C", 0x1B: "94", 0x1C: "1C", 0x1D: "96"}
CHOICES = (0x800A32B4, 0x800A34C8, 0x800A370C, 0x800A3948, 0x800A3AF4, 0x800A3CDC, 0x800A3E98)
# Name, then (first step, last step, action bits) for one pad.
MOVES = (
    ("walk forward", ((0, 30, RIGHT),)), ("walk back", ((0, 30, LEFT),)),
    ("run", ((0, 30, RIGHT | RUN),)), ("block", ((0, 9, BLOCK),)), ("crouch", ((0, 9, DOWN),)),
    ("crouch block", ((0, 20, DOWN), (8, 16, BLOCK))),
    ("jump up", ((0, 1, UP),)), ("jump forward", ((0, 1, UP | RIGHT),)), ("jump back", ((0, 1, UP | LEFT),)),
    ("high punch", ((0, 0, HP),)), ("low punch", ((0, 0, LP),)),
    ("high kick", ((0, 0, HK),)), ("low kick", ((0, 0, LK),)),
    ("roundhouse", ((0, 0, HK | LEFT),)), ("sweep", ((0, 0, LK | LEFT),)),
    ("forward high kick", ((0, 0, HK | RIGHT),)), ("forward low kick", ((0, 0, LK | RIGHT),)),
    ("uppercut", ((0, 30, DOWN), (12, 12, HP))), ("crouch low punch", ((0, 30, DOWN), (12, 12, LP))),
    ("crouch high kick", ((0, 30, DOWN), (12, 12, HK))), ("crouch low kick", ((0, 30, DOWN), (12, 12, LK))),
    ("jump punch", ((0, 1, UP), (5, 5, HP))), ("jump kick", ((0, 1, UP), (5, 5, HK))),
    ("forward jump punch", ((0, 1, UP | RIGHT), (6, 6, HP))),
    ("forward jump kick", ((0, 1, UP | RIGHT), (6, 6, HK))),
)


def tape(parts, step):
    return sum(bits for first, last, bits in parts if first <= step <= last)


class Record:
    """Rows and events for both fighters of one Fight."""

    def __init__(self, fight, lands=True):
        self.fight, self.lands, self.events, self.rows = fight, lands, [], []
        self.zero = fight.steps
        fight.on(STRIKE, self._strike)
        fight.on(INSTALL, partial(self._install, "install"))
        fight.on(INSTALL_REACTION, partial(self._install, "react"))
        fight.on(RESUME, self._resume)
        fight.on(GUARD_RETURN, lambda: self._event(fight.get(CURRENT), "end"))
        fight.on(SELECT, lambda: self._event(fight.get(CURRENT), "slot", fight.reg(UC_MIPS_REG_A0) & 0xFFFF,
                                             fight.reg(UC_MIPS_REG_A1) & 0xFFFF))
        fight.on(DAMAGE, lambda: self._event(fight.reg(UC_MIPS_REG_A0), "damage",
                                             fight.get(fight.reg(UC_MIPS_REG_A1), 2)))

    def _event(self, controller, *what):
        self.events.append((self.fight.steps - self.zero, controller) + what)

    def _strike(self):
        f = self.fight
        self._event(f.get(CURRENT), "strike", f.reg(UC_MIPS_REG_A0))
        if not self.lands:
            f.leave(0x4000)

    def _resume(self):
        cell = self.fight.reg(UC_MIPS_REG_A0)
        if self.fight.get(cell) in (PLAYER_PROCESS, ENEMY_DECIDE):
            self._event(cell - 8, "end")

    def _install(self, what):
        f = self.fight
        controller, entry = f.reg(UC_MIPS_REG_A0), f.reg(UC_MIPS_REG_A1)
        if what == "react":
            controller, entry = entry, controller
        self._event(controller, what, entry)

    def step(self, pad=0):
        self.fight.step(pad)
        self.rows.append(tuple(state(self.fight, c) for c in (self.fight.player, self.fight.enemy) if c))

    def of(self, controller, what):
        return [e for e in self.events if e[1] == controller and e[2] == what]


def state(f, controller):
    """Step row: action, x, y, vx, vy (8.8 and 16.16 words), pose and stream offsets, health."""
    actor = f.get(controller + 0x6E0)
    base = f.get(actor + 0x98)
    return (f.get(controller + 0x6AA, 2), f.get(actor + 0x2C, signed=True), f.get(actor + 0x30, signed=True),
            f.get(actor + 0x14, signed=True), f.get(actor + 0x18, signed=True),
            f.get(f.get(actor + 0x7C)) - base, f.get(controller + 0x6E4) - base,
            f.get(controller + 0x654, 2, True))


def runs(values):
    out = []
    for value in values:
        if out and out[-1][0] == value:
            out[-1][1] += 1
        else:
            out.append([value, 1])
    return out


def sequence(rows):
    return " ".join(f"{action:03x}*{count}" for action, count in runs(r[0] for r in rows))


def path(rows, start):
    """Horizontal displacement in pixels away from the start, and peak height."""
    return f"{(rows[-1][1] - start[1]) / 256:.1f}", f"{max(start[2] - r[2] for r in rows) / 256:.1f}"


def charge(fight, units):
    """Charge waits this many units per step instead of the stock three."""
    if units:
        fight.on(DISPATCH, lambda: fight.put(EXTRA, units - 1, 2) if fight.live else fight.leave())


def resident(rom, address):
    return struct.unpack_from(">I", rom, address - RESIDENT)[0]


def names():
    return {int(r["start"], 16): r["name"] for r in rows("config/functions.tsv") if r["scope"] == "global"}


def moves(rom):
    for name, parts in MOVES:
        f = Fight(rom, x=(0, 0), enemy=False)
        for _ in range(3):
            f.step()
        start, r = state(f, f.player), Record(f)
        last = max(p[1] for p in parts)
        for i in range(120):
            r.step(tape(parts, i))
            if i > last and r.rows[-1][0][0] == IDLE:
                break
        mine = [row[0] for row in r.rows[:-1]]
        strikes = [e[0] for e in r.of(f.player, "strike")]
        yield (name, len(mine), sequence(mine), strikes[0] if strikes else "-", len(strikes), *path(mine, start))


def exchange(rom, parts, gap=80, kind=0, guard=False):
    """One player move against an enemy that only stands, or only guards."""
    f = ready(rom, kind, gap)
    f.call(INSTALL, f.enemy, ENTER_BLOCK if guard else STAND)
    for _ in range(4 if guard else 1):
        f.step()
    r = Record(f)
    last = max(p[1] for p in parts)
    for i in range(120):
        r.step(tape(parts, i))
        if i > last and r.rows[-1][0][0] == IDLE:
            break
    return r


def exchange_rows(job):
    rom, name, out = read_rom(job[0]), names(), []
    move, parts = job[1]
    if not any(bits & (HP | LP | HK | LK) for _, _, bits in parts):
        return out
    for gap, guard in product((200,) if "forward jump" in move else (80, 104), (False, True)):
        r = exchange(rom, parts, gap, guard=guard)
        f = r.fight
        strikes, hits = r.of(f.player, "strike"), r.of(f.enemy, "damage")
        used = [e for e in strikes if hits and e[0] == hits[0][0]] or strikes
        landed = r.of(f.enemy, "react") + r.of(f.enemy, "install")
        mine = [row[0] for row in r.rows[:-1]]
        hit, block, _, _ = reaction_index(rom, used[0][3]) if used else (None,) * 4
        index = BLOCKS + block if guard and used else hit
        out.append((move, gap, "guarding" if guard else "standing", len(mine), sequence(mine),
                    hits[0][0] if hits else "-", len(hits),
                    name.get(landed[0][3], f"{landed[0][3]:08x}") if landed else "-",
                    f"{index:02x}" if used and hits else "-", hits[0][3] if hits else "-"))
    return out


def choices(rom, kind):
    """Distinct processes in the seven random action lists of one kind."""
    found = []
    for table in CHOICES:
        block = resident(rom, table + 4 * kind)
        if block:
            for i in range(resident(rom, block)):
                entry = resident(rom, block + 4 + 4 * i)
                if entry not in found:
                    found.append(entry)
    return found


def reaction_index(rom, strike):
    """Table indices and damages of a strike record: hit, block."""
    word = struct.unpack_from(">2H", rom, strike - RESIDENT + 8)
    return word[0] >> 8, word[0] & 255, word[1] >> 8, word[1] & 255


def ready(rom, kind, gap, pad=0):
    """Both fighters idle and facing at this gap. The enemy needs a dozen steps to turn."""
    f = Fight(rom, kind=kind, bank=FILES[kind], x=(0, gap))
    f.on(STRIKE, lambda: f.leave(0x4000))
    for _ in range(14):
        f.step(pad)
        for actor, x in ((f.hero, 0), (f.get(f.enemy + 0x6E0), gap)):
            f.put(actor + 0x2C, x << 8)
            f.put(actor + 0x38, x << 8)
    for one, two in ((f.player, f.enemy), (f.enemy, f.player)):
        f.put(one + 0x63C, f.get(two + 0x6E0))
        f.put(one + 0x640, two)
    return f


def attack(rom, kind, entry, units=None, gap=90, lands=True):
    f = ready(rom, kind, gap)
    charge(f, units)
    r = Record(f, lands)
    f.call(INSTALL, f.enemy, entry)
    r.events.clear()
    for _ in range(240):
        r.step()
        if r.of(f.enemy, "end"):
            break
    ends = r.of(f.enemy, "end")
    return r.of(f.enemy, "strike"), ends[0][0] if ends else None, r


def attack_rows(job):
    rom_path, kind = job
    rom, name, out = read_rom(rom_path), names(), []
    for entry in choices(rom, kind):
        try:
            strikes, end, r = attack(rom, kind, entry)
            _, whiff, _ = attack(rom, kind, entry, lands=False)
            slow, slow_end, _ = attack(rom, kind, entry, 1)
        except (ValueError, UcError):
            out.append((f"{kind:02x}", FILES[kind], name.get(entry, f"{entry:08x}"), *"---------",
                        "outside the lab"))
            continue
        if not strikes:
            continue
        hit, block, damage, chip = reaction_index(rom, strikes[0][3])
        lands = "yes" if r.of(r.fight.player, "damage") else "no"
        out.append((f"{kind:02x}", FILES[kind], name.get(entry, f"{entry:08x}"), strikes[0][0],
                    end or "-", whiff or "-", slow[0][0] if slow else "-", slow_end or "-", f"{hit:02x}",
                    f"{BLOCKS + block:02x}", f"{damage}/{chip}", lands, "-" if end else "no end in 240 steps"))
    return out


def reaction(rom, index, victim, kind=0, gap=60):
    """Install one table entry the way strike_test_volumes does, on a standing or crouching victim."""
    block = index >= BLOCKS
    low, enemy = victim == "crouching player", "enemy" in victim
    pad = (DOWN if low else 0) | (BLOCK if block and not enemy else 0)
    f = ready(rom, kind, gap, pad)
    mine = f.enemy if enemy else f.player
    if victim == "sweeping enemy":                               # the low victim an enemy can be
        f.call(INSTALL, mine, SWEEP)
        for _ in range(3):
            f.step()
    elif block and enemy:
        f.call(INSTALL, mine, ENTER_BLOCK)
        for _ in range(4):
            f.step()
    f.put(mine + 0x6C4, 0x103, 2)
    start = state(f, mine)
    entry = f.get(REACTIONS + 4 * index)
    r = Record(f)
    f.on(STRIKE, lambda: f.leave(0x4000))                        # nothing else lands meanwhile
    if block:
        f.call(INSTALL, mine, entry)
    else:
        f.call(INSTALL_REACTION, entry, mine)
    r.events.clear()
    for _ in range(200):
        r.step(pad)
        if r.of(mine, "end"):
            break
    side = 1 if enemy else 0
    done = r.of(mine, "end")
    require(done, "no end in 200 steps")
    kept = [row[side] for row in r.rows[:done[0][0]]] or [start]
    slots = " ".join(f"{e[3]}:{e[4]}" for e in r.of(mine, "slot") if e[0] <= done[0][0])
    return start, kept, slots


def reaction_rows(job):
    rom_path, index = job
    rom, name = read_rom(rom_path), names()
    entry = resident(rom, REACTIONS + 4 * index)
    out = []
    for victim in ("player", "crouching player", "enemy") + (("sweeping enemy",) if index < BLOCKS else ()):
        try:
            start, kept, slots = reaction(rom, index, victim)
            measured = (len(kept), sequence(kept), slots or "-", *path(kept, start))
        except (ValueError, UcError) as error:
            reason = "no end" if "no end" in str(error) else "outside the lab"
            measured = ("-", reason, "-", "-", "-")
        out.append((f"{index:02x}", name.get(entry, f"{entry:08x}"), victim, *measured))
    return out


HEADS = {
    "moves": "move steps actions first_strike strikes dx rise".split(),
    "exchanges": "move gap enemy steps actions hit_step hits process index damage".split(),
    "attacks": ("kind file process strike end whiff_end strike_charge1 end_charge1 hit block damage "
                "lands note").split(),
    "reactions": "index process victim steps actions slots dx rise".split(),
}


def tables(path_):
    rom = read_rom(path_)
    indices = [i for i in range(BLOCKS + 0x1F) if i < BLOCKS or resident(rom, REACTIONS + 4 * i)]
    with Pool() as pool:
        against = pool.map_async(exchange_rows, [(path_, move) for move in MOVES], 1)
        attacks = pool.map_async(attack_rows, [(path_, k) for k in FILES], 1)
        reactions = pool.map_async(reaction_rows, [(path_, i) for i in indices], 2)
        return {"moves": list(moves(rom)), "exchanges": sum(against.get(), []),
                "attacks": sum(attacks.get(), []), "reactions": sum(reactions.get(), [])}


def text(name, body):
    out = io.StringIO()
    writer = csv.writer(out, delimiter="\t", lineterminator="\n")
    writer.writerow(HEADS[name])
    writer.writerows(body)
    return out.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--write", type=Path)
    group.add_argument("--check", type=Path)
    args = parser.parse_args()
    for name, body in tables(args.rom).items():
        content = text(name, body)
        if args.write:
            args.write.mkdir(parents=True, exist_ok=True)
            (args.write / f"{name}.tsv").write_text(content)
        elif args.check:
            require((args.check / f"{name}.tsv").read_text() == content, f"{name}.tsv differs")
        else:
            print(content)
        print(f"{name}: {len(body)} rows")


if __name__ == "__main__":
    main()
