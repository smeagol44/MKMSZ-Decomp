"""Paired resident checks. Use stock code, synthetic controllers and no stage loader."""
import argparse
import struct
from itertools import product

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_S4, UC_MIPS_REG_SP, UC_MIPS_REG_V1)

from layout import read_rom, require
from ports import JR, load_ps
from workpkg import tail_references
from traces.actors.trace_resident_pairs import ACTOR, CTRL, DATA, K0, MASK, OTHER, call, machine


def scaling(m):
    bounds = (0x8007A818, 0x8007A880) if m.ps else (0x8005D9EC, 0x8005DA5C)
    factors = (-2**31, -0x1234567, -129, -1, 0, 1, 127, 128, 129, 65535, 2**31 - 1)
    for start, factor in product(range(256), factors):
        expected = bytearray((i + start) & 255 for i in range(48))
        m.cpu.mem_write(DATA, bytes(expected))
        for offset in (4, 5, 6):
            word = (expected[offset] * factor) & MASK
            signed = word - 2**32 if word >= 2**31 else word
            expected[offset] = int(signed / 128) & 255
        call(m, *bounds, K0 + DATA, factor)
        require(m.cpu.mem_read(DATA, len(expected)) == expected, "single triple")


def airborne(m):
    """Stop at the partner install, before the platform-specific sound paths."""
    if m.ps:
        start, partner, install, offset = 0x8005F288, 0x8005F480, 0x80045454, 0x300
        callees = (0x80038604, 0x80044C10, 0x80041D78, 0x80043958,
                   0x800389B8, 0x80043980, 0x80044610, 0x80041E48)
    else:
        start, partner, install, offset = 0x80054880, 0x80054A08, 0x80032CD4, 0x600
        callees = (0x80028488, 0x80032734, 0x8002FE54, 0x80031724,
                   0x80028794, 0x8003174C, 0x800321D0, 0x8002FF18)
    counts = dict(zip(callees, (2, 3, 2, 1, 1, 0, 4, 0), strict=True))
    cpu = m.cpu
    events = []

    def intercept(cpu, pc, size, data):
        if pc not in counts:
            return
        args = tuple(cpu.reg_read(UC_MIPS_REG_A0 + i) for i in range(counts[pc]))
        if pc == callees[6]:
            args += m.read(cpu.reg_read(UC_MIPS_REG_SP) - K0 + 16, 2)
        if pc == callees[5]:
            require(m.read(ACTOR + 0x18, 1) == (0xFFEF147B,), "initial phase")
            m.write(ACTOR + 0x18, [0])
        events.append(args)
        cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    hook = cpu.hook_add(UC_HOOK_CODE, intercept)
    for target in (CTRL, DATA):
        events.clear()
        cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
        cpu.reg_write(UC_MIPS_REG_S4, K0 + target)
        for i, arg in enumerate((11, 22, 33, 44)):
            cpu.reg_write(UC_MIPS_REG_A0 + i, arg)
        m.write(CTRL + offset + 0x40, [K0 + OTHER])
        m.write(ACTOR + 0x30, [0xFFDD1234])
        cpu.emu_start(start, install, count=200)
        require(cpu.reg_read(UC_MIPS_REG_PC) == install, "partner install")
        require(events == [(0, 0x8000), (K0 + CTRL, K0 + ACTOR, 0x1CCCC), (0, 30), (15,),
                           (1,), (), (K0 + ACTOR, 13, 13, 0x8000, 5, MASK), ()], "motion calls")
        require(m.read(target + offset + 0x90, 4) == (11, 44, 33, 22), "s4 destination")
        require(m.read(CTRL + offset + 0xB4, 1) == (0xFFFFFFDD,), "floor")
        require(cpu.reg_read(UC_MIPS_REG_A0) == K0 + OTHER and
                cpu.reg_read(UC_MIPS_REG_A0 + 1) == partner, "install arguments")
    cpu.hook_del(hook)

    for word in (0x7FFF, 0x8000, 0xFFFF, 159, 160, 0x123400A0):
        m.write(ACTOR + 0x2C, [0xCAFE, 0xBABE])
        cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
        cpu.reg_write(UC_MIPS_REG_V1, word)
        cpu.emu_start(partner, callees[2], count=30)
        require(cpu.reg_read(UC_MIPS_REG_PC) == callees[2], "partner stream selection")
        side = (word & 0x7FFF) - (word & 0x8000)
        x = 0x106 if side < 160 else 0x39
        require(m.read(ACTOR + 0x2C, 2) == ((x << 16) | 0xCAFE, 0x00EFBABE), "v1 placement")


def waits(m):
    """Run both loop headers and back edges, skipping PS1 drawing work."""
    if m.ps:
        starts = (0x8007FA14, 0x8007FD8C, 0x80080308)
        wait, clone, arg = 0x800389B8, 0x8003846C, 0x418
        targets = (0x8007C5AC, 0x80080374)
    else:
        starts = (0x80061F44, 0x80061F6C, 0x80061FA8)
        wait, clone, arg = 0x80028794, 0x8002830C, 0x718
        targets = (0x8005ED88, 0x80062010)
    cpu = m.cpu
    calls = []

    def intercept(cpu, pc, size, data):
        if not m.ps and pc == head and calls and calls[-1] == 2:
            cpu.emu_stop()
            return
        if pc != wait:
            return
        calls.append(cpu.reg_read(UC_MIPS_REG_A0))
        cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    hook = cpu.hook_add(UC_HOOK_CODE, intercept)
    for i, entry in enumerate(starts[:2]):
        require(m.read(entry - K0 - 8, 1) == (JR,), "preceding return")
        cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
        cpu.mem_write(0x1BFF00, b"\xa5" * 256)
        calls.clear()
        if m.ps:
            cpu.emu_start(entry, 0x8009A418, count=100)
            require(cpu.reg_read(UC_MIPS_REG_PC) == 0x8009A418, "PS1 setup")
            # Supply scratch space for the first tail's final draw-list store.
            cpu.reg_write(UC_MIPS_REG_A0 + 1, K0 + DATA)
            tail, head = ((0x8007FD38, 0x8007FA6C), (0x800802C4, 0x8007FDE4))[i]
            cpu.emu_start(tail, head, count=30)
        else:
            head = (0x80061F4C, 0x80061F88)[i]
            cpu.emu_start(entry, 0, count=30)
        require(cpu.reg_read(UC_MIPS_REG_PC) == head, "wait back edge")
        require(calls == ([30, 2] if i else [2]), "wait arguments")
        if i:
            sp = cpu.reg_read(UC_MIPS_REG_SP) - K0
            require(cpu.mem_read(sp + 0x38, 6) == bytes(6), "cleared triple")

    spin = starts[2]
    require(m.read(spin - K0 - 8, 1) == (JR,), "last return")
    require(m.read(spin - K0, 2) == (0x08000000 | ((spin >> 2) & 0x3FFFFFF), 0),
            "closed self-jump and delay")
    for kind, target in zip((4, 11), targets, strict=True):
        cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
        cpu.mem_write(ACTOR + 0x78, struct.pack(m.fmt + "H", kind))
        m.write(CTRL + arg, [0x1234])
        cpu.emu_start(spin + 8, clone, count=40)
        require(cpu.reg_read(UC_MIPS_REG_PC) == clone, "successor clone")
        require(cpu.reg_read(UC_MIPS_REG_A0) == 0x15 and
                cpu.reg_read(UC_MIPS_REG_A0 + 1) == target, "successor arguments")
        require(m.read(CTRL + arg, 1) == ((0x2A34 if kind == 11 else 0x1234),),
                "successor offset")
    cpu.hook_del(hook)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("ps_zip")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    exe, _ = load_ps(args.ps_zip)
    require(not tail_references(rom, "global", 0x80061F44, 0x80061FB0,
                                (0x62B54, 0x62B90, 0x62BA8)), "unexpected loop reference")
    for ps in (False, True):
        m = machine(rom, exe, ps)
        scaling(m)
        airborne(m)
        waits(m)
    print("N64 and PS1 each passed 2,816 scale cases, two s4 destinations, six v1 inputs,\n"
          "two wait loops, a closed spin and both successor paths")


if __name__ == "__main__":
    main()
