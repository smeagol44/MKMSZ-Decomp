"""Exercise the original raw-model builders with full and empty actor lists."""
import argparse

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_READ,
                     UC_HOOK_MEM_WRITE_PROT, UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_0

from engine_contracts import CURRENT, FREE_ACTOR, STACK, Probe, phys
from layout import read_rom, require
from trace_raw_model import ACTOR, CTRL, unpack

ACTIVE, PLAYER = 0x80111C98, 0x80300000
ALLOC, INSERT, REMOVE = 0x800245A4, 0x80024650, 0x80024B00
WAIT, EXIT = 0x80028794, 0x80028564
# Entry, descriptor store, flag store in branch slot, descriptor address.
SITES = (
    (0x80060E68, 0x800610A4, 0x800610B0, STACK - 0xF0 + 0x10),
    (0x80061220, 0x80061460, 0x80061468, STACK - 0xF0 + 0x78),
)


def check(rom, site, available, protect=0, palette=130, ticks=3):
    start, word, half, model = site
    p = Probe(rom)
    p.put(CURRENT, CTRL)
    p.put(0x802E73DC, PLAYER)
    p.put(PLAYER + 0x5C, 0xFFF2, 2)
    p.put(ACTIVE, 0)
    actor = ACTOR if available else 0
    p.put(FREE_ACTOR, actor)
    p.put(0x802909E8, 80)
    p.put(0x802E8224, ticks & 0xFFFFFFFF)
    p.put(0x802C0FF4, 4)
    p.put(0x800C244C, 0xFFFFFFF8)
    p.put(0x802EA970, 1, 2)
    for off, val in ((0x6F4, -17), (0x6F8, 256), (0x6FC, 1024),
                     (0x704, 17), (0x708, 33), (0x70C, 250)):
        p.put(CTRL + off, val & 0xFFFFFFFF)
    stubs = {0x8001C528: palette & 0xFFFFFFFF, WAIT: 0}
    calls, writes, faults, flow = [], [], [], []
    expected = [(word, phys(actor) + 0x98, 4, model),
                (half, phys(actor) + 0x8C, 2, 0x80)]
    p.fill(0x80, 32, 0xCD)
    low = bytearray(p.cpu.mem_read(0, 4096))
    last = None

    # Decode the two actual instructions with the live register values.
    # A write hook on the MIPS branch slot perturbs Unicorn control flow.
    def capture(cpu, pc, *_):
        nonlocal last
        last = pc
        if pc in (word, half):
            ins = p.get(pc)
            op = ins >> 26
            require(op == (43 if pc == word else 41), "sw or sh")
            base = p.reg(UC_MIPS_REG_0 + (ins >> 21 & 31))
            value = p.reg(UC_MIPS_REG_0 + (ins >> 16 & 31))
            require(base == actor, "allocation result")
            writes.append((pc, phys(base + (ins & 65535)), 4 if op == 43 else 2, value))
        if pc in (ALLOC, INSERT, REMOVE, WAIT):
            calls.append((pc, p.reg(UC_MIPS_REG_A0) if pc != ALLOC else None))
        if pc == word:
            require(p.get(FREE_ACTOR) == 0, "real allocator returned")
            require(unpack(p, model + 0x2C, ">iiiH") == (-1, 1, 4, 0xFFF2), "transform/layer")
            require(p.get(0x802EA970, 2) == 0x61, "texture flags")
        if pc == half:
            require(p.get(actor + 0x98) == model, "first store precedes branch slot")
        if pc in (half-4, half):
            flow.append(pc)
        if pc == WAIT:
            require(actor and p.get(ACTIVE) == actor and p.get(actor+0x98) == model and
                    p.get(actor+0x8C, 2) == 0x80, "live actor")
            n, faces, colors = unpack(p, model, ">III")
            step = calls.count((WAIT, 2))
            radius = 80 - step*8
            require(n == 2 and unpack(p, faces, ">hhhH") ==
                    ((radius, 0, -radius, 600) if start == SITES[0][0] else (radius, -radius, 0, 600)),
                    "face plane")
            for i in range(8):
                require(unpack(p, colors + 4*i, ">BBB") == (17, 33, (250 + 4*step) & 255), "RGB")
        if pc == half-4 and protect == 2:
            cpu.mem_protect(0, 4096, UC_PROT_READ | UC_PROT_EXEC)

    def access(cpu, mode, addr, size, value, data):
        raise ValueError(("unexpected low-page read", last, addr, size))

    def fault(cpu, mode, addr, size, value, data):
        faults.append((last, addr, size, value))
        return False

    p.cpu.hook_add(UC_HOOK_CODE, capture)
    p.cpu.hook_add(UC_HOOK_MEM_READ, access, begin=0, end=4095)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE_PROT, fault)
    if protect == 1:
        p.cpu.mem_protect(0, 4096, UC_PROT_READ | UC_PROT_EXEC)
    try:
        p.run(start, EXIT, stubs=stubs, count=100000)
    except UcError as ex:
        require(protect and not actor and ex.errno == UC_ERR_WRITE_PROT and
                faults == [expected[protect-1]], ("protected store", ex, faults, expected))
        require(p.get(0x8C, 2) == 0xCDCD and p.get(0x98) ==
                (model if protect == 2 else 0xCDCDCDCD), "page after trap")
    else:
        require(not faults and (not protect or actor), "missing trap")
        if palette < 0:
            require(not (calls or writes or flow) and p.get(FREE_ACTOR) == actor and
                    p.get(0x802EA970, 2) == 1, "palette failure")
            return
        require((p.get(actor+0x98), p.get(actor+0x8C, 2)) == (model, 0x80), "completed stores")
        require(p.get(ACTIVE) == 0 and p.get(FREE_ACTOR) == actor, "actor returned")
    require(writes == expected[:1 if protect == 1 and not actor else 2], ("access order", writes, expected))
    if not actor:
        if protect != 1:
            low[0x98:0x9C] = model.to_bytes(4, "big")
        if not protect:
            low[0x8C:0x8E] = b"\x00\x80"
    require(p.cpu.mem_read(0, 4096) == low, "other low-page changes")
    require(flow == ([] if len(writes) == 1 else [half-4, half]) and
            p.get(half-4) >> 26 == 4, "beq delay slot")
    sequence = [(ALLOC, None)]
    if actor:
        sequence += [(INSERT, actor)] + [(WAIT, 2)] * max(ticks, 0) + [(REMOVE, actor)]
    require(calls == sequence, ("actor lifecycle", calls))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for site in SITES:
        for available in (False, True):
            for protect in range(3):
                check(rom, site, available, protect)
        check(rom, site, True, palette=-1)
        for ticks in (0, -1):
            check(rom, site, True, ticks=ticks)
    print(len(SITES), "model builders passed actor, timing and low-store tests.")


if __name__ == "__main__":
    main()
