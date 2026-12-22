"""Bounds of the scene floor records that the floor contact routine reads.

    python3 tools/floor_records.py ROM

Two checks on the owner's ROM, without running any code.

1. Every floor in every stage collision file that stage code loads: how many
   points it stores, whether they run left to right, and what the entry after
   the last point holds. actor_resolve_floor_contact reads that entry when no
   point lies to the right of the actor.
2. Every machine-code store that a forward trace connects to the table
   pointer at 800C2568, with its offset in the 0xB8-byte record. The trace
   follows registers, stack slots, constants modulo the record size and
   pointers passed to other functions. A pointer that reaches a store through
   memory other than the stack is listed as an escape and is not followed.
"""
import argparse
import csv
import struct
from collections import Counter

from layout import layout, read_rom, require
from packages import decode

# File: stage start code that loads it. The third argument of the scene parser.
FILES = "2C 35 3A 41 48 4E 65 6F 74 7A 7F 86".split()
MAGIC, BLOCK, FLOOR, POINT = 0x112233, 60, 0xB8, 0x10
TABLE = 0x800C2568
COUNT, POINTS_END = 0x0C, 0x38                    # the count and five entries of eight bytes


def tsv(path):
    with open(path, newline="") as handle:
        return list(csv.DictReader(handle, delimiter="\t"))


def package(rom, name):
    row = next(r for r in tsv("config/files.tsv") if r["id"] == name)
    data = rom[int(row["start"], 16):int(row["end"], 16)]
    return bytes(decode(data)[0]) if row["flag"] == "1" else data


def floors(data):
    """Raw floor records of one collision file."""
    magic, blocks = struct.unpack_from(">2I", data)
    require(magic == MAGIC, "collision file")
    at = 8 + blocks * BLOCK
    count, = struct.unpack_from(">I", data, at)
    return [data[at + 4 + i * FLOOR:at + 4 + (i + 1) * FLOOR] for i in range(count)]


def points(record):
    """Stored points and the entry after them."""
    count, = struct.unpack_from(">I", record, COUNT)
    require(0 < count < 16, f"count {count}")
    found = [struct.unpack_from(">2h", record, POINT + 8 * i) for i in range(count + 1)]
    return found[:-1], found[-1]


def signed(value):
    return value - 0x10000 if value & 0x8000 else value


# A value is (kind, constant, terms). Kind "c" is a known number, "s" the
# incoming stack pointer plus the constant, "f" the floor table plus the
# constant and "u" anything else. Terms are (unknown, factor) pairs. For "f"
# and "u" the constant and factors are kept modulo the record size, so a row
# index disappears once it has been multiplied by 0xB8. Two paths that
# disagree leave a new unknown. Address arithmetic is assumed not to wrap.
def number(value):
    return "c", value & 0xFFFFFFFF, ()


def unknown(name):
    return "u", 0, ((name, 1),)


def combine(x, y, sign=1):
    if x[0] == y[0] == "c":
        return number(x[1] + sign * y[1])
    if (x[0], y[0]) in (("s", "c"), ("c", "s")):
        low = [v[1] - (1 << 32) if v[0] == "c" and v[1] >> 31 else v[1] for v in (x, y)]
        return "s", low[0] + sign * low[1], ()
    low = [v[1] - (1 << 32) if v[0] == "c" and v[1] >> 31 else v[1] for v in (x, y)]
    terms = Counter(dict(x[2]))
    for name, factor in y[2]:
        terms[name] += sign * factor
    kept = tuple(sorted(((n, f % FLOOR) for n, f in terms.items() if f % FLOOR), key=str))
    return "f" if "f" in (x[0], y[0]) else "u", (low[0] + sign * low[1]) % FLOOR, kept


def scale(x, factor):
    if x[0] == "c" and factor != 1:
        return number(x[1] * factor)
    kept = tuple((n, f * factor % FLOOR) for n, f in x[2] if f * factor % FLOOR)
    return "u", x[1] * factor % FLOOR, kept


class Trace:
    """Forward trace of one function, from its first instruction and the given argument registers."""

    def __init__(self, code, start, end):
        self.code, self.start, self.end = code, start, end
        self.stores, self.calls, self.escapes = set(), set(), set()

    def run(self, arguments):
        states = {self.start: {0: number(0), 29: ("s", 0, ()), **arguments}}
        work = [self.start]
        after_jump = [pc + 8 for pc in range(self.start, self.end - 4, 4)
                      if self.code[pc] >> 26 == 2 or self.code[pc] & 0xFC1FFFFF == 8]
        before = {}                                              # places that reach each instruction
        while work:
            pc = work.pop()
            state = dict(states[pc])
            targets = self.step(pc, state)
            if targets == "all":                                 # a switch
                targets = [t for t in after_jump if t < self.end]
            for target in targets:
                before.setdefault(target, set()).add(pc)
                old = states.get(target)
                if old is None or before[target] == {pc}:
                    if old == state:
                        continue
                    states[target] = dict(state)
                    work.append(target)
                    continue
                new = {}
                for key in old.keys() | state.keys():
                    x, y = old.get(key), state.get(key)
                    name = ("join", target, key), 1
                    if x == y or x and name in x[2]:
                        new[key] = x
                    elif x and y and x[0] in "cu" and y[0] in "cu" and scale(x, 1)[1:] == scale(y, 1)[1:]:
                        new[key] = "u", scale(x, 1)[1], scale(x, 1)[2]
                    else:
                        floor = "f" in ((x or "u")[0], (y or "u")[0])
                        new[key] = "f" if floor else "u", 0, (name,)
                if new != old:
                    states[target] = new
                    work.append(target)

    def fresh(self, state, name):
        """A new unknown for this place. Values from an earlier pass keep their own."""
        for key, value in list(state.items()):
            if any(n == name for n, _ in value[2]):
                state[key] = value[0], value[1], ((("before", name, key), 1),)
        return unknown(name)

    def step(self, pc, state):
        word = self.code[pc]
        op, rs, imm, function = word >> 26, word >> 21 & 31, signed(word & 0xFFFF), word & 63
        to = pc & 0xF0000000 | (word & 0x3FFFFFF) << 2
        jump = None
        if op == 0 and function in (8, 9):
            jump = [] if function == 8 and rs == 31 else "all" if function == 8 else [pc + 8]
        elif op == 2:
            jump = [to]
        elif op == 3:
            jump = [pc + 8]
        elif op in (1, 4, 5, 6, 7, 20, 21, 22, 23) or op == 17 and rs == 8:
            jump = [pc + 8, pc + 4 + imm * 4]
        if jump is None:
            self.plain(pc, state)
            return [pc + 4] if pc + 4 < self.end else []
        if pc + 4 < self.end:
            self.plain(pc + 4, state)                            # the delay slot
        if op == 3 or op == 0 and function == 9:
            given = tuple((r, state[r]) for r in range(4, 8) if r in state and state[r][0] == "f")
            if given:
                self.calls.add((pc, to if op == 3 else None, given))
            for r in (*range(1, 16), 24, 25, 31):
                state[r] = self.fresh(state, ("call", pc, r))
        return jump if jump == "all" else [t for t in jump if self.start <= t < self.end]

    def plain(self, pc, state):
        word = self.code[pc]
        op, rs, rt, rd = word >> 26, word >> 21 & 31, word >> 16 & 31, word >> 11 & 31
        imm, function, shift = signed(word & 0xFFFF), word & 63, word >> 6 & 31
        a, b = (state.setdefault(r, unknown(("in", r))) for r in (rs, rt))

        def put(register, value=None):
            if register:
                state[register] = value or self.fresh(state, ("at", pc))

        if op == 15:
            put(rt, number((word & 0xFFFF) << 16))
        elif op in (8, 9):
            put(rt, combine(a, number(imm)))
        elif op == 13 and a[0] == "c":
            put(rt, number(a[1] | word & 0xFFFF))
        elif op == 0 and function in (0x20, 0x21, 0x22, 0x23):
            put(rd, combine(a, b, 1 if function < 0x22 else -1))
        elif op == 0 and function == 0x25 and 0 in (rs, rt):
            put(rd, b if rs == 0 else a)
        elif op == 0 and function == 0:
            put(rd, scale(b, 1 << shift))
        elif op == 0 and function in (0x18, 0x19):               # multiply
            state["lo"] = scale(b, a[1]) if a[0] == "c" else scale(a, b[1]) if b[0] == "c" else \
                self.fresh(state, ("at", pc))
        elif op == 0 and function == 0x12:
            put(rd, state.get("lo"))
        elif op == 0:
            put(rd)
        elif op in (10, 11, 12, 13, 14):
            put(rt)
        elif 32 <= op <= 39 or op == 55:                         # loads
            if op == 35 and a[0] == "c" and a[1] + imm & 0xFFFFFFFF == TABLE:
                put(rt, ("f", 0, ()))
            elif op == 35 and a[0] == "s":
                put(rt, state.get(("slot", a[1] + imm)))
            else:
                put(rt)
        elif op in (40, 41, 42, 43, 46, 57, 61, 63):             # stores
            if a[0] == "s" and op == 43:
                state["slot", a[1] + imm] = b
            elif a[0] == "f":
                size = {40: 1, 41: 2, 61: 8, 63: 8}.get(op, 4)
                self.stores.add((pc, size, None if a[2] else (a[1] + imm) % FLOOR))
            if op == 43 and b[0] == "f" and a[0] != "s":
                self.escapes.add(pc)


def stores(rom):
    """Recognized stores into floor records: (scope, function, pc, size, offset), plus escapes."""
    extents, code = {}, {}
    for region in layout()[0]:
        if region.role == "cpu":
            code[region.name] = {region.vma + i: int.from_bytes(rom[region.start + i:region.start + i + 4], "big")
                                 for i in range(0, region.end - region.start, 4)}
    for row in tsv("config/functions.tsv"):
        extents[row["scope"], int(row["start"], 16)] = int(row["end"], 16), row["name"]
    # Code that is still assembly: trace each rest of a gap from the instruction before its load.
    covered = {(scope, pc) for (scope, start), (end, _) in extents.items() for pc in range(start, end, 4)}
    for scope, words in code.items():
        for pc, word in words.items():
            if word >> 26 in (9, 13, 35) and word & 0xFFFF == TABLE & 0xFFFF and (scope, pc) not in covered:
                end = pc
                while end in words and (scope, end) not in covered:
                    end += 4
                extents[scope, pc - 4] = end, "assembly"
    found, escapes, seen = set(), set(), set()
    work = [(scope, start, ()) for scope, start in extents]
    while work:
        key = scope, start, arguments = work.pop()
        if key in seen:
            continue
        seen.add(key)
        end, name = extents[scope, start]
        trace = Trace(code[scope], start, end)
        trace.run(dict(arguments))
        found |= {(scope, name, *store) for store in trace.stores}
        escapes |= {(scope, name, pc) for pc in trace.escapes}
        for pc, to, given in trace.calls:
            place = next(((s, to) for s in (scope, "global") if (s, to) in extents), None)
            if place:
                work.append((*place, given))
            else:
                escapes.add((scope, name, pc))
    return sorted(found, key=str), sorted(escapes)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    total, sloped = Counter(), 0
    for name in FILES:
        counts = Counter()
        for index, record in enumerate(floors(package(rom, name))):
            inside, after = points(record)
            counts[len(inside)] += 1
            require(inside == sorted(inside), f"{name} floor {index} is not in order")
            require(after == (0, 0), f"{name} floor {index} has {after} after its last point")
            sloped += any(dy for _, dy in inside)
        total += counts
        print(f"file {name}: {sum(counts.values())} floors, points", dict(sorted(counts.items())))
    widest = max(total)
    print(f"{sum(total.values())} floors, at most {widest} points, {sloped} not level."
          " The entry after the last point is zero in every one.")
    require(POINT + 8 * (widest + 1) <= POINTS_END, "the entry after the last point leaves the declared array")
    found, escapes = stores(rom)
    offsets = sorted(Counter(-1 if row[4] is None else row[4] for row in found).items())
    print("recognized stores by offset:", *(f"+{o:02X}*{n}" if o >= 0 else f"unknown*{n}" for o, n in offsets))
    for scope, name, pc, size, offset in found:
        if offset is None or COUNT < offset + size and offset < POINTS_END:
            print(f"  review: {scope} {name} {pc:08X} writes {size} bytes at {offset}")
    for scope, name, pc in escapes:
        print(f"  escape: {scope} {name} {pc:08X}")


if __name__ == "__main__":
    main()
