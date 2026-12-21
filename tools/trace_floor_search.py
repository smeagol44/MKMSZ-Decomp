"""Compare the stock endpoint search with an independent projection over stage floors."""
from argparse import ArgumentParser
from collections import Counter
from struct import unpack_from

from unicorn import UC_ERR_READ_PROT, UC_HOOK_CODE, UC_PROT_EXEC, UcError
from unicorn.mips_const import UC_MIPS_REG_0, UC_MIPS_REG_PC

from engine_contracts import CURRENT, OBJECT, PARENT, Probe, ROW, phys
from layout import read_rom, require
from trace_prison_intro import payload
from trace_rope_contact import FILES

ENTRY, TABLE, COUNT, ENABLED = 0x8004B71C, 0x800C2568, 0x80290998, 0x801AE580
STRIDE = 0xB8


def query(p, width, x, y):
    result = p.run(ENTRY, args=(width, x & 0xFFFFFFFF, y & 0xFFFFFFFF))[0]
    return -1 if result == 0xFFFFFFFF else result


def stages(rom):
    counts = Counter()
    queries = 0
    for name in FILES:
        package = payload(rom, name)
        magic, walls = unpack_from(">II", package)
        size_at = 8 + walls*0x3C
        count = unpack_from(">I", package, size_at)[0]
        start = size_at + 4
        data = package[start:start + STRIDE*count]
        require(magic == 0x112233 and count and len(data) == STRIDE*count, name)
        p = Probe(rom)
        p.put(TABLE, ROW)
        p.put(COUNT, count)
        p.cpu.mem_write(phys(ROW), bytes(data))
        # Enable all rows regardless of the runtime stage script.
        p.fill(ENABLED, count, 1)
        rows = []
        for i in range(count):
            base = i*STRIDE
            x, y, _, n = unpack_from(">iiiI", data, base)
            counts[n] += 1
            require(2 <= n <= 4, ("point count", name, i, n))
            left = x + unpack_from(">h", data, base + 16)[0]
            right = x + unpack_from(">h", data, base + 16 + (n-1)*8)[0]
            rows.append((left, right, y))
        for left, right, y in rows:
            for width, x in ((0, left), (0, right), (2, right), (48, (left + right)//2)):
                candidates = [(base_y, i) for i, (lo, hi, base_y) in enumerate(rows)
                              if base_y >= y and lo + width//2 <= x <= hi - width//2]
                expected = min(candidates)[1] if candidates else -1
                require(query(p, width, x, y) == expected, (name, width, x, y, expected))
                queries += 1
    print(f"{len(FILES)} geometry packages, {counts} point counts, {queries} endpoint searches")


def synthetic(rom):
    p = Probe(rom)
    p.put(TABLE, ROW)
    p.put(COUNT, 3)
    p.fill(ENABLED, 3, 1)
    for i, y in enumerate((120, 100, 100)):
        base = ROW + STRIDE*i
        p.put(base, 200)
        p.put(base + 4, y)
        p.put(base + 8, 0x70000000 if i == 1 else 0)
        p.put(base + 12, 3)
        p.put(base + 16, 0xFFE8, 2)
        p.put(base + 24, 4, 2)
        p.put(base + 26, 0x7FFF, 2)
        p.put(base + 32, 24, 2)
    require(query(p, 49, 200, 100) == 1, "nearest tie and arithmetic half-width")
    require(query(p, 50, 200, 100) == -1, "width exclusion")
    p.put(ENABLED + 1, 0, 1)
    require(query(p, 48, 200, 100) == 2, "disabled first tie")
    require(query(p, 48, 200, 101) == 0, "below tied rows")
    require(query(p, 0, 200, 121) == -1, "no base below")


def caller_reads(rom):
    # Exercise each additional unchecked caller with a second-row hit,
    # a readable preceding page and a protected preceding page.
    for entry, load in ((0x80048D90, 0x80048E14), (0x80057478, 0x8005778C),
                        (0x80059070, 0x800590D0), (0x800594A8, 0x8005950C)):
        for mode in ("hit", "before", "fault"):
            p = Probe(rom)
            p.put(CURRENT, PARENT)
            p.put(PARENT + 0x6E0, OBJECT)
            p.put(OBJECT + 0x78, 15, 2)
            p.put(OBJECT + 0x2C, 0x50000)
            p.put(OBJECT + 0x30, 0x40000)
            p.put(TABLE, ROW)
            p.put(COUNT, 2)
            p.put(ENABLED + 1, int(mode == "hit"), 1)
            p.put(ROW + STRIDE + 4, 0x440)
            p.put(ROW + STRIDE + 12, 2)
            p.put(ROW + STRIDE + 24, 0x1800, 2)
            p.put(ROW - 0xB4, 0xFFEEDDCC)
            if mode == "fault":
                p.cpu.mem_protect(phys(ROW) - 0x1000, 0x1000, UC_PROT_EXEC)
            seen = []

            def capture(*_):
                op = p.get(load)
                require(op >> 26 == 0x23 and (op & 0xFFFF) == 4, "Y word")
                seen.append((p.reg(UC_MIPS_REG_0 + (op >> 21 & 31)) + 4) & 0xFFFFFFFF)

            p.cpu.hook_add(UC_HOOK_CODE, capture, begin=load, end=load)
            try:
                p.run(entry, load + 4, args=(OBJECT,))
            except UcError as err:
                require(mode == "fault" and err.errno == UC_ERR_READ_PROT and
                        p.reg(UC_MIPS_REG_PC) == load, (hex(entry), "read fault"))
            else:
                result = p.reg(UC_MIPS_REG_0 + (p.get(load) >> 16 & 31))
                require(mode != "fault" and result == (0x440 if mode == "hit" else 0xFFEEDDCC),
                        (hex(entry), "loaded word"))
            require(seen == [ROW + (STRIDE + 4 if mode == "hit" else -0xB4)],
                    (hex(entry), mode, seen))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    stages(image)
    synthetic(image)
    caller_reads(image)
