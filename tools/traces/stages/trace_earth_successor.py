"""Run Earth monk setup and defeat with controlled controller pressure.

The two slices exclude flight, render, scheduler dispatch and other processes.
Use real file 24 resources, the animation VM, allocators and releases. The
defeat slice starts with a chosen fade stream and no pending emitter activity.
"""
import argparse

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE,
                     UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_V0, UC_MIPS_REG_V1

from engine_contracts import (ARGS, CONTROLLER_COUNT, CURRENT, FREE_ACTOR, FREE_CONTROLLER,
                              POOL, STRIDE, Probe, phys)
from layout import read_rom, require
from traces.stages.trace_prison_intro import payload
from traces.render.trace_resource_slots import HANDLES, INDEX, EMPTY, TEXTURES

ACTIVE, RESOURCE = 0x80111C98, 0x80300000
WAIT, CLONE, PROCESS = 0x80028794, 0x8002830C, 0x802EDF50
ENTRY, SITE, STORE = 0x802EDCB8, 0x802EDE04, 0x802EDE1C
EXPERIENCE, TOTAL = 0x8002E104, 0x8011200C
FADE, TAG, BURST, DELAYED = 0x802EDB14, 0x802EDBB0, 0x802EDC34, 0x802ECFE4


def setup(rom, variant, prior, spare):
    p = Probe(rom, "overlay_earth")
    p.put(INDEX, EMPTY)
    p.run(0x8001C98C, count=30000)
    p.run(0x8001C4E8)
    p.run(0x80024520)
    p.run(0x80028280, 0x800282F4)
    p.put(0x8009A910, 3)
    p.put(0x802E72C4, RESOURCE)
    p.cpu.mem_write(phys(RESOURCE), payload(rom, "24"))
    if prior:
        p.run(CLONE, args=(prior, DELAYED if prior == 0x55 else 0x80039564))
    parent = p.run(CLONE, args=(0x52 if variant else 0x50, PROCESS))[0]
    # Fill by head insertion without changing the monk's successor.
    for _ in range(64 - spare - bool(prior)):
        p.run(CLONE, args=(0x15, WAIT))
    p.put(CURRENT, parent)
    # Use the paired launcher's position arguments.
    p.put(parent + 0x6F4, variant)
    p.put(parent + 0x6F8, 0x17FF00 if variant else 0x120E00)
    p.put(parent + 0x6FC, 0xF00)
    p.put(parent + 0x700, 0x12C00)
    p.run(PROCESS, 0x802EE230, count=200000)
    actor = p.get(parent + 0x6E0)
    require(actor and p.get(ACTIVE) == actor and p.get(actor + 0x78, 2) == 25, "monk actor")
    require(p.get(actor + 0x9C, 2) == 512 and p.get(actor + 0x9E, 2) == 0xC0, "monk slots")
    require(p.get(0x802F5E38, 2) == 1, "monk counter")
    p.put(0x802F5D48, 0x7FF0FFFF)
    p.put(0x802F5CC8, 0x7FF0FFFF)
    p.put(0x802F5D5C, 0)
    p.put(0x802F5CDC, 0)
    return p, parent, actor


SOUND_AND_WAIT = dict.fromkeys((WAIT, 0x80081148, 0x80064FA4, 0x80064C18), 0)


def defeat(rom, variant, prior, spare, expected, protected):
    p, parent, actor = setup(rom, variant, prior, spare)
    p.put(TOTAL, 0)  # keeps this test below the popup tier
    table = RESOURCE + 20*variant
    p.put(parent + 0x6E4, RESOURCE + p.get(table + 8))
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC | UC_PROT_READ)
    calls, writes, waits, order = [], [], [], []

    def observe(cpu, pc, *_):
        if pc == WAIT:
            waits.append(p.reg(ARGS[0]))
        elif pc == SITE:
            order.append((pc, p.get(FREE_CONTROLLER)))
        elif pc == SITE + 8:
            order.append((pc, p.reg(UC_MIPS_REG_V0)))
        elif pc == STORE:
            order.append((pc, p.reg(UC_MIPS_REG_V1)))
            require(p.reg(UC_MIPS_REG_V0) == 12, "delay constant")
        elif pc in (0x80024B00, 0x8001C424, 0x8001C64C, EXPERIENCE):
            calls.append((pc, p.reg(ARGS[0])))
            require(p.get(parent + 0x6E0) == actor, "parent actor")
            if pc == EXPERIENCE:
                require(p.get(FREE_ACTOR) == actor and p.reg(ARGS[1]) == 25, "post-removal XP")

    def write(cpu, access, addr, size, value, _):
        pc = p.reg(UC_MIPS_REG_PC)
        if SITE + 8 <= pc <= STORE or phys(addr) < 0x1000:
            writes.append((pc, phys(addr), size, value))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=phys(POOL), end=phys(POOL)+65*STRIDE-1)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=0, end=0xFFF)
    require(p.get(SITE) == 0x0C00A0C3, "clone JAL")
    try:
        p.run(ENTRY, 0x80028564, (table, variant, 0x140, 0x141),
              stubs=SOUND_AND_WAIT, count=300000)
    except UcError as exc:
        if not protected or exc.errno != UC_ERR_WRITE_PROT:
            raise
    else:
        require(not protected, "expected synthetic write protection")
    node = p.get(parent)
    require((p.get(node + 8) if node else None) == expected, "successor")
    require(p.get(CONTROLLER_COUNT, 2) == 65 and not p.get(FREE_CONTROLLER), "capacity")
    allocated = node if expected == DELAYED else 0
    require(order == [(SITE, allocated), (SITE + 8, allocated), (STORE, node)], order)
    require(writes == [(STORE, phys(node) + 0x6DA, 2, 12)], writes)
    frames = 6 if variant else 7
    require(waits == [2]*(4*frames) + [1]*(frames if protected else 2*frames), waits)
    if protected:
        require(not calls and p.get(ACTIVE) == actor and p.get(0x802F5E38, 2) == 1,
                "protected store precedes removal")
        return
    require(p.get(node + 0x6DA, 2) == 12, "successor delay")
    require(calls == [(0x80024B00, actor), (0x8001C424, 512), (0x8001C64C, 0x140),
                      (0x8001C64C, 0x141), (EXPERIENCE, parent)], calls)
    require(not p.get(ACTIVE) and not p.get(TEXTURES + 16*512 + 14, 2) and
            all(p.get(HANDLES + 8*i + 2, 2) == 0xFFFF for i in (0x140, 0x141)), "release")
    require(not p.get(0x802F5E38, 2) and not p.get(0x802F5D48) and
            not p.get(0x802F5CC8) and p.get(TOTAL) == 25, "last monk")
    if expected == FADE:
        # Deliberately force reuse before the child's first tick. This
        # checks aliasing only, with no claim of scheduler reachability.
        fresh = p.run(0x800245A4)[0]
        require(fresh == actor == p.get(node + 0x6E0), "retained actor address")
        p.put(CURRENT, node)
        p.run(FADE, WAIT)
        require(p.get(fresh + 0xA0, 12) == int.from_bytes(b"\x80"*12, "big"), "child writes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for variant in (0, 1):
        for prior, spare, expected in (
            (0, 0, None), (0x15, 0, 0x80039564), (0x55, 0, DELAYED),
            (0, 1, FADE), (0, 2, TAG), (0, 3, BURST), (0, 4, DELAYED),
        ):
            defeat(rom, variant, prior, spare, expected, False)
        defeat(rom, variant, 0, 0, None, True)
    print("Earth 802EDCB8: 16 monk successor and release cases passed")
