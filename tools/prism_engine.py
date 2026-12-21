"""Prism II: pair the resident enemy decision engine with the PS1 executable.

Read-only checks against private media. The pairing starts from data, not
from names: the eight kind-indexed action arrays are located in SLUS-00476 by
their shape, then every list, fixed list, reaction pair and in-row reaction
slot votes for one PS1 routine per N64 routine. A routine counts as paired
only when all its slots agree and no other N64 routine claims the same target.
Three decision primitives then run on both executables with equal inputs.

Addresses in this file are facts about the stock images. A pairing says that
the two games reach the counterpart routine from the same table slot. It does
not say that the bodies are equal.
"""

import argparse
from collections import Counter, defaultdict
import struct

from layout import read_rom, require
import prism_motion as motion
import sigma_engine as sigma

BASE, KINDS = 0x80010000, sigma.KINDS
LEVELS = {0x8009A6E4: 0x800ABF1C, 0x8009A728: 0x800ABF30, 0x8009A810: 0x800AC018,
          0x8009A850: 0x800AC058, 0x8009A864: 0x800AC06C, 0x8009A878: 0x800AC080}
PAIR_SHIFT = 0x800AC018 - 0x8009A810         # reaction pairs and fixed lists keep their spacing
FLAGS, ENTRIES, REACTIONS = 0x800ABE7C, 0x800ABF44, 0x800BD254
CHANCE_ROWS = {0x8009A6F8 + 8 * i: 0x800D75B0 + 8 * i for i in range(6)}
# Reaction rows by action high byte: N64 start, N64 words, PS1 start, PS1 words.
ROWS = {3: (0x800A40D4, 14, 0x800BCFC8, 14), 0: (0x800A410C, 35, 0x800BD000, 34),
        1: (0x800A4198, 26, 0x800BD088, 26), 2: (0x800A4200, 22, 0x800BD0F0, 22)}
LAST_ROW = (6, 0x800A4258, 0x800BD148, 29)   # words up to its last nonzero slot

PRIMITIVES = {  # name: N64, PS1
    "band": (0x80003E68, 0x80016714), "idle": (0x80005D74, 0x80018768),
    "turn": (0x80007C70, 0x8001A798), "roll": (0x800061E0, 0x80018BF8),
    "level": (0x8000789C, 0x8001A398), "gate": (0x80016008, 0x80032CF4),
    "restart": (0x8007CB84, 0x800382B0)}
BANDS = ((120, 0x800045A8, 0x80016EF0), (140, 0x80004390, 0x80016CA4),
         (300, 0x80004288, 0x80016B80), (1 << 30, 0x80004190, 0x80016A70))
DIFFICULTY = (0x802E7DC8, 0x800D7DF6)        # PS1 reads the low halfword directly
SCRIPT_LOCK = (0x800BF2E4, 0x800D812A)


def words(exe, address, count=1):
    return struct.unpack_from(f"<{count}I", exe, address - BASE)


def find_arrays(exe, empty):
    """Thirty words, zero exactly for the empty kinds, each pointing just below the array."""
    out = []
    for a in range(BASE, BASE + len(exe) - 4 * KINDS, 4):
        row = words(exe, a, KINDS)
        if row[0] and all((v == 0) == (k in empty) and (v == 0 or a - 0x400 <= v < a)
                          for k, v in enumerate(row)):
            out.append(a)
    return out


def pair_tables(rom, exe):
    """Return {N64 routine: PS1 routine} from table positions, plus slot counts."""
    info = sigma.tables(rom)
    votes, slots = defaultdict(Counter), Counter()
    lists = [info["lists"][label] for label in sigma.ACTION_LISTS.values()]
    empty = set(range(KINDS)) - set(lists[0])
    arrays = find_arrays(exe, empty)
    require(len(arrays) == len(lists), ("action arrays", [hex(a) for a in arrays]))

    def vote(n64, ps1, kind):
        votes[n64][ps1] += 1
        slots[kind] += 1

    def ps1_list(address):
        count = words(exe, address)[0]
        require(1 <= count <= 16, ("PS1 list count", hex(address), count))
        return words(exe, address + 4, count)

    for kinds, array in zip(lists, arrays):
        for kind, entries in kinds.items():
            other = ps1_list(words(exe, array + 4 * kind)[0])
            require(len(other) == len(entries), ("list length", kind))
            for pair in zip(entries, other):
                vote(*pair, "action lists")
    for address in sigma.FIXED_LISTS:
        entries = sigma.read_list(rom, address, info["starts"], set())
        other = ps1_list(address + PAIR_SHIFT)
        require(len(other) == len(entries), "fixed list length")
        for pair in zip(entries, other):
            vote(*pair, "fixed lists")
    for address in sigma.REACTION_PAIRS:
        for i in (0, 4):
            vote(sigma.rom_word(rom, address + i), words(exe, address + i + PAIR_SHIFT)[0],
                 "reaction pairs")
    for kind, entry in enumerate(info["entries"]):
        other = words(exe, ENTRIES + 4 * kind)[0]
        require((entry == 0) == (other == 0), "kind entry presence")
        if entry:
            vote(entry, other, "kind entries")
    # The matrix: the same rows for the same kinds, then slot by slot inside each row.
    expected = {row[0]: row[2] for row in ROWS.values()} | {LAST_ROW[1]: LAST_ROW[2], 0: 0}
    for kind in range(KINDS):
        n64, ps1 = sigma.rom_word(rom, sigma.REACTIONS + 4 * kind), words(
            exe, REACTIONS + 4 * kind)[0]
        for high in range(8):
            a = sigma.rom_word(rom, n64 + 4 * high)
            require(words(exe, ps1 + 4 * high)[0] == expected[a], ("row", kind, high, hex(a)))
    for a, count, b, other in [*ROWS.values(), (LAST_ROW[1], LAST_ROW[3], LAST_ROW[2],
                                                LAST_ROW[3])]:
        for i in range(max(count, other)):
            x = sigma.rom_word(rom, a + 4 * i) if i < count else 0
            y = words(exe, b + 4 * i)[0] if i < other else 0
            require((x == 0) == (y == 0), ("slot presence", hex(a), i))
            if x:
                vote(x, y, "reaction rows")
    require(all(len(v) == 1 for v in votes.values()), "a routine has two PS1 targets")
    pairs = {n: next(iter(v)) for n, v in votes.items()}
    require(len(set(pairs.values())) == len(pairs), "two routines share a PS1 target")
    for address, other in LEVELS.items():
        row = struct.unpack_from("<10H", exe, other - BASE)
        require(list(row) == info["levels"][address], ("level table", hex(address)))
    require(list(words(exe, FLAGS, KINDS)) == info["flags"], "kind flags")
    for (address, other), (chance, entry) in zip(CHANCE_ROWS.items(), info["decisions"]):
        require(address in sigma.DECISIONS, "chance row order")
        require(struct.unpack_from("<H", exe, other - BASE)[0] == chance and
                words(exe, other + 4)[0] == PRIMITIVES["idle"][1] and
                entry == PRIMITIVES["idle"][0], ("chance row", hex(address)))
    return pairs, dict(slots), arrays


def fixture(side, i):
    side.reset()
    side.put(side["current"], side.ctrl)
    side.put(side["player_ctrl"], side.enemy_ctrl)
    side.put(side.ctrl + side["ctrl"] + 0xE0, side.actor)
    side.put(side.enemy_ctrl + side["ctrl"] + 0xE0, side.enemy)
    side.put(DIFFICULTY[i], 0, 2)
    side.log = []

    def stop(name):
        def act(s):
            s.log.append((name, s.reg(motion.UC_MIPS_REG_A0)))
            s.cpu.emu_stop()
        return act

    side.actions[PRIMITIVES["idle"][i]] = stop("idle")
    side.actions[PRIMITIVES["restart"][i]] = stop("restart")


def bands(pair):
    """Band selection against distance, height gap, visibility, health and floor segment."""
    cases = 0
    for dx in (0, 1, 119, 120, 139, 140, 299, 300, 5000):
        for sign in (1, -1):
            for case in ("normal", "unseen", "dead", "segment", "high", "edge"):
                got = []
                for i, side in enumerate(pair):
                    fixture(side, i)
                    side.actions[PRIMITIVES["turn"][i]] = 0
                    enemy, player = side.ctrl + side["ctrl"], side.enemy_ctrl + side["ctrl"]
                    side.put(player + 0x54, 0 if case == "dead" else 100, 2)
                    side.put(player + 0xBC, 0x1000 if case == "unseen" else 0, 2)
                    if case == "segment":
                        side.put(enemy + 0xBC, 0x400, 2)
                        side.put(enemy + 0xD2, 1, 2)
                    gap = {"high": 0x6E01, "edge": 0x6E00}.get(case, 0)
                    side.actor_put(side.actor, x=0x400000 + sign * dx * 256, y=0x100000 + gap)
                    side.actor_put(side.enemy, x=0x400000, y=0x100000)
                    side.run(PRIMITIVES["band"][i], until=None)
                    name = side.log[-1][0]
                    entry = side.get(side.ctrl + 8) if name == "restart" else 0
                    got.append((name, next((j for j, b in enumerate(BANDS)
                                            if b[1 + i] == entry), None)))
                want = (("restart", next(j for j, b in enumerate(BANDS) if dx < b[0]))
                        if case in ("normal", "edge") else ("idle", None))
                require(got == [want, want], (dx, sign, case, got))
                cases += 1
    return cases


def chances(pair):
    """Level clamp and the per-mille argument passed to the random gate."""
    cases = 0
    table = (0x8009A6E4, LEVELS[0x8009A6E4])
    for difficulty in range(4):
        for offset in range(-5, 12):
            got = []
            for i, side in enumerate(pair):
                asked = []
                for name, args in (("level", (table[i],)), ("roll", ())):
                    fixture(side, i)
                    # N64 holds the difficulty as a word and adds its low halfword.
                    side.put(DIFFICULTY[i], difficulty, 2)
                    side.put(side.ctrl + side["ctrl"] + 0xD0, offset, 2)

                    def gate(s, asked=asked):
                        asked.append(s.reg(motion.UC_MIPS_REG_A0) & 0xFFFF)
                        return 0x4000

                    side.actions[PRIMITIVES["gate"][i]] = gate
                    side.run(PRIMITIVES[name][i], args)
                got.append(asked)
            require(got[0] == got[1], (difficulty, offset, got))
            cases += 1
    return cases


def locks(pair):
    """Demo playback and the script lock force the idle row on both platforms."""
    cases = 0
    for lock in ("demo", "script", "far"):
        got = []
        for i, side in enumerate(pair):
            fixture(side, i)
            side.put(side.ctrl + side["ctrl"] + 0xD0, 9, 2)
            if lock == "demo":
                side.put(side["demo"], 1, 2)
            elif lock == "script":
                side.put(SCRIPT_LOCK[i], 1, 1)
            else:
                side.put(side.ctrl + side["ctrl"] + 0xAC, 1, 2)
            asked = []

            def gate(s, asked=asked):
                asked.append(s.reg(motion.UC_MIPS_REG_A0) & 0xFFFF)
                return 0x4000

            side.actions[PRIMITIVES["gate"][i]] = gate
            side.run(PRIMITIVES["roll"][i])
            got.append(asked)
        require(got == [[1000], [1000]], (lock, got))
        cases += 1
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", required=True, help="clean N64 USA Rev. 0 image")
    parser.add_argument("--ps1", required=True, help="unpacked SLUS-00476 ZIP")
    parser.add_argument("--list", action="store_true", help="print every routine pair")
    args = parser.parse_args()
    from ports import load_ps
    rom, exe = read_rom(args.rom), load_ps(args.ps1)[0]
    pairs, slots, arrays = pair_tables(rom, exe)
    print("PS1 action arrays:", " ".join(f"{a:08X}" for a in arrays))
    print("table slots that agree:", slots, "total", sum(slots.values()))
    print("routines paired one to one:", len(pairs))
    if args.list:
        for n64, ps1 in sorted(pairs.items()):
            print(f"  {n64:08X} {ps1:08X}")
    pair = motion.sides(rom, exe)
    print("band cases equal on both:", bands(pair))
    print("level cases equal on both:", chances(pair))
    print("idle locks equal on both:", locks(pair))


if __name__ == "__main__":
    main()
