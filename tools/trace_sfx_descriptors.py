"""Follow USA Rev 0 descriptor constructors through a synthetic one-track WESS event."""
from argparse import ArgumentParser
from struct import iter_unpack

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_SP

from engine_contracts import ARGS, Probe, phys
from layout import DELTA, read_rom, require

DESCRIPTORS, COUNT = 0x800A1730, 564
DEFAULT, EXPLICIT, CALLER = 0x80064C18, 0x80064DD0, 0x80064EC8
SLOT, TRACK, INDICES = 0x80301000, 0x80302000, 0x80303000
STATE, TABLE, ENTRIES = 0x80304000, 0x80305000, 0x80306000
ENTRY, HEADER, STREAM = 0x80309000, 0x80309100, 0x80309200
SHARED, LOCAL = 0x802C1188, 0x8030A000
CLAIM, PRODUCT = 0x8007EC4C, 0x80015F28
SYNC = {0x800008D4: 0, 0x800008DC: 0, 0x80083C3C: 0, 0x80083C7C: 0}


def row_census(p, rows):
    require(all(not high and level <= 127 and not level_range
                for _, high, level, level_range, _, _ in rows), "descriptor domain")
    claims, products = [], []

    def observe(cpu, pc, *_):
        if pc == CLAIM:
            claims.append((*map(p.reg, ARGS), p.get(p.reg(UC_MIPS_REG_SP) + 16)))
        elif pc == PRODUCT:
            products.append(pc)

    hook = p.cpu.hook_add(UC_HOOK_CODE, observe)
    try:
        for i, (sequence, _, level, _, base, bend_range) in enumerate(rows):
            require(p.run(0x80065388, args=(i,))[0] == level, "signed descriptor level")
            claims.clear()
            products.clear()
            p.fill(LOCAL, 20, 0xA5)
            p.run(CALLER, args=(i, 17, 0x42, LOCAL), stubs={**SYNC, CLAIM: 0, PRODUCT: 0})
            require(claims == [(ENTRIES + 16*sequence, sequence, 17, 0, LOCAL)], "tagged claim")
            require(len(products) == bool(bend_range), "zero range bypasses random product")
            bend = base + (1 - bend_range if bend_range else 0)
            require(p.get(LOCAL) == 11 and p.get(LOCAL + 4, 1) == level and
                    p.get(LOCAL + 5, 1) == 0x42 and p.get(LOCAL + 8, 2) == bend & 65535,
                    ("descriptor fields", i))
            require(p.get(LOCAL + 6, 2) == 0xA5A5 and
                    p.cpu.mem_read(phys(LOCAL + 10), 10) == b"\xA5" * 10, "other bytes preserved")
    finally:
        p.cpu.hook_del(hook)


def activate(p, rows, index, pc, product):
    sequence, _, level, _, base, bend_range = rows[index]
    target = LOCAL if pc == CALLER else SHARED
    p.fill(SLOT, 24, 0)
    p.fill(TRACK, 80, 0)
    p.put(STATE + 4, 0)
    p.put(SLOT + 12, INDICES)
    p.put(INDICES, 255, 1)
    p.put(ENTRIES + 16*sequence, 1, 2)
    p.put(ENTRIES + 16*sequence + 12, ENTRY)
    p.put(ENTRY, HEADER)
    p.put(ENTRY + 8, STREAM)
    p.put(HEADER + 1, 0x6A, 1)
    p.put(HEADER + 2, 123, 2)
    p.put(HEADER + 10, 48, 2)
    p.put(HEADER + 12, 120, 2)
    p.put(HEADER + 16, 2)
    p.put(target, 0x100)
    p.put(target + 11, 1, 1)
    p.run(pc, args=(index, 17, 0x4F, LOCAL if pc == CALLER else 79),
          stubs={**SYNC, PRODUCT: product})
    require(p.get(INDICES, 1) == 0 and p.get(SLOT + 2, 2) == sequence and
            p.get(SLOT + 8) == 17 and p.run(0x80064E90, args=(index,), stubs=SYNC)[0] == 3,
            "active event and tag")
    bend = base + (1 + product % (2*bend_range) - bend_range if bend_range else 0)
    require(p.get(TRACK + 4, 2) == 123 and p.get(TRACK + 6, 2) == bend & 65535 and
            p.get(TRACK + 13, 1) == (79 if pc == EXPLICIT else level) and
            p.get(TRACK + 14, 1) == 0x4F, "track overrides")
    require(p.get(target) == 11 and p.get(target + 11, 1) == 1 and
            p.get(TRACK + 12, 1) == 0x6A, "control byte present but no longer selected")


def attenuation(p):
    for base in (0, 1, 63, 100, 127):
        # Change only the RAM copy. Exercise the signed return boundary
        # and independently vary the upper byte of the halfword.
        for high in (0, 0xFE):
            p.put(DESCRIPTORS + 2, high << 8 | base, 2)
            for translated in (-128, -127, -126, -64, -63, -1, 0, 1, 63, 64, 65, 127, 128):
                p.put(0x8009A944, 123)
                x = (translated*8 - 123) & 0xFFFFFFFF
                got = p.run(0x80065318, args=(0, x))[0]
                drop = min(63, max(0, -63 - translated, translated - 64))
                require(got == (base - drop) & 0xFFFFFFFF, ("attenuation", translated, base))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    p = Probe(rom)
    p.put(0x800BA54C, STATE)
    p.put(STATE + 12, TABLE)
    p.put(TABLE + 32, ENTRIES)
    p.put(STATE + 24, SLOT)
    p.put(STATE + 28, TRACK)
    p.put(0x800A8017, 1, 1)
    p.put(0x800A801B, 1, 1)
    p.put(0x800BCE08, 581)
    begin = DESCRIPTORS - DELTA
    rows = list(iter_unpack(">HBBHHH", rom[begin:begin + 10*COUNT]))
    row_census(p, rows)
    for index in (0x3B, 0xBB, 0x17A):
        for constructor in (DEFAULT, EXPLICIT, CALLER):
            for product in (0, 599):
                activate(p, rows, index, constructor, product)
    attenuation(p)
    print("564 descriptor rows, 18 slot/track setups and 130 attenuation checks passed")
