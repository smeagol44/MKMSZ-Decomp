"""Stock floor contact 80025ED4 against the production C on a 32-bit host.

    python3 tools/run_trace.py floor_contact ROM

Three observations about the reads that exact bytes alone cannot settle.

* **The entry past the last point.** Stock floor records and synthetic
  variants are tried at, inside and beyond both ends, free, carried (+E8
  positive) and hanging (+E8 negative). The C is compiled with array bounds
  checks, so any point outside the declared five entries stops the run.
* **The stale stack word.** Each case runs twice on stock code with a
  different fill of the unused stack. The copy at 800265E0 must show both
  fills, and nothing else may differ. A path search then lists every later
  read of that copy, every call and every new stack address. The runs also
  cover a second stale read: a pull toward the exact centre normalizes a
  zero vector, which leaves the direction unwritten. Its distance is zero,
  so the product is zero for any fill.
* **Two host builds**, one with zeroed and one with patterned automatic
  storage, must agree with stock on the result, every service argument and
  every byte of the records.

Memory order is taken from the widths that the stock code uses. The square
root and the vector routine run on stock code, and the host replays their
results. Records are synthetic apart from the floors. This does not show
which cases occur in play, and it is no evidence for a 64-bit layout.
"""
import argparse
import re
import struct
import subprocess
import tempfile
from collections import Counter
from itertools import product
from pathlib import Path

from unicorn import UC_ARCH_MIPS, UC_HOOK_CODE, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32, Uc
from unicorn.mips_const import (UC_MIPS_REG_0, UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3,
                                UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0)

from floor_records import FILES, FLOOR, floors, package
from layout import read_rom, require

START, END = 0x80025ED4, 0x80026B70
STALE_LOAD, STALE_STORE, STALE_SLOT = 0x800265DC, 0x800265E0, 0x20
STACK, RETURN = 0x807F0000, 0x807FF000
FLOOR_AT, ACTOR, CONTROLLER, ROPE, OTHER = 0x80600000, 0x80601000, 0x80602000, 0x80603000, 0x80604000
SERVICES = {0x80071498: 0, 0x80070934: 1, 0x80064FA4: 2, 0x80064C18: 3, 0x80032CD4: 4}
GLOBALS = ("player_actor g_player_controller g_current_controller stage_id field_802C1884 stage_lower_bound "
           "trigger_window_max_y").split()
SIZES = {0x20: 1, 0x21: 2, 0x23: 4, 0x24: 1, 0x25: 2, 0x28: 1, 0x29: 2, 0x2B: 4}
FLAGS = ("-m32 -std=gnu89 -O1 -fno-builtin -fwrapv -fno-strict-aliasing -fno-pic -no-pie -w -Isrc/n64/include "
         "-fsanitize=bounds -fsanitize-undefined-trap-on-error").split()


def symbols():
    text = Path("config/symbols.ld").read_text()
    return {name: int(value, 16) for name, value in re.findall(r"^(\w+) = 0x([0-9A-F]{8});", text, re.M)}


NAMES = symbols()
REGIONS = [(FLOOR_AT, FLOOR), (ACTOR, 0x118), (CONTROLLER, 0x720), (ROPE, 0x720), *((NAMES[n], 4) for n in GLOBALS)]


def word_at(rom, pc):
    return int.from_bytes(rom[pc - 0x7FFFF400:][:4], "big")


def after_stale_store(rom):
    """Instructions reachable from the stale store, and those that could observe the stack."""
    seen, work, risky = set(), [STALE_STORE + 4], []
    while work:
        pc = work.pop()
        if pc in seen or not START <= pc < END:
            continue
        seen.add(pc)
        word = word_at(rom, pc)
        op, rs, imm = word >> 26, word >> 21 & 31, (word & 0x7FFF) - (word & 0x8000)
        if op == 0 and word & 63 == 8:                           # return
            seen.add(pc + 4)
        elif op == 2:
            seen.add(pc + 4)
            work.append(pc & 0xF0000000 | (word & 0x3FFFFFF) << 2)
        elif op in (1, 4, 5, 6, 7, 20, 21, 22, 23):
            work += [pc + 4, pc + 4 + imm * 4]
        else:
            work.append(pc + 4)
        load = op in SIZES and op < 0x28
        if op == 3 or op == 0 and word & 63 == 9:
            risky.append((pc, "call"))
        elif rs == 29 and load and STALE_SLOT <= imm < STALE_SLOT + 4:
            risky.append((pc, "read"))
        elif (rs == 29 or op == 0 and word >> 16 & 31 == 29) and not (op in SIZES) and op != 0x2B \
                and word != 0x27BD00D8:                          # the frame release is the one exception
            risky.append((pc, "stack address"))
    return len(seen), risky


class Stock:
    def __init__(self, rom):
        self.cpu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
        self.cpu.mem_map(0, 0x800000)
        self.cpu.mem_write(0x400, rom[0x1000:0xB4FC0])
        self.sites, self.widths = {}, {}
        for pc in range(START, END, 4):
            word = word_at(rom, pc)
            if word >> 26 in SIZES and word >> 21 & 31 != 29:
                self.sites[pc] = word >> 21 & 31, (word & 0x7FFF) - (word & 0x8000), SIZES[word >> 26]
            require(word >> 26 not in (0x22, 0x26, 0x2A, 0x2E, 0x31, 0x35, 0x39, 0x3D), "unmodeled access")
        self.cpu.hook_add(UC_HOOK_CODE, self._step, begin=START, end=END - 4)
        self.cpu.hook_add(UC_HOOK_CODE, lambda *_: self.cpu.emu_stop(), begin=RETURN, end=RETURN)
        for address in SERVICES:
            self.cpu.hook_add(UC_HOOK_CODE, self._service, begin=address, end=address)

    def reg(self, register):
        return self.cpu.reg_read(register) & 0xFFFFFFFF

    def get(self, address, size=4):
        return int.from_bytes(self.cpu.mem_read(address & 0x7FFFFF, size), "big")

    def _note(self, address, size):
        """Keep the widest access: GCC reads one byte of the flag word where the C masks it."""
        self.touched.add(address)
        start, old = self.widths.get(address, (address, 0))
        require(old == 0 or start + old >= address + size or start == address, f"overlap at {address:08X}")
        if size > old:
            for i in range(size):
                self.widths[address + i] = address, size

    def _finish(self):
        """Results of a service that ran on stock code."""
        if self.pending is not None:
            out, entry = self.pending
            if not out:
                entry += [self.reg(UC_MIPS_REG_V0), 0, 0]
            elif any(entry[1:]):
                entry += [self.get(out + 4 * i) for i in range(3)]
            else:                                                # the routine leaves its output unwritten
                entry += [0, 0, 0]
            self.pending = None

    def _step(self, cpu, pc, *_):
        pc |= 0x80000000
        self._finish()
        self.path.add(pc)
        site = self.sites.get(pc)
        if site:
            address = self.reg(UC_MIPS_REG_0 + site[0]) + site[1]
            self._note(address, site[2])
        if pc == STALE_STORE + 4:
            self.stale = self.get(self.reg(UC_MIPS_REG_SP) + STALE_SLOT)

    def _service(self, cpu, pc, *_):
        number = SERVICES[pc | 0x80000000]
        a, b, c = (self.reg(r) for r in (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2))
        require(START <= self.reg(UC_MIPS_REG_RA) < END, "nested service")
        if number == 0:
            self.log.append(entry := [0, a, 0, 0])
            self.pending = None, entry
        elif number == 1:
            self.log.append(entry := [1, *(self.get(a + 4 * i) for i in range(3))])
            self.pending = b, entry
        else:
            result = 0x40 if number == 2 else 0
            self.log.append([number, *((0, 0, 0) if number == 2 else (a, b, c) if number == 3 else (a, b, 0)),
                             result, 0, 0])
            cpu.reg_write(UC_MIPS_REG_V0, result)
            cpu.reg_write(UC_MIPS_REG_PC, self.reg(UC_MIPS_REG_RA))

    def run(self, regions, index, fill):
        self.path, self.touched, self.log, self.pending, self.stale = set(), set(), [], None, None
        self.cpu.mem_write((STACK - 0x400) & 0x7FFFFF, struct.pack(">I", fill) * 0x140)
        for (address, _), data in zip(REGIONS, regions):
            self.cpu.mem_write(address & 0x7FFFFF, data)
        for register, value in ((UC_MIPS_REG_A0, FLOOR_AT), (UC_MIPS_REG_A1, ACTOR), (UC_MIPS_REG_A2, CONTROLLER),
                                (UC_MIPS_REG_A3, index), (UC_MIPS_REG_SP, STACK), (UC_MIPS_REG_RA, RETURN)):
            self.cpu.reg_write(register, value)
        self.cpu.emu_start(START, RETURN, count=20000)
        require(self.reg(UC_MIPS_REG_PC) & 0x7FFFFF == RETURN & 0x7FFFFF and self.reg(UC_MIPS_REG_SP) == STACK,
                "no return")
        return self.reg(UC_MIPS_REG_V0), self.log, [bytes(self.cpu.mem_read(a & 0x7FFFFF, n)) for a, n in REGIONS]


def outline(record):
    count = struct.unpack_from(">i", record, 0xC)[0]
    return [struct.unpack_from(">2h", record, 0x10 + 8 * i) for i in range(count)]


def floor_shapes(rom):
    """Every distinct outline of a stock floor by point count, slope and span, a few of each."""
    found = {}
    for name in FILES:
        for i, record in enumerate(floors(package(rom, name))):
            inside = outline(record)
            kind = len(inside), any(dy for _, dy in inside)
            same = found.setdefault(kind, [])
            if len(same) < 3:
                same.append((f"{name}:{i}", record))
            if len(same) == 1:                                   # a control: the last entry is not zero
                marked = bytearray(record)
                struct.pack_into(">2h", marked, 0x10 + 8 * len(inside), 5, 9)
                same.append((f"{name}:{i} marked", bytes(marked)))
    return [entry for kind in sorted(found) for entry in found[kind]]


# Name: actor, controller and floor fields that select one way through the routine.
STATES = {
    "standing": dict(), "standing enemy": dict(hero=False), "low step": dict(flags=0x77, step=-40),
    "landing": dict(gravity=0x7851, speed=0x30000, before=-12, ahead=6),
    "landing enemy": dict(gravity=0x7851, speed=0x30000, before=-12, ahead=6, hero=False),
    "landing on carrier": dict(gravity=0x7851, speed=0x30000, before=-12, ahead=6, flags=0x300),
    "toward depth": dict(gravity=0x7851, speed=0x30000, before=-12, ahead=6, flags=0x200, z=90),
    "toward depth 1": dict(gravity=0x7851, speed=0x30000, before=-12, ahead=6, flags=0x100, z=60),
    "grab end": dict(gravity=0x7851, speed=0x30000, before=110, ahead=130, flags=0x800),
    "grab end, left": dict(gravity=0x7851, speed=0x30000, before=110, ahead=130, flags=0x800, render=0x10),
    "grab end, enemy": dict(gravity=0x7851, speed=0x30000, before=110, ahead=130, flags=0x800, hero=False),
    "dropping": dict(gravity=0x7851, speed=0x30000, before=110, ahead=130, flags=0x800, action=0x50A),
    "ledge action": dict(flags=0x800, action=0x308), "bound": dict(flags=0x4000), "solid": dict(flags=0x8000),
    "rising": dict(gravity=0x7851, speed=-0x30000), "on a rope": dict(rope=1, gravity=0x7851, speed=0x30000),
    "rope floor": dict(rope=1, speed=0), "airborne flag": dict(air=1), "far above": dict(before=-90, ahead=-90),
    "carried": dict(held=1), "carried enemy": dict(held=1, hero=False), "carried falling": dict(
        held=1, gravity=0x7851, speed=0x30000, before=-12, ahead=6), "carried elsewhere": dict(held=2),
    "hanging": dict(held=-1), "hanging falling": dict(held=-1, gravity=0x7851, speed=0x30000),
    "hanging elsewhere": dict(held=-2),
}


def cases(rom):
    for (label, record), (state, given) in product(floor_shapes(rom), STATES.items()):
        inside = outline(record)
        x = struct.unpack_from(">i", record)[0]
        left, right = x + inside[0][0], x + inside[-1][0]
        places = {left + d for d in (-400, -33, -32, -1, 0, 1)} | {right + d for d in (-1, 0, 1, 32, 33, 400)}
        places |= {x + dx + d for dx, _ in inside[1:-1] for d in (-1, 0, 1)}
        for place in sorted(places):
            side = "left of" if place < left else "right end" if place == right else \
                "right of" if place > right else "inside"
            yield (label, state, side), regions(record, place, **given), 7


def regions(record, x, hero=True, flags=0, step=0, gravity=0, speed=0, before=0, ahead=0, z=0, render=0, action=0x303,
            rope=0, air=0, held=0, index=7):
    floor, actor = bytearray(record), bytearray(0x118)
    controller, partner = bytearray(0x720), bytearray(0x720)

    def put(target, offset, value, size=4):
        target[offset:offset + size] = (value & (1 << 8 * size) - 1).to_bytes(size, "big")

    _, base, depth = struct.unpack_from(">3i", record)
    put(floor, 0x94, flags)
    put(floor, 0xB4, step)
    put(floor, 0xAC, base + 500)
    for offset, value in ((0x2C, x), (0x38, x - 3), (0x30, base + ahead), (0x3C, base + before),
                          (0x34, depth + z), (0x40, depth + z)):
        put(actor, offset, value << 8)
    for offset, value in ((0x10, gravity), (0x18, speed), (0x14, 0x20000), (0x8C, render), (0xD8, 60),
                          (0xE8, index if held == 1 else index + 1 if held == 2 else
                           ~index if held == -1 else ~(index + 1) if held == -2 else 0)):
        size = 2 if offset == 0x8C else 4
        put(actor, offset, value, size)
    for offset, value, size in ((0x644, ROPE, 4), (0x6AA, action, 2), (0x6B0, rope, 2), (0x6B2, air, 2),
                                (0x6E0, ACTOR, 4)):
        put(controller, offset, value, size)
    put(partner, 0x668, 9)
    put(partner, 0x66C, 5)
    words = dict(player_actor=ACTOR if hero else OTHER, g_player_controller=CONTROLLER if hero else OTHER,
                 g_current_controller=OTHER, stage_id=0, field_802C1884=0x7FFF0000)
    return [bytes(floor), bytes(actor), bytes(controller), bytes(partner),
            *(struct.pack(">I", words.get(n, 0)) for n in GLOBALS)]


def swap(data, address, widths):
    out, at = bytearray(data), 0
    while at < len(data):
        start, size = widths.get(address + at, (address + at, 1))
        out[at:at + size] = data[at:at + size][::-1]
        at += size
    return bytes(out)


def host(folder, name, option):
    program = folder / name
    (folder / "floor_contact_layout.h").write_text(
        "#define REGIONS { " + ", ".join(f"{{ {a:#x}u, {n} }}" for a, n in REGIONS) + " }\n")
    data = [*GLOBALS, "player_catch_floor_end_process"]
    subprocess.run(["gcc", f"-I{folder}", *FLAGS, option, "src/n64/resident/combat/floor_contact.c",
                    str(Path(__file__).with_name("floor_contact_host.c")), "-o", str(program),
                    *(f"-Wl,--defsym={n}={NAMES.get(n, 0x80025E48):#x}" for n in data)], check=True)
    return program


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    count, risky = after_stale_store(rom)
    require(not risky, f"the stale copy could be observed: {risky}")
    print(f"stale copy: {count} instructions can follow it. None reads it, calls out or takes a stack address")

    stock, runs, seen, past, covered = Stock(rom), [], Counter(), Counter(), set()
    for label, given, index in cases(rom):
        first = stock.run(given, index, 0x5A5A5A5A)
        stale = stock.stale
        covered |= stock.path
        last = FLOOR_AT + 0x10 + 8 * len(outline(given[0]))
        require(not any(last + 8 <= a < FLOOR_AT + 0x94 for a in stock.touched), f"{label}: read past the entry")
        if last + 2 in stock.touched:
            held = struct.unpack_from(">i", given[1], 0xE8)[0]
            past["free" if held == 0 else "carried" if held > 0 else "hanging"] += 1
        second = stock.run(given, index, 0x13579BDF)
        require(first == second, f"{label}: the stack fill changes the outcome")
        wrote = not any(entry[0] == 1 for entry in first[1])     # delta was never filled
        if stale is not None and wrote:
            require((stale, stock.stale) == (0x5A5A5A5A, 0x13579BDF), f"{label}: the control does not reach the copy")
            seen["copies of a stale word"] += 1
        seen["zero pulls"] += any(entry[0] == 1 and not any(entry[1:4]) for entry in first[1])
        seen["held" if first[0] else "not held"] += 1
        seen[label[2]] += 1
        runs.append((label, given, index, first))
    print(f"stock: {len(runs)} cases, each with two stack fills,", dict(seen))
    print("stock: reads of the entry after the last point:", dict(past), "and none beyond it")
    print(f"instructions executed: {len(covered)} of {(END - START) // 4}")

    blob = bytearray()
    for _, given, index, (_, log, _) in runs:
        blob += struct.pack("<5I", FLOOR_AT, ACTOR, CONTROLLER, index, len(log))
        blob += b"".join(struct.pack("<7I", *entry) for entry in log)
        blob += b"".join(swap(data, a, stock.widths) for (a, _), data in zip(REGIONS, given))
    size = 12 + sum(n for _, n in REGIONS)
    with tempfile.TemporaryDirectory() as directory:
        for name in ("zero", "pattern"):
            program = host(Path(directory), name, f"-ftrivial-auto-var-init={name}")
            done = subprocess.run([str(program)], input=bytes(blob), capture_output=True)
            require(done.returncode == 0, f"host stopped with {done.returncode} after "
                    f"{len(done.stdout) // size} cases: {runs[min(len(done.stdout) // size, len(runs) - 1)][0]}")
            require(len(done.stdout) == size * len(runs), "short answer")
            for i, (label, _, _, (result, log, after)) in enumerate(runs):
                answer = done.stdout[i * size:(i + 1) * size]
                want = struct.pack("<3I", result, len(log), 1)
                want += b"".join(swap(data, a, stock.widths) for (a, _), data in zip(REGIONS, after))
                require(answer == want, f"{name} build differs from stock at {label}")
            print(f"host C, {name} automatic storage: {len(runs)} of {len(runs)} agree, no index outside five entries")
        text = Path("src/n64/include/floor_contact.h").read_text()
        require("points[5]" in text, "the declared entry count changed")
        Path(directory, "floor_contact.h").write_text(text.replace("points[5]", "points[4]").replace(
            "pad38[0x5C]", "pad30[0x64]"))
        done = subprocess.run([str(host(Path(directory), "short", "-ftrivial-auto-var-init=zero"))], input=bytes(blob),
                              capture_output=True)
        require(done.returncode < 0, "the bounds check does not see a four-entry array overrun")
        print("control: with four declared entries the bounds check stops the host")


if __name__ == "__main__":
    main()
