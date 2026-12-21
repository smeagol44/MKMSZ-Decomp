"""Stock Earth and Temple ownership slices with synthetic pressure and no dispatch."""
import argparse
import struct

from unicorn import (UC_ERR_READ_PROT, UC_ERR_WRITE_PROT, UC_HOOK_CODE,
                     UC_PROT_EXEC, UC_PROT_READ, UC_PROT_WRITE, UcError)
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_RA

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, OBJECT, PARENT, POOL, phys
from layout import read_rom, require
from traces.stages.trace_earth_successor import CLONE, WAIT, setup
from traces.actors.trace_effect_ownership import ACTIVE, BUSY, PAL_ACTIVE, REFS, RESOURCE, fixture
from traces.stages.trace_prison_intro import payload
from traces.render.trace_resource_slots import SIZES

ACQUIRE, RELEASE, DIRECT, TEXTURE = 0x8001C528, 0x8001C64C, 0x8001C898, 0x8001C424
EXIT, INSERT = 0x80028564, 0x80024650
MONK_HIT, MONK_EFFECT = 0x802ED05C, 0x802ED364
TEMPLE_ACTOR, WATCHER = 0x802EF6DC, 0x802EF890
SCENE, SOURCE = 0x80360000, RESOURCE + 0xCE5C


def observe(p):
    calls = []

    def trace(cpu, pc, *_):
        if pc in (RELEASE, DIRECT, TEXTURE, WAIT):
            calls.append((pc, p.reg(ARGS[0])))
        elif pc == CLONE:
            calls.append((pc, p.reg(ARGS[0]), p.reg(ARGS[1])))

    p.cpu.hook_add(UC_HOOK_CODE, trace)
    return calls


def monk(rom, entry, mode):
    p, parent, actor = setup(rom, 0, 0, 3)
    p.put(parent + 0x710, parent)
    child = p.run(CLONE, args=(0x15, entry))[0]
    p.put(parent + 0x70C, child)
    p.put(CURRENT, child)
    require(p.get(child + 0x6E0) == actor and p.get(child + 0x710) == parent,
            "child inherits actor and parent link")
    p.put(0x802E73DC, 0x80370000)
    p.put(0x802C1AC0, 0x80371000)
    p.put(0x80371000 + 0x6E0, 0x80370000)
    p.put(0x802C0CE8, 30)
    p.put(0x802F5E24, 0)  # exclude the damage / emitter branch
    if mode in ("protected", "alias"):
        p.put(FREE_ACTOR, 0)
        # Chosen counterexample. The original parent's live pair is copied
        # to the effective low addresses, not observed there in gameplay.
        p.put(0x9C, p.get(actor + 0x9C))
    if mode == "protected":
        p.cpu.mem_protect(0, 4096, UC_PROT_EXEC | UC_PROT_WRITE)
    calls = observe(p)
    if mode == "replace":
        def unlink(cpu, pc, *_):
            if pc == WAIT:
                # Model the two link changes made on replacement by the
                # parent. The sentinel stands for the successor.
                p.put(child + 0x710, 0)
                p.put(parent + 0x70C, 0x80378000)
        p.cpu.hook_add(UC_HOOK_CODE, unlink)
    try:
        p.run(entry, EXIT, stubs={WAIT: 0, 0x80064C18: 0, 0x80064FA4: 0,
                                  0x8002BA04: 0x4000}, count=200000)
    except UcError as exc:
        pc = 0x802ED2FC if entry == MONK_HIT else 0x802ED73C
        require(mode == "protected" and exc.errno == UC_ERR_READ_PROT and
                p.reg(UC_MIPS_REG_PC) == pc and not calls and not p.get(child + 0x6E0),
                "read through zero before release")
        return
    require(mode != "protected" and p.get(ACTIVE) == actor and
            p.get(parent + 0x6E0) == actor, "parent remains listed")
    if mode == "alias":
        require(not p.get(child + 0x6E0) and calls == [(TEXTURE, 512), (RELEASE, 320), (DIRECT, 320)],
                "failed selector still feeds both releases")
        require(not p.get(BUSY, 2) and p.get(PAL_ACTIVE, 2) == 0xFFFF and
                not p.get(REFS, 2) and p.get(BUSY + 16, 2) == 1 and
                p.get(REFS + 16, 2) == 1, "live parent's slots released instead of child's")
    else:
        waits = 1 if mode == "replace" else (8 if entry == MONK_HIT else 16)
        require(calls == [(WAIT, 2)]*waits + [(TEXTURE, 513), (RELEASE, 322), (DIRECT, 322)] and
                p.get(BUSY, 2) == 1 and p.get(PAL_ACTIVE, 2) == 0xC0 and
                p.get(REFS, 2) == 1 and not p.get(BUSY + 16, 2) and
                not p.get(REFS + 16, 2), "child releases own slots")
    if entry == MONK_EFFECT:
        require(p.get(parent + 0x70C) == (0x80378000 if mode == "replace" else 0),
                "unlink only while parent link present")


def temple_pressure(rom, protected):
    p = fixture(rom, True)
    p.put(FREE_ACTOR, 0)
    if protected:
        p.cpu.mem_protect(0, 4096, UC_PROT_EXEC | UC_PROT_READ)
    try:
        p.run(TEMPLE_ACTOR, INSERT, count=200000)
    except UcError as exc:
        require(protected and exc.errno == UC_ERR_WRITE_PROT and
                p.reg(UC_MIPS_REG_PC) == 0x802EF768 and not p.get(POOL + 0x6E0),
                "first attempted actor write")
        return
    require(not protected and p.get(0x9C) == 0x020000C0 and p.reg(ARGS[0]) == 0,
            "writable low page reaches insertion with zero actor")


def place_player(p, rom):
    data = bytes(payload(rom, "65"))
    offset = 8 + 26*60 + 4 + 10*184 + 4 + 184 + 4
    require(struct.unpack_from(">I", data, offset - 4) == (33,), "Temple triggers")
    x, y = struct.unpack_from(">ii", data, offset + 60)
    p.cpu.mem_write(phys(SCENE), data)
    p.put(0x801114F4, SCENE + offset)
    p.put(0x802E73DC, OBJECT)
    p.put(0x802C1AC0, PARENT)
    p.put(OBJECT + 0x7C, OBJECT + 0x108)  # zero bottom offset
    p.put(OBJECT + 44, (x * 256) & 0xFFFFFFFF)
    p.put(OBJECT + 48, ((y + 216)*256) & 0xFFFFFFFF)


def temple(rom, prior=False, transition=False):
    p = fixture(rom, True)
    place_player(p, rom)
    for index in (1, 6):
        require(p.run(0x802EF5E4, args=(index,))[0] == 1, "real trigger overlap")
    if prior:
        require(p.run(ACQUIRE, args=(SOURCE, 256, 0), count=100000)[0] == 320,
                "seed second holder")
    calls = observe(p)
    p.run(WATCHER, WAIT, count=200000)
    actor = p.get(ACTIVE)
    require(calls == [(WAIT, 2)] and actor and p.get(POOL + 0x6E0) == actor and
            p.get(REFS, 2) == prior + 1 and p.get(REFS - 4) == SOURCE and
            p.get(PAL_ACTIVE, 2) == 0xC0 and p.get(BUSY, 2) == 1, "watching")
    if transition:
        p.put(PARENT + 0x6AA, 0x308, 2)
        p.run(p.reg(UC_MIPS_REG_RA), WAIT)
        p.run(p.reg(UC_MIPS_REG_RA), EXIT)
        require(calls == [(WAIT, 2), (WAIT, 10), (CLONE, 0x15, 0x80035FC0)] and
                p.get(ACTIVE) == actor and p.get(BUSY, 2) == 1 and
                p.get(PAL_ACTIVE, 2) == 0xC0, "handoff before local release")
        return
    p.put(OBJECT + 44, 0)  # outside both triggers
    p.run(p.reg(UC_MIPS_REG_RA), WAIT)
    expected = [(WAIT, 2), (TEXTURE, 512), (DIRECT, 320), (RELEASE, 320)]
    if not prior:
        expected.append((DIRECT, 320))
    require(calls == expected + [(WAIT, 60)] and not p.get(ACTIVE) and
            not p.get(BUSY, 2) and p.get(PAL_ACTIVE, 2) == 0xFFFF and
            not p.get(SIZES + 2*0xC0, 2) and p.get(REFS, 2) == prior and
            p.get(REFS - 4) == (SOURCE if prior else 0), "departure")
    # Outside the watcher, acquire for a different source. A residual
    # reference survives the new upload even though the old handle was free.
    require(p.run(ACQUIRE, args=(RESOURCE, 256, 0), count=100000)[0] == 320 and
            p.get(PAL_ACTIVE, 2) == 0xC0 and p.get(REFS - 4) == RESOURCE and
            p.get(REFS, 2) == prior + 1, "handle reuse")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for entry in (MONK_HIT, MONK_EFFECT):
        for mode in ("success", "alias", "protected"):
            monk(rom, entry, mode)
    monk(rom, MONK_EFFECT, "replace")
    for flag in (False, True):
        temple_pressure(rom, flag)
        temple(rom, prior=flag)
    temple(rom, transition=True)
    print("Earth monk and Temple watcher: 12 ownership slices passed")
