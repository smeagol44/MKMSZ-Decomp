"""Bounded slice tests for the two open questions in docs/campaigns/tasks/task11.md."""

import sys
from pathlib import Path
from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (
    UC_MIPS_REG_A2,
    UC_MIPS_REG_GP,
    UC_MIPS_REG_PC,
    UC_MIPS_REG_RA,
    UC_MIPS_REG_S3,
    UC_MIPS_REG_V0,
)

sys.path.insert(0, str(Path("tools").resolve()))
from behavior import Machine
from layout import read_rom, require
from ports import load_ps


def run(cpu, start, end):
    hook = cpu.hook_add(UC_HOOK_CODE, lambda uc, pc, *_: uc.emu_stop() if pc == end else None)
    cpu.emu_start(start, 0x803FFFFC, count=100)
    cpu.hook_del(hook)
    require(
        cpu.reg_read(UC_MIPS_REG_PC) == end,
        (hex(start), hex(end), hex(cpu.reg_read(UC_MIPS_REG_PC))),
    )


def save(m):
    start, end, base = (
        (0x8004F9B0, 0x8004FA74, 0x800D79F4) if m.ps else (0x8007878C, 0x8007884C, 0x800AECB4)
    )
    labels = {1: 0, 2: 3, 3: 1, 4: 2, 5: 4, 8: 5, 9: 6}
    for incoming in (0x12345678, 0x87654321):
        for i in (*range(11), 0xFFFFFFFF):
            m.cpu.reg_write(UC_MIPS_REG_S3, incoming)
            m.cpu.reg_write(UC_MIPS_REG_V0, i)
            run(m.cpu, start, end)
            expected = base + 8 * labels[i] if i in labels else incoming
            require(m.cpu.reg_read(UC_MIPS_REG_A2) == expected, (m.ps, i))


def empty(m):
    # Execute real allocator with a zero free head. Skip only the N64 cleanup call.
    current, actor, low = (0xD8118, 0x3E0, 0x408) if m.ps else (0x2ECE20, 0x6E0, 0x708)
    m.write(current, (0x80180000,))
    m.write(0x180000 + actor, (0x80190000,))
    m.write(low, (0xDEADBEEF,))
    if m.ps:
        m.cpu.reg_write(UC_MIPS_REG_GP, 0x800D75AC)
        run(m.cpu, 0x8007CAD4, 0x8007CB1C)
        require(m.read(0xD7BE4, 1) == (0,), "PS1 result")
    else:
        run(m.cpu, 0x8005F2A0, 0x80024B00)
        require(m.read(0xB8D1C, 1) == (0,), "N64 result")
        run(m.cpu, m.cpu.reg_read(UC_MIPS_REG_RA), 0x8005F338)
    require(m.read(low, 1) == (1,), (m.ps, "low store"))


if __name__ == "__main__":
    for m in (
        Machine(read_rom(sys.argv[1])[0x1000:0xB4FC0], False),
        Machine(load_ps(sys.argv[2])[0], True),
    ):
        save(m)
        empty(m)
    print("24 paired save slices and paired forced empty-list store passed")
