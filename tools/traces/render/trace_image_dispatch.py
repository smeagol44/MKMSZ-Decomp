"""Run 8000322C with synthetic headers, real type 2/4 and a stubbed type 5."""
import argparse

from unicorn.mips_const import UC_MIPS_REG_S1, UC_MIPS_REG_SP, UC_MIPS_REG_V0

from engine_contracts import Probe, STACK, phys
from layout import read_rom, require

SRC = 0x80300000
DEST = 0x80310000
CURSOR = 0x800EEB8C


def check(p, tag, incoming):
    # Index 256 uses the separate magic word whose low six bits are zero.
    kind = 5 if tag == 256 else tag & 63
    cursor = DEST + (kind in (1, 3))
    expected = incoming
    after = cursor
    p.fill(SRC, 32, 0)
    p.fill(DEST, 16, 0xCC)
    p.put(SRC, 0x05000000 if tag == 256 else tag)
    p.put(CURSOR, cursor)
    p.reg(UC_MIPS_REG_S1, incoming)
    if kind == 0:
        expected = SRC + 4
    if 1 <= kind <= 5:
        expected = cursor
        after = DEST + 4
    if kind == 2:
        p.put(SRC, 8, 1)
        p.cpu.mem_write(phys(SRC + 4), b"\x02abc")
    if kind == 4:
        p.cpu.mem_write(phys(SRC + 4), b"\x05\0\0\0\xe0abc\0\0")
    if kind == 5:
        p.put(SRC + 4, 24)
        p.put(SRC + 8, (3 << 16) | 5)
        after = DEST + 32
    p.run(0x8000322C, args=(SRC,), stubs={0x80065E00: 0xBAD0})
    require(p.reg(UC_MIPS_REG_SP) == STACK and p.reg(UC_MIPS_REG_S1) == incoming, "restore")
    require(p.reg(UC_MIPS_REG_V0) == expected and p.get(CURSOR) == after, (tag, incoming))
    output = b"abc\xcc" if kind in (2, 4) else b"\xcc" * 4
    require(p.cpu.mem_read(phys(DEST), 4) == output, "decoder output")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    probe = Probe(read_rom(parser.parse_args().rom))
    for word in (0, 0xA5C30F17):
        for header in range(257):
            check(probe, header, word)
    print("514 image dispatch cases passed")
