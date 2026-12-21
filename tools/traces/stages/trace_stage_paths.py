"""Check stock Wind spline records and fixed-point contact boundaries."""
import argparse
from struct import unpack_from

from unicorn import UC_HOOK_CODE

from engine_contracts import OBJECT, PARENT, STACK, Probe, phys
from layout import read_rom, require
from traces.stages.trace_prison_intro import payload, word
from traces.stages.trace_rope_contact import FILES

TABLE, WORK = 0x80330000, 0x80340000
ATTACH, SOLVE = 0x80026D40, 0x80027878
STRIDE = 0x270


def paths(rom):
    wind = None
    for name in FILES:
        data = payload(rom, name)
        require(word(data, 0) == 0x112233, name)
        pos = 4
        for stride in (60, 184, 184, 60, 24):
            pos += 4 + stride * word(data, pos)
        n = word(data, pos)
        require(n == (3 if name == "7F" else 0)
                and len(data) == pos + 4 + n*STRIDE, ("last table", name))
        if n:
            wind = bytes(data[pos+4:])
    return wind


def solve(p, i, t, speed=0):
    for j, a in enumerate((WORK+4, WORK+8, WORK+12, OBJECT, WORK+16)):
        p.put(STACK + 16 + 4*j, a)
    return p.run(SOLVE, args=(i, t, speed, WORK))[0]


def check(rom):
    data = paths(rom)
    p = Probe(rom)
    p.cpu.mem_write(phys(TABLE), data)
    p.put(0x802C0FA8, TABLE)
    p.put(0x8009F738, 0, 2)
    samples = []
    p.cpu.hook_add(UC_HOOK_CODE, lambda *args: samples.append(1),
                   begin=0x80026C90, end=0x80026C90)
    for i, n in enumerate((4, 4, 1)):
        base = i*STRIDE
        require(word(data, base+4) == n and word(data, base+0x248) == 1
                and word(data, base+0x26C) == 0, "entry")
        origin = unpack_from(">iii", data, base+8)
        for segment in range(n):
            t = segment << 16
            require(solve(p, i, t) == 1 and p.get(WORK) == t, ("parameter", i, segment))
            point = unpack_from(">hhh", data, base+0x14 + (segment+1)*8)
            for j, (delta, offset) in enumerate(zip(point, origin)):
                world = ((offset + delta) << 8) & 0xFFFFFFFF
                require(p.get(WORK+4+4*j) == world, ("knot", i, segment, j))
                p.put(OBJECT+0x2C+4*j, world)
            p.put(OBJECT + 0x38, p.get(OBJECT + 0x2C))
            p.put(OBJECT + 0xDC, 0)
            samples.clear()
            require(p.run(ATTACH, args=(TABLE+base, OBJECT, PARENT, i), count=150000)[0] == 1
                    and len(samples) == 2 + 17*2 and p.get(OBJECT+0xDC) == i+1
                    and p.get(OBJECT+0xE0) == p.get(OBJECT+0xE4), ("attach", i, segment))
            samples.clear()
            require(p.run(ATTACH, args=(TABLE+base, OBJECT, PARENT, i))[0] == 1
                    and not samples, "already attached")
            scale = word(data, base + 0x194 + 4*segment)
            require(solve(p, i, t, 0x40000) == 1 and p.get(WORK) == t + (scale & ~7),
                    ("scale", i, segment))

    # Wind writers clear record 1.active and advance record 2.minimum.
    p.put(TABLE+0x4B8, 0)
    p.put(OBJECT+0xDC, 2)
    require(solve(p, 1, 0) == 0 and p.get(OBJECT+0xDC) == 2, "inactive retains actor link")
    p.put(TABLE+0x74C, 0x3C0)
    p.put(OBJECT+0xDC, 3)
    require(solve(p, 2, 0x3BF) == 0 and p.get(OBJECT+0xDC) == 0, "minimum detaches")
    require(solve(p, 2, 0x3C0) == 1, "minimum inclusive")
    # The search writes the parameter *before* the height rejection.
    p.put(OBJECT+0x30, 0x400000)
    p.put(OBJECT+0xE0, 0xDEADBEEF)
    require(p.run(ATTACH, args=(TABLE+2*STRIDE, OBJECT, PARENT, 2), count=150000)[0] == 0
            and p.get(OBJECT+0xE0) == p.get(OBJECT+0xE4) != 0xDEADBEEF
            and p.get(OBJECT+0xDC) == 0, "failed attachment is not side-effect free")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    check(read_rom(parser.parse_args().rom))
    print("12 final geometry tables, 9 segment origins, attachment, speed and rejection checks passed")
