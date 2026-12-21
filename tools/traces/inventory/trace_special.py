"""Trace the two direct inventory call sites outside the manager's callback families."""

import argparse
import struct

from elftools.elf.elffile import ELFFile
from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (
    UC_MIPS_REG_A0,
    UC_MIPS_REG_PC,
    UC_MIPS_REG_RA,
    UC_MIPS_REG_SP,
    UC_MIPS_REG_V0,
)

from behavior import EMPTY, Machine, RETURN
from layout import BASE, OUT, layout, read_rom, require
from traces.inventory.trace_pickups import ACTOR, BANK, CTRL, HERO, INPUT, PLAYER, RECORD


def trace(rom, temple, compiled, full, mode):
    m = Machine(rom[0x1000:0xB4FC0], False)
    cpu = m.cpu
    pc = 0x802EEC54 if temple else 0x800490CC
    if temple:
        region = next(r for r in layout()[0] if r.name == "overlay_temple")
        cpu.mem_write(BASE & 0x3FFFFF, rom[region.start : region.end])
    if compiled:
        name = "temple_map" if temple else "shinnok_amulet"
        with (OUT / "c" / (name + ".elf")).open("rb") as f:
            elf = ELFFile(f)
            (sym,) = elf.get_section_by_name(".symtab").get_symbol_by_name(name)
            require(sym["st_value"] == pc, name)
            cpu.mem_write(
                pc & 0x3FFFFF, elf.get_section_by_name(".text").data()[: sym["st_size"]]
            )

    def put(addr, value, t="I"):
        cpu.mem_write(addr & 0x3FFFFF, struct.pack(">" + t, value))

    m.write(m.live, [7 if full else EMPTY] * 10)
    put(0x2ECE20, CTRL)
    put(0x2C1AC0, PLAYER)
    put(CTRL + 0x6E0, ACTOR)
    put(CTRL + 0x6D8, 2, "H")
    put(CTRL + 0x6F0, 0x80001000)
    put(PLAYER + 0x6E0, HERO)
    put(PLAYER + 0x638, INPUT)
    put(INPUT, 0 if mode == "idle" else 2, "H")
    put(HERO + 0x2C, 0x6E00 if mode == "far" else 0x6DFF)
    put(PLAYER + 0x6B4, int(mode == "air"))
    put(0x2E7DC8, 0, "H")
    put(0x2E82B8, BANK)
    put(0x2D0E34, ACTOR)
    put(0x1114F4, RECORD)
    put(RECORD + 24, 0 if mode == "off" else 128)
    put(RECORD + 20, int(mode != "zero"))
    put(BANK, 0x60)
    events = []
    hooks = {
        0x80028794: 1,
        0x80028488: 2,
        0x80034658: 0,
        0x800546E8: 0,
        0x8005480C: 2,
        0x8007CB84: 2,
        0x8001C81C: 3,
        0x8001C2B4: 2,
        0x8001BDA0: 2,
        0x800304C0: 1,
        0x802EE9B8: 0,
        0x8001C424: 1,
        0x8001C898: 1,
        0x80075448: 1,
    }
    waits = 0

    def stub(uc, addr, size, _):
        nonlocal waits
        events.append(
            (addr, *(uc.reg_read(UC_MIPS_REG_A0 + i) for i in range(hooks[addr])))
        )
        if addr in (0x80075448, 0x80028488, 0x8001BDA0):
            return
        if addr == 0x80028794:
            waits += 1
            if temple and waits == 2 and mode == "trigger":
                put(RECORD + 24, 0)
            if temple and waits == 4:
                uc.emu_stop()
                return
        returns = {
            0x8001C81C: 0x140,
            0x8001C2B4: EMPTY if mode == "fail" else 512,
            0x800304C0: 2 if mode == "end" else 0,
        }
        uc.reg_write(UC_MIPS_REG_V0, returns.get(addr, 0))
        uc.reg_write(UC_MIPS_REG_PC, uc.reg_read(UC_MIPS_REG_RA))

    for addr in hooks:
        cpu.hook_add(UC_HOOK_CODE, stub, begin=addr, end=addr)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
    cpu.emu_start(pc, RETURN, count=100000)
    require(cpu.reg_read(UC_MIPS_REG_PC) == RETURN or temple and waits == 4, "timeout")
    awarded = mode in ("trigger", "zero", "end", "near")
    want = 13 if temple else 35
    require(events.count((0x80075448, want)) == awarded, (mode, events[-8:]))
    require(m.read(m.live, 1)[0] == (7 if full else want if awarded else EMPTY), mode)
    if temple and awarded:
        require(events[-2:] == [(0x802EE9B8,), (0x80028794, 2)], "post-award loop")
    return events, [
        cpu.mem_read(addr, length)
        for addr, length in [
            (0xA600C, 40),
            (0xA1024, 2),
            (0xC2558, 2),
            (0xEEC1C, 4),
            (0x111C98, 4),
            (0x1AE480, 4),
            (0x2E7DF4, 4),
            (0x2D0E34, 4),
            (CTRL & 0x3FFFFF, 0x3200),
        ]
    ]


def check(rom):
    count = 0
    for temple, modes in [
        (True, ("trigger", "zero", "end", "off", "fail", "loop")),
        (False, ("near", "far", "air", "idle")),
    ]:
        for mode in modes:
            for full in (False, True):
                require(
                    trace(rom, temple, False, full, mode)
                    == trace(rom, temple, True, full, mode),
                    (temple, full, mode),
                )
                count += 1
    print(count, "scripted reward comparisons passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    check(read_rom(parser.parse_args().rom))
