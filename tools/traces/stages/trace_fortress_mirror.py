"""Exercise the Fortress mirrored pair and the caller's unchecked actor accesses."""
import argparse

from unicorn import (UC_ERR_READ_PROT, UC_ERR_WRITE_PROT, UC_HOOK_CODE,
                     UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_0, UC_MIPS_REG_A0, UC_MIPS_REG_PC

from engine_contracts import CURRENT, FREE_ACTOR, POOL, Probe, RETURN, phys
from layout import read_rom, require
from traces.actors.trace_effect_ownership import CLONE, FLOOR, PAL_ACTIVE, RESOURCES, TOP
from traces.stages.trace_prison_intro import ACTOR_POOL, RESOURCE, payload

START, EXIT, WAIT, PAN = 0x802EE990, 0x80028564, 0x80028794, 0x80065200
SELF, PLAYER, ACTOR = POOL, 0x80301000, 0x80302000
FORCE, STOP, ORIGIN = 0x802F1770, 0x802F1778, 0x802F177C
FIRST, SECOND = 0x802F1600, 0x802F1680
SIDE = 0x47E00


def fixture(rom, selector, free):
    p = Probe(rom, "overlay_fortress")
    p.run(0x80028280)
    p.run(0x80024520)
    p.put(TOP, 0x80400000)
    p.put(FLOOR, 0x80380000)
    p.put(0x802C16C0, 0xFFFFFFFF)
    p.put(PAL_ACTIVE, 0xFFFF, 2)
    p.put(CURRENT, p.run(CLONE, args=(0x15, RETURN))[0])
    require(p.get(CURRENT) == SELF, "parent")
    p.put(0x802C18F8, selector, 2)
    p.put(0x8009A910, 9)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "93" if selector == 8 else "6A")))
    p.put(RESOURCES, 0x80300000 if selector == 8 else RESOURCE)
    p.put(0x802C1BFC, RESOURCE)
    p.put(0x802C1AC0, PLAYER)
    p.put(0x802E73DC, ACTOR)
    p.put(ACTOR+0x2C, SIDE)
    p.put(PLAYER+0x6AA, 0x302, 2)
    if free == 0:
        p.put(FREE_ACTOR, 0)
    elif free == 1:
        p.put(ACTOR_POOL, 0)
    return p


def mirror(rom, selector, free, page, forced=False):
    p = fixture(rom, selector, free)
    if forced:
        p.put(FORCE, 1, 2)
        p.put(ORIGIN, SIDE)
        p.put(PLAYER+0x6AA, 0, 2)
        p.put(ACTOR+0x2C, 0x1234)
    saved = p.get(RESOURCES)
    p.put(0x8C, 0x1234, 2)
    p.put(0x2C, 0xBEEF)
    if page != "rw":
        p.cpu.mem_protect(0, 4096, UC_PROT_EXEC | (UC_PROT_READ if page == "r" else 0))
    waits, attempted, pans = [], [], []
    expected, fault = [], None
    for i, site in enumerate((0x802EEBF8, 0x802EECB8)):
        actor = ACTOR_POOL + 0x118*i if free > i else 0
        expected.append((site, 0x25, actor+0x8C, 0))  # lhu
        if not actor and page == "-":
            fault = UC_ERR_READ_PROT
            break
        expected.append((site+8, 0x29, actor+0x8C, 0x40 if actor else 0x234))  # sh
        if not actor and page == "r":
            fault = UC_ERR_WRITE_PROT
            break
        expected.append((site+16, 0x23, actor+0x2C, 0))  # lw

    def visit(cpu, pc, size, data):
        if pc == 0x800281A0:
            offset = 0x13C if selector == 8 else 8
            require(p.reg(UC_MIPS_REG_A0) == RESOURCE+offset, "Fortress selector-2 remap")
            return
        if pc == WAIT:
            delay = p.reg(UC_MIPS_REG_A0)
            waits.append((delay, p.get(ACTOR+0x2C), p.get(ACTOR+0x64), p.get(PLAYER+8)))
            require(p.get(RESOURCES) == saved, "restore before yield")
            if delay == 2:
                child = p.get(SELF)
                for emitter in (SECOND, FIRST):
                    require(p.get(child+8) == 0x80039564 and p.get(child+0x6F4) == emitter and
                            p.get(emitter+0x30) == 0x7FF0FFFF and p.get(emitter+0x44) == 6,
                            "newest-first emitter launch")
                    child = p.get(child)
            if delay == 240:
                require(not p.get(FORCE, 2) and not p.get(FIRST+0x44) and
                        not p.get(SECOND+0x44), "birth suppression")
                p.put(STOP, 1, 2)
        elif pc == PAN:
            pans.append(p.reg(UC_MIPS_REG_A0))
        else:
            require(p.get(RESOURCES) == RESOURCE, "resource swapped during accesses")
            word = p.get(pc)
            opcode = word >> 26
            base = p.reg(UC_MIPS_REG_0 + (word >> 21 & 31))
            value = p.reg(UC_MIPS_REG_0 + (word >> 16 & 31))
            attempted.append((pc, opcode, base + (word & 65535), value & 65535 if opcode == 0x29 else 0))

    for site in (0x800281A0, WAIT, PAN, 0x802EEBF8, 0x802EEC00, 0x802EEC08, 0x802EECB8, 0x802EECC0, 0x802EECC8):
        p.cpu.hook_add(UC_HOOK_CODE, visit, begin=site, end=site)
    try:
        # Intercept waits, sound and pan. Cloning, both selector-2 requests,
        # resource handling, input map and player action changes run in ROM.
        p.run(START, EXIT, stubs={WAIT: 0, 0x80064C18: 0, PAN: 1}, count=350000)
    except UcError as ex:
        require(fault == ex.errno and p.reg(UC_MIPS_REG_PC) == expected[-1][0],
                ("unexpected fault", ex))
        require(not p.get(SELF+0x6E0) and p.get(RESOURCES) == RESOURCE and
                p.get(0x8C, 2) == 0x1234, "failure before resource restore")
    else:
        require(fault is None and not p.get(FIRST+0x44) and not p.get(SECOND+0x44),
                "stop before reopening")
        require(p.get(0x8C, 2) == (0x234 if free < 2 else 0x1234), "render bit")
    require(expected == attempted, ("accesses", attempted, expected))
    other = (-SIDE) & 0xFFFFFFFF
    left, right = (0x1234, 0x1234) if forced else (SIDE, other)
    order = [(2, left, 0, 0), (20, left, 0x100, 0x802EE968), (20, left, 0x120, 0x802EE968),
             (20, right, 0x120, 0x802EE968), (20, right, 0x100, 0x802EE968),
             (240, right, 0, 0x80028F3C)]
    completed = free if fault else 2
    require(waits == (order[:1+2*free] if fault else order), ("wait sequence", waits))
    require(pans == [SIDE if free else 0xBEEF, other if free > 1 else 0xBEEF][:completed],
            ("actor X", pans))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for selector in (8, 9):
        for page in ("rw", "r", "-"):
            for free in range(3):
                mirror(rom, selector, free, page)
        mirror(rom, selector, 2, "rw", forced=True)
    print("20 Fortress mirrored effect cases passed.")


if __name__ == "__main__":
    main()
