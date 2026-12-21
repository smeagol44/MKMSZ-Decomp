"""Check stock voice ownership and queue exhaustion in a synthetic bank workload."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2,
                                UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0)

from engine_contracts import Probe, STACK, phys
from layout import read_rom, require
from workpkg import tail_references


def check_entries(rom):
    # Transfers, aligned words and nearby address-construction pairs. No
    # evidence for any external caller inside the allocation or bind paths.
    entries = {
        0x800012EC: (0x800014B8, {0x800008B8}),
        0x8007CCEC: (0x8007CEE0, {0x800013F4}),
        0x8007D9B0: (0x8007D9DC, set()),
        0x8007DA60: (0x8007DC28, {0x80001388}),
        0x8007E31C: (0x8007E90C, {0x80001430}),
        0x800860B0: (0x80086188, {0x800809B8}),
        0x80086344: (0x80086688, {0x800876AC}),
        0x80086688: (0x8008694C, {0x800A81A0}),
        0x80086954: (0x80086A8C, {0x800A81A8}),
        0x80087614: (0x800876C4, {0x80087BAC, 0x80087CF4}),
        0x800876C4: (0x800877D8, {0x800869E8, 0x80087CCC}),
        0x80087AD8: (0x80087D14, {0x80086140, 0x80087E40}),
        0x80087D14: (0x80087E94, {0x800A81E4}),
        0x80089300: (0x80089354, {0x80089280}),
        0x80089354: (0x80089394, {0x800895AC, 0x80091430}),
        0x80089530: (0x800895CC, {0x8008771C}),
        0x800895D0: (0x800896F8, {0x800865A0}),
        0x800896F8: (0x800897B0, {0x80089618}),
    }
    for hit in tail_references(rom, "global", min(entries), 0x800897B0):
        source, target = (int(hit.split()[i], 16) for i in (1, -1))
        for start, (end, sites) in entries.items():
            if start <= target < end and not start <= source < end:
                require(target == start and source in sites, hit)
                sites.remove(source)
    require(all(not sites for end, sites in entries.values()), "missing voice reference")


def boot(rom):
    p = Probe(rom)
    p.put(0x80000300, 1)

    def transfer(cpu, pc, *_):
        src, dest, size = (p.reg(r) for r in (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2))
        require(0 < size <= len(rom) - src, "bank read")
        cpu.mem_write(phys(dest), rom[src:src + size])
        p.reg(UC_MIPS_REG_V0, size)
        p.reg(UC_MIPS_REG_PC, p.reg(UC_MIPS_REG_RA))

    # Model only the blocking ROM read, AI rate and interrupt mask service.
    hook = p.cpu.hook_add(UC_HOOK_CODE, transfer, begin=0x8007CC04, end=0x8007CC04)
    p.run(0x800012EC, 0x80001438, stubs={0x8008A3D0: 22050, 0x8008EB50: 0}, count=4000000)
    p.cpu.hook_del(hook)
    p.reg(UC_MIPS_REG_SP, STACK)
    require(p.get(0x800A7F88) == 1 and p.get(0x800A8010) == 72, "bank and updates")
    return p


def chain(p, head, limit):
    nodes = set()
    node = p.get(head)
    while node:
        require(node not in nodes and len(nodes) < limit, ("list", hex(head)))
        nodes.add(node)
        node = p.get(node)
    return nodes


def check(rom):
    check_entries(rom)
    p = boot(rom)
    state, track, voices, slots, synth = (p.get(a) for a in
                                       (0x800BCA70, 0x800BCA78, 0x800BCA7C, 0x800BA460, 0x800A8210))
    require(p.get(0x800A800C) == p.get(0x800BCA80) == p.get(state + 7, 1)
            == p.get(synth + 60) == 32, "shared count")
    units = chain(p, synth + 4, 32)
    require(len(units) == 32, "initial voice units")

    def ownership(active, pending, updates):
        ready, playing, parked = (chain(p, synth + off, 32) for off in (4, 12, 20))
        require(ready | playing | parked == units and len(ready) == 32 - active - pending
                and len(playing) == active and len(parked) == pending, "unit partition")
        require(p.get(track + 17, 1) == p.get(state + 6, 1) == active, "active counts")
        require(len(chain(p, synth + 44, 72)) == updates, "free update count")
        for i in range(32):
            voice, slot = voices + i * 20, slots + i * 28
            unit = p.get(slot + 8)
            require(p.get(voice + 2, 1) == i, "index")
            if p.get(voice, 1) & 0x80:
                require(unit in playing and p.get(unit + 8) == slot and not p.get(unit + 216),
                        ("active binding", i))
                playing.remove(unit)
            else:
                require(not unit, ("inactive binding", i))
        require(not playing, "unowned active unit")

    seen = []

    def bind(cpu, pc, *_):
        if pc == 0x800895D0:
            require(p.get(synth + 4) or p.get(synth + 20), "both lists empty")
        if pc in (0x800876C4, 0x80089354, 0x800895D0, 0x80089638, 0x800896C8):
            seen.append(pc)

    # Track 0, patch 0, key 60. Repeated commands, no intervening mixer pulls.
    ownership(0, 0, 72)
    command = 0x80310000
    p.put(track, 0x81, 1)
    p.put(track + 12, 0x007F40FF)
    p.put(track + 16, 1, 1)
    p.put(track + 52, command)
    p.put(command, 0x113C6000)
    p.cpu.hook_add(UC_HOOK_CODE, bind, begin=0x800876C4, end=0x800896C8)
    for i in range(1, 97):
        seen.clear()
        p.run(0x80087D14, args=(track,))
        before = [0x800876C4, 0x80089354] if i > 32 else []
        require(seen == before + [0x800895D0, 0x800896C8], ("note", i, seen))
        ownership(min(i, 32), 0, max(0, 72 - i - max(0, i - 32)))

    # Replay before the muted voices expire, still without update records.
    p.run(0x80086074, args=(2,))
    p.run(0x80086B34, args=(track,), count=100000)
    require(p.get(0x800BCAF0) == 32, "captured all voices")
    ownership(32, 0, 0)
    seen.clear()
    p.run(0x800860B0, args=(0, 0, track), count=200000)
    require(seen == [0x800876C4, 0x80089354, 0x800895D0, 0x800896C8] * 32, "replay")
    ownership(32, 0, 0)

    require(all(not p.get(voices + 20*i, 1) & 0x40 for i in range(32)), "replaced releasing voices")

    # Exercise the other retirement site and the pending-to-available splice.
    p.put(command, 0x123C0000)
    p.run(0x80087E94, args=(track,), count=100000)
    ownership(32, 0, 0)
    p.put(p.get(0x800BCA88), 65536)
    p.run(0x80086954, args=(track,), count=100000)
    ownership(0, 32, 0)
    p.run(0x80089300, args=(synth,))
    ownership(0, 0, 0)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    check(read_rom(parser.parse_args().rom))
    print("Voice ownership passed through 96 notes, 32 replays, update exhaustion and 32 poll retirements")
