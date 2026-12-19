"""Bounded N64 calls for three resident loops with synthetic records."""
import argparse
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_SP)

from behavior import Machine, RETURN
from layout import read_rom, require

PARENT, PLAYER, CHILD = 0x180000, 0x181000, 0x182000
SOURCE, COPY, TRIGGER = 0x183000, 0x184000, 0x185000
WAIT, RESTORE = 0x80028794, 0x8007CA9C
KSEG0 = 0x80000000


def fixture(code):
    m = Machine(code, False)
    m.cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
    m.cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    m.write(0x111EAC, [KSEG0 + PARENT])  # Sentinel
    m.write(0x2ECE20, [KSEG0 + PARENT])
    m.cpu.mem_write(0x2C1A86, b"\0\1")
    m.write(PARENT + 0x6E0, [KSEG0 + SOURCE])
    return m


def run(m, entry, expected, resume=None):
    """Execute through the last expected yield or scheduler transfer."""
    seen = []

    def intercept(cpu, pc, size, data):
        seen.append(cpu.reg_read(UC_MIPS_REG_A0) if pc == WAIT else "restore")
        if pc != WAIT or len(seen) == len(expected):
            cpu.emu_stop()
        else:
            if resume:
                resume()
            cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    for target in (WAIT, RESTORE):
        m.cpu.hook_add(UC_HOOK_CODE, intercept, begin=target, end=target)
    m.cpu.emu_start(entry, RETURN, count=5000)
    require(seen == expected, (hex(entry), seen, expected))


def follow(code):
    m = fixture(code)
    m.write(0x2D0E34, [0])
    run(m, 0x8005DDF8, ["restore"])
    require(m.read(0x111DC8, 1) == (KSEG0 + PARENT,), "failed actor allocation")
    require(m.read(0x111EAC, 1) == (0,), "removed parent")

    m = fixture(code)
    m.write(0x2D0E34, [KSEG0 + COPY])
    m.write(PARENT + 0x714, [5, 0xFFFFFFFD])
    m.write(SOURCE, [0x1234])
    m.write(SOURCE + 0x2C, [8, 9])

    def move():
        require(m.read(COPY + 0x2C, 2) == (13, 6), "first offset")
        m.write(SOURCE + 0x2C, [0xFFFFFFFD, 0])
        m.write(SOURCE + 0x114, [0x12345678])

    run(m, 0x8005DDF8, [2, 2], move)
    require(m.read(0x111C98, 1) == (KSEG0 + COPY,), "active list")
    require(m.read(COPY, 1) == (0,), "preserved next link")
    require(m.read(COPY + 0x114, 1) == (0x12345678,), "last word")
    require(m.read(COPY + 0x2C, 2) == (2, 0xFFFFFFFD), "wrapped offset")


def slot(code, left, blocked, free):
    m = fixture(code)
    m.write(0x2C1AC0, [KSEG0 + PLAYER])
    m.write(PARENT, [KSEG0 + PLAYER])
    m.cpu.mem_write(0x2C1A86, b"\0\2")
    m.write(PLAYER + 0x6E0, [KSEG0 + SOURCE])
    m.cpu.mem_write(SOURCE + 0x8C, struct.pack(">H", 16 if left else 0))
    m.write(0x111DC8, [KSEG0 + CHILD if free else 0])
    m.write(0x2ECD7C, [0x6400])
    m.write(0x2E8228, [blocked])
    m.write(0x1114F4, [KSEG0 + TRIGGER])
    x = -768 if left else 768
    for i in range(blocked):
        m.write(TRIGGER + i * 0x3C, [x & 0xFFFFFFFF, 100, 0, 2, 2, 0, 0x1000])
        x = -x
    run(m, 0x80063388, [30, 60])
    spawned = free and blocked < 2
    require(m.read(PARENT, 1) == (KSEG0 + CHILD if spawned else KSEG0 + PLAYER,), "clone link")
    if spawned:
        require(m.read(CHILD, 1) == (KSEG0 + PLAYER,), "preserved player link")
        require(m.read(CHILD + 8, 1) == (0x8002F264,), "child entry")
        require(m.read(CHILD + 0x6E0, 2) == (0x21, 0), "numeric argument")
        require(m.read(CHILD + 0x714, 2) == (x * 256 & 0xFFFFFFFF, 0x6400), "child position")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)[0x1000:0xB4FC0]
    run(fixture(image), 0x8005DDC4, [6, 6])
    follow(image)
    for facing in (True, False):
        for count in range(3):
            for available in (False, True):
                slot(image, facing, count, available)
    print("N64 passed 1 wait, 2 actor and 12 slot cases")
