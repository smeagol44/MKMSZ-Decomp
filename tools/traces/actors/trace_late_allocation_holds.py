"""Force Wind and resident allocator and arithmetic edge conditions in synthetic RAM."""
import argparse
from struct import unpack_from

from unicorn.mips_const import (UC_MIPS_REG_A2, UC_MIPS_REG_S1, UC_MIPS_REG_S4, UC_MIPS_REG_S6,
                                UC_MIPS_REG_V0)

from engine_contracts import (CONTROLLER_COUNT, CURRENT, FREE_CONTROLLER, OBJECT, PARENT,
                              POOL, ROW, SENTINEL, STRIDE, Probe, phys)
from layout import read_rom, require
from traces.stages.trace_water_startup import payload


def wind(rom, edge, control):
    p = Probe(rom)
    p.cpu.mem_write(phys(0x802ECE30), payload(rom, "A2"))
    raw = bytes(payload(rom, "7F"))
    pos = 4
    for stride in (60, 184, 184):
        pos += 4 + stride * unpack_from(">I", raw, pos)[0]
    count = unpack_from(">I", raw, pos)[0]
    require(count > 30, "Wind trigger table")
    p.cpu.mem_write(phys(ROW), raw[pos+4:pos+4+count*60])
    p.put(0x801114F4, ROW)
    # Model the two activations by wind_update_trigger_sound. Keep the
    # stock position, dimensions and the controller type lookup table.
    for i in (29, 30):
        p.put(ROW + 60*i + 20, 1)
    p.put(CURRENT, PARENT)
    p.put(SENTINEL, PARENT)
    p.put(PARENT, POOL)
    p.put(POOL + 0x6D8, 1, 2)
    p.put(POOL + 0x6E0, OBJECT)
    p.put(CONTROLLER_COUNT, 2, 2)
    child = POOL + STRIDE if control else 0
    p.put(FREE_CONTROLLER, child)
    zone = ROW + 60*(29 if edge else 30)
    x = p.get(zone) + (p.get(zone + 12)//2 if edge else 0)
    if edge and control:
        x -= 1
    p.put(OBJECT + 0x2C, x << 8)
    p.put(OBJECT + 0x30, p.get(zone + 4) << 8 & 0xFFFFFFFF)
    if edge:
        # Stop before div. Check its denominator without relying on the
        # emulator's divide or exception handling.
        p.run(0x802EFB68, 0x802EFC6C)
        require(x == 30184 - int(control) and p.reg(UC_MIPS_REG_V0) == int(control),
                "edge denominator")
    else:
        p.put(0x6E0, 0)
        p.run(0x802EFB68, 0x802EFDF8)
        require(x == 30032 and p.get(child + 0x6E0) == OBJECT, "unchecked clone")
        if control:
            require(p.get(0x6E0) == 0 and p.get(PARENT) == child and p.get(child) == POOL,
                    "child missing or low store despite available slot")


def resident(rom):
    # There is no established entry reference. Use explicit choices of
    # the candidate's +714 argument and incoming saved registers.
    for mode, offset in ((66, 0x12C00), (69, 0x3200), (0, 0x777)):
        p = Probe(rom)
        p.put(CURRENT, PARENT)
        p.put(PARENT + 0x714, mode)
        p.put(0x802C1900, OBJECT)
        p.reg(UC_MIPS_REG_S1, 0x777)
        p.reg(UC_MIPS_REG_S4, 0x888)
        p.reg(UC_MIPS_REG_S6, 0x999)
        p.run(0x8006BE3C, 0x8006BEF4)
        require(p.reg(UC_MIPS_REG_A2) == -offset & 0xFFFFFFFF, "offset")
        require(p.reg(UC_MIPS_REG_S4) == (10 if mode else 0x888) and
                p.reg(UC_MIPS_REG_S6) == (0x1F400 if mode else 0x999), "loop and range")
        # The helper sees the cleared actor slot. Force negative palette return.
        p.put(0x18, 0)
        p.run(0x8006BEF4, 0x8006BF14, stubs={0x8001C528: 0xFFFFFFFF})
        require(p.get(PARENT + 0x6E0) == 0 and p.get(0x18) == 0xFFFE0C00,
                "failed helper actor")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for edge in (False, True):
        for control in (False, True):
            wind(rom, edge, control)
    resident(rom)
    print("Wind edge and exhausted clone, resident live-ins and palette failure passed")


if __name__ == "__main__":
    main()
