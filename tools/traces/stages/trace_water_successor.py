"""Test the 80060100 Water launch routes and writes through the active list."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_SP, UC_MIPS_REG_V1

from engine_contracts import (CONTROLLER_COUNT, CURRENT, FREE_ACTOR, FREE_CONTROLLER,
                              OBJECT, POOL, Probe, RETURN, SENTINEL, STACK, STRIDE, phys)
from layout import read_rom, require, rows

CLONE, MASK, WAIT = 0x8002830C, 0x80028488, 0x80028794
ISOLATE, REJOIN = 0x80028870, 0x800288A8
MOTION, SENDER, BURST, DROPLET = 0x802EE920, 0x802EFD78, 0x80060100, 0x8006085C
BANK, STAGE = 0x80320000, 0x80340000
PALETTE, TEXTURE = 0x8001C528, 0x8001C2B4
ROUTES = [(0x802F0818, 0x802F0894, 12, 20), (0x802F08D8, 0x802F0958, 7, 20),
          (0x802F0960, 0x802F09D0, 3, 21)]


def setup(rom, count):
    """Stock initialization and adjacent setup clones, synthetic other nodes."""
    p = Probe(rom, 'overlay_water')
    p.run(0x80028280, 0x800282F4)
    p.reg(UC_MIPS_REG_SP, STACK)
    for _ in range(count - 2):
        p.run(CLONE, args=(0x100, RETURN))
    p.run(0x802ED454, 0x802ED474)
    sender = p.get(SENTINEL)
    motion = p.get(sender)
    require(p.get(sender + 8) == SENDER and p.get(motion + 8) == MOTION, 'setup order')
    require(p.get(CONTROLLER_COUNT, 2) == count, 'setup count')
    p.put(CURRENT, sender)
    return p, sender, motion


def launch(rom, bank, route, live):
    start, end, requested, selector = route
    p, sender, motion = setup(rom, live - 1)
    p.put(0x802E729C, STAGE)
    p.put(STAGE + 0xD20, 200)
    p.put(STAGE + 0xD24, 320)
    p.put(STAGE + 0x388, 320)
    p.reg(UC_MIPS_REG_V1, STAGE)
    if start == 0x802F0960:
        p.run(0x802F0918, 0x802F0920)  # s0 survives the preceding call and wait.
    p.run(start, end, args=(200,))
    burst = p.get(sender)
    require(p.get(burst + 8) == BURST and p.get(burst) == motion, 'burst insertion')
    require(p.get(burst + 0x708) == requested and p.get(burst + 0x70C) == selector,
            'dispatch parameters')

    p.put(CURRENT, burst)
    p.put(FREE_ACTOR, OBJECT)
    p.put(0x802E82B8, BANK)
    p.cpu.mem_write(phys(BANK), bank)
    p.put(motion + 0x6F4, 0xFEED)
    callbacks = []
    p.cpu.hook_add(UC_HOOK_CODE, lambda *args: callbacks.append(1), begin=0x80030700, end=0x80030700)
    p.run(BURST, WAIT, stubs={PALETTE: 0x90, TEXTURE: 10})
    require(not callbacks, 'animation callback')
    require(p.get(burst + 0x6E0) == OBJECT and p.get(OBJECT + 0x9C, 2) == 10, 'source actor')
    require(p.get(OBJECT + 0x9E, 2) == 16 and p.get(OBJECT + 0xD8) == 0x6C, 'source setup')
    count = requested if live + requested + 1 < 59 else requested >> 2
    added = min(65 - live, count)
    require(p.get(burst + 0x680) == count, 'published count')
    require(p.get(CONTROLLER_COUNT, 2) == live + added, 'active count')
    node = p.get(burst)
    for _ in range(added):
        require(p.get(node + 8) == DROPLET and p.get(node + 0x6F4) == burst, 'child backlink')
        node = p.get(node)
    require(node == motion, 'motion remains linked')
    overwritten = count and not added
    require(p.get(motion + 0x6F4) == (burst if overwritten else 0xFEED), 'old successor')
    require(p.get(FREE_CONTROLLER) == (0 if live + added == 65 else POOL + STRIDE * (live + added)),
            'free head')


    if live == 34:
        child = p.get(burst)
        p.put(CURRENT, child)
        p.reg(UC_MIPS_REG_SP, STACK)
        p.put(FREE_ACTOR, 0)
        p.run(DROPLET, 0x80028564)
        require(p.get(burst + 0x680) == count, 'actor failure preserves count')

        # Re-enter separately with an actor available, bypassing the exit.
        copy = OBJECT + 0x400
        p.reg(UC_MIPS_REG_SP, STACK)
        p.put(FREE_ACTOR, copy)
        waits = []

        def observe(*args):
            waits.append((p.reg(UC_MIPS_REG_A0), p.get(copy + 0x18), p.get(copy + 0x64)))

        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=WAIT, end=WAIT)
        p.run(DROPLET, 0x80028564, stubs={WAIT: 0})
        require(len(waits) == 16 and all(t == 3 for t, _, _ in waits), 'child waits')
        require(all(v == (waits[0][1] + i * 0x8000) & 0xFFFFFFFF for i, (_, v, _) in enumerate(waits)),
                'child acceleration')
        require(all(flags == p.get(OBJECT + 0x64) & ~0x20 for _, _, flags in waits), 'child flags')
        require(p.get(FREE_ACTOR) == copy and p.get(burst + 0x680) == count - 1, 'child completion')


def lifecycle(rom):
    """Exercise list operations with a distinct menu process as current."""
    for mask in (0, 0x8000):
        p, sender, motion = setup(rom, 2)
        p.put(CURRENT, SENTINEL)
        menu, _, _ = p.run(CLONE, args=(0x400, RETURN))
        p.put(CURRENT, menu)
        p.run(ISOLATE)
        require(p.get(SENTINEL) == menu and p.get(menu) == 0, 'isolated head')
        p.run(CLONE, args=(0x101, RETURN))
        p.run(MASK, args=(0x101, 0xFFFF))
        p.run(REJOIN)
        for kind in (0x12, 0x18, 0x1E, 0x4E, 0x50, 0x51, 0x56, 0x70, 0x300, 0x301, 0x400, 0x500):
            p.run(MASK, args=(kind, 0xFFFF))
            require(p.get(menu) == sender and p.get(sender) == motion, 'pair survives')
        p.run(MASK, args=(0, mask))
        require(not p.get(menu) and p.get(CONTROLLER_COUNT, 2) == 1, 'both removed')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    row, = [r for r in rows("config/files.tsv") if r["id"] == "60"]
    require(row["flag"] == "0", "bank format")
    bank = rom[int(row["start"], 16):int(row["end"], 16)]
    lifecycle(rom)
    for route in ROUTES:
        for live in range(3, 66):
            launch(rom, bank, route, live)
    print("Water passed 189 launch, six child and two list lifecycle cases")


if __name__ == '__main__':
    main()
