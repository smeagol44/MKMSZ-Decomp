"""Bounded N64 stage-geometry, rope initialization and contact probes.

Run from the repository root with the clean local ROM. No game boot,
context switching, resource upload or export of original data.
"""
import argparse
from struct import unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_S0, UC_MIPS_REG_SP

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, OBJECT, PARENT, STACK, Probe, phys
from layout import DELTA, read_rom, require, rows
from packages import decode
from workpkg import tail_references

TABLE, PREVIOUS = 0x80310000, 0x80320000
WORK = 0x80111530
ENTRY = 0x800258FC
STRIDE = 0xB8
MASK = 0xFFFFFFFF
FILES = "2C 35 3A 41 48 4E 65 6F 74 7A 7F 86".split()


def geometry(rom, names=FILES):
    files = {f["id"]: f for f in rows("config/files.tsv")}
    for name in names:
        f = files[name]
        data = decode(rom[int(f["start"], 16):int(f["end"], 16)])[0]
        require(unpack_from(">I", data)[0] == 0x112233, name)
        pos = 4
        for stride in (0x3C, 0xB8):  # skip solid blocks and floors
            pos += 4 + stride * unpack_from(">I", data, pos)[0]
        n = unpack_from(">I", data, pos)[0]
        pos += 4
        records = [data[pos+i*STRIDE:pos+(i+1)*STRIDE] for i in range(n)]
        require(n <= 8 and all(len(r) == STRIDE for r in records), name)
        if n:
            yield records


def initialize(rom, records):
    p = Probe(rom)
    p.put(0x80111FF0, TABLE)
    p.put(0x80291C04, len(records))
    p.cpu.mem_write(phys(TABLE), b"".join(records))
    # Empty pool initialization through the last store before context_save.
    p.run(0x80028280, end=0x800282F4)
    p.reg(UC_MIPS_REG_SP, STACK)
    # Generic copy-and-spawn loop after image setup. Synthetic free actors,
    # palette service returns 128. Stop at each process's first active test.
    p.run(0x8003671C, end=0x80036808)
    for i, r in enumerate(records):
        node = p.run(0x80028510, args=(0x180+i, 0xFFFF))[0]
        work = WORK + i*STRIDE
        require(node and p.get(node+8) == 0x80036964 and
                p.get(node+0x714) == i and p.get(node+0x718) == work, "clone")
        p.put(CURRENT, node)
        p.put(FREE_ACTOR, 0x80330000 + i*0x118)
        p.run(0x80036964, end=0x80036B5C, stubs={0x8001C528: 128})
        p.reg(UC_MIPS_REG_SP, STACK)
        count = unpack_from(">I", r, 12)[0]
        require(count in (2, 8) and p.get(work+12) == 2, "point counts")
        require(p.get(work) == p.get(TABLE+i*STRIDE) and
                p.get(work+4) == p.get(TABLE+i*STRIDE+4) and
                p.get(work+0x38) == unpack_from(">I", r, 0x38)[0] and
                p.get(work+0x40) == unpack_from(">I", r, 0x38+(count-1)*8)[0] and
                p.get(work+0x12, 2) == unpack_from(">H", r, 0x12)[0], "endpoints")
        require(p.get(node+0x644) == 0 and p.get(node+0x680) == i, "rope slots")

    # Disable every record to observe all caller iterations, even those
    # after an otherwise successful attachment.
    p.put(CURRENT, PARENT)
    p.put(0x802C1AC0, PARENT)
    p.put(0x802E73DC, OBJECT)
    p.put(PARENT+0x654, 1, 2)
    expected = []
    for i in range(len(records)):
        p.put(TABLE+i*STRIDE+0x12, 0, 2)
        expected.append((TABLE+i*STRIDE, OBJECT, i, PARENT, i))
    actual = []

    def at_entry(*_):
        actual.append(tuple(p.reg(reg) for reg in (*ARGS, UC_MIPS_REG_S0)))

    hook = p.cpu.hook_add(UC_HOOK_CODE, at_entry, begin=ENTRY, end=ENTRY)
    p.run(0x80024BA8, end=0x80024CDC, args=(OBJECT, 0xFFFFF000, 0x1000))
    p.cpu.hook_del(hook)
    require(actual == expected, ("caller arguments, s0", actual))
    p.reg(UC_MIPS_REG_SP, STACK)
    return p


def check(p, i, r):
    record = TABLE + i*STRIDE
    node = p.run(0x80028510, args=(0x180+i, 0xFFFF))[0]
    x, y, _, count = unpack_from(">4i", r)
    points = [unpack_from(">hh", r, 0x38+8*j) for j in range(16)]
    top = y + points[0][1]
    bottom = y + points[count-1][1]
    inputs, projections = [], []

    def observe(cpu, pc, *_):
        if pc == 0x80070934:
            inputs.append(tuple(p.get(p.reg(ARGS[0])+k) for k in (0, 4, 8)))
        else:
            projections.append(p.get(p.reg(ARGS[1])))

    hooks = [p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
             for pc in (0x80070934, 0x80027E90)]

    def contact(pos, before, after, expected, *, active=1, attached=0,
                action=0, flags=0, slope=0, occupied=False):
        # before and after are relative to the expected attachment X.
        target = x + (points[count-1][0] if pos > bottom else
                      (((pos-y)*slope + 2**31) % 2**32 - 2**31) >> 17)
        p.put(record+0x12, active, 2)
        p.put(record+0x14, flags)
        p.put(node+0x644, PREVIOUS if occupied else 0)
        p.put(PREVIOUS+0x644, node if occupied else 0)
        p.put(node+0x670, slope & MASK)
        p.put(node+0x69C, 123)
        p.put(PARENT+0x69C, 123)
        p.put(PARENT+0x6AA, action, 2)
        p.put(PARENT+0x6B0, attached, 2)
        p.put(PARENT+0x6B4, 5)
        p.put(PARENT+8, 0)
        p.put(OBJECT+0x7C, OBJECT+0x108)
        p.put(OBJECT+0x10E, 67, 2)
        p.put(OBJECT+0x10, 1)
        p.put(OBJECT+0x14, (-1234) & MASK)
        p.put(OBJECT+0x18, 2)
        p.put(OBJECT+0xEC, 3, 2)
        p.put(OBJECT+0x38, ((target+before) << 8) & MASK)
        p.put(OBJECT+0x2C, ((target+after) << 8) & MASK)
        p.put(OBJECT+0x30, (pos << 8) & MASK)
        p.put(OBJECT+0x3C, (pos << 8) & MASK)
        frame = STACK-0x120
        p.put(frame+0x20, 0xF1234567)
        p.put(frame+0x50, 0x76543210)
        p.put(frame+0x54, 0x80000000)
        p.reg(UC_MIPS_REG_S0, i)
        projections.clear()
        inputs.clear()
        got = p.run(ENTRY, args=(record, OBJECT, i, PARENT))[0]
        require(got == expected, ("contact", i, pos, before, after, got))
        if attached and top <= pos <= bottom + 96 and active:
            j = sum(pos >= y + dy + 96 for dx, dy in points[:count])
            prev = j-1 if j else i
            edge = tuple((a-b) & MASK for a, b in zip(points[j], points[prev])) + (0,)
            require(inputs == [edge] and len(projections) == 1, ("edge", inputs, edge))
            if not any(edge):
                require(projections == [0xF1234567], "zero edge preserves stack")
            require(p.get(PARENT+0x6B4) == 0x7FBC00 and not p.get(PARENT+8), "stay")
        elif not got or attached:
            require(p.get(PARENT+0x6B4) == 5 and not p.get(PARENT+8), "no installation")
        else:
            require(len(inputs) == 2 and inputs[1] == ((after-before) & MASK, 0, 0), "delta")
            if not any(inputs[0]):
                require(p.get(frame+0x60) == 0x80000000 and
                        p.get(frame+0x64) == 0x76543210, "zero edge normal")
            require(p.get(PARENT+8) == 0x80025E48 and p.get(PARENT+0x6B0, 2) == 1 and
                    p.get(PARENT+0x6B4) == (pos << 8) & MASK, "install")
            require(p.get(PARENT+0x644) == node and p.get(node+0x644) == PARENT and
                    not any(p.get(a+off) for a, off in ((node, 0x69C), (PARENT, 0x69C),
                                                       (PREVIOUS, 0x644))), "links")
            values = (-1234 >> 4, target, pos-24-67, pos-top, pos-top, 0, 4096)
            require(all(p.get(node+0x65C+j*4) == v & MASK
                        for j, v in enumerate(values)), "rope data")
            require(all(p.get(OBJECT+k) == (target << 8) & MASK for k in (0x2C, 0x38)) and
                    not any(p.get(OBJECT+k) for k in (0x10, 0x14, 0x18)) and
                    not p.get(OBJECT+0xEC, 2), "actor data")

    for pos in (top, top+95, top+96, bottom+95, bottom+96):
        contact(pos, 0, 0, 1, attached=1)
    for pos in (top-1, bottom+97):
        for attached in (0, 1):
            contact(pos, 0, 0, attached, attached=attached)
    contact(top, 0, 0, 0, active=0, attached=1)
    for sign in (-1, 1):
        contact(top+200, sign*31, sign*31, 1, slope=sign*4096)
        contact(top+200, sign*32, sign*32, 0)
        contact(bottom+96, -sign*70, sign*70, 1, occupied=True)
        contact(top, -sign*70, sign*70, 0, flags=0x8000, action=0x30A)
    contact(bottom, 0, 0, 1, slope=0x71FFFFFF)
    contact(top, 0, 0, 0, action=0x200)
    contact(top, 0, 0, 1, action=0x202)
    contact(top, 0, 0, 0, action=0x2FF)
    contact(top, 0, 0, 1, action=0x300)
    contact(top, 0, 0, 0, flags=0x8000)
    contact(top, 0, 0, 1, flags=0x8000, action=0x30A)
    for hook in hooks:
        p.cpu.hook_del(hook)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    skip = set(range(ENTRY-DELTA, 0x80025E48-DELTA, 4))
    refs = tail_references(rom, "global", ENTRY, 0x80025E48, skip)
    require(refs == ["global 80024CA8 (ROM 0258A8): transfer to 800258FC"], refs)
    total = active = 0
    for records in geometry(rom):
        p = initialize(rom, records)
        for i, record in enumerate(records):
            check(p, i, record)
            total += 1
            active += bool(unpack_from(">H", record, 0x12)[0])
    require((total, active) == (18, 16), (total, active))
    print(f"Passed {len(FILES)} packages, {total} rope records, {active} initially active")


if __name__ == "__main__":
    main()
