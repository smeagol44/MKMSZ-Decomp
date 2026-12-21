"""Prison cutscene slices. Stock code, file 49, synthetic actor and job counts."""
from argparse import ArgumentParser

from unicorn import UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE_PROT, UC_PROT_READ, UC_PROT_EXEC, UcError
from unicorn.mips_const import (UC_MIPS_REG_0, UC_MIPS_REG_S1, UC_MIPS_REG_V0)

from engine_contracts import (CONTROLLER_COUNT, FREE_ACTOR, FREE_CONTROLLER, OBJECT, POOL,
                              STRIDE, phys)
from layout import read_rom, require
from trace_effect_ownership import ACTOR_POOL, FLOOR, MAKE, TOP, fixture

SCOPE = "overlay_prison"
HERO = 0x802E73DC


def attempt(p, start, stop, protected, writes):
    # A general memory-write hook changes Unicorn's handling of some
    # delay slots in the texture code. Decode the four SWs at issue,
    # check the committed word on the following instruction, and record
    # a protected attempt separately, without using post-fault PC.
    sites = {0x802F1068, 0x802F0084, 0x802F00AC, 0x8005F2EC}
    pending, faults = [], []

    def record(cpu, pc, *_):
        if pending:
            address, value = pending.pop()
            require(p.get(address) == value, ("stored word", hex(address), hex(value)))
        if pc in sites:
            word = p.get(pc)
            require(word >> 26 == 43 and word & 0x8000 == 0, "expected SW with positive offset")
            base = p.reg(UC_MIPS_REG_0 + (word >> 21 & 31))
            value = p.reg(UC_MIPS_REG_0 + (word >> 16 & 31))
            address = phys(base + (word & 0xFFFF))
            writes.append((pc, address, 4, value))
            pending.append((address, value))

    def fault(cpu, access, address, size, value, data):
        faults.append((address, size, value & 0xFFFFFFFF))
        return False

    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_READ | UC_PROT_EXEC)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE_PROT, fault)
    p.cpu.hook_add(UC_HOOK_CODE, record)
    try:
        p.run(start, stop, count=500000)
    except UcError as exc:
        if exc.errno != UC_ERR_WRITE_PROT or not protected:
            raise
        require(len(pending) == 1 and faults == [writes[-1][1:]], ("store fault", faults))
    else:
        require(not protected and not pending and not faults, "missing protected-page stop")


def capture(rom, available, protected):
    p = fixture(rom, scope=SCOPE)
    p.put(HERO, OBJECT)
    p.put(POOL + 0x6E0, 0x80315000)
    child = POOL + STRIDE if available else 0
    p.put(FREE_CONTROLLER, child)
    if child:
        p.put(child, 0)
    seen = []
    attempt(p, 0x802F1048, 0x802F106C, protected, seen)
    require(seen == [(0x802F1068, phys(child) + 0x6E0, 4, OBJECT)], seen)
    require(p.get(POOL) == child and not p.get(FREE_CONTROLLER)
            and p.get(CONTROLLER_COUNT, 2) == 1 + available, "capture clone")
    if child:
        require(p.get(child + 8) == 0x8005ED88 and p.get(child + 0x6E0) == OBJECT,
                "capture effect entry and actor")
    elif not protected:
        require(p.get(0x6E0) == OBJECT, "low capture actor")


def impacts(rom, actors, protected, failure="actor"):
    p = fixture(rom, scope=SCOPE)
    p.put(HERO, OBJECT)
    p.put(OBJECT + 0x2C, 0xA12000)
    p.put(OBJECT + 0x30, 0x123400)
    p.reg(UC_MIPS_REG_S1, 0)
    if failure == "actor":
        if actors:
            p.put(ACTOR_POOL + 0x118 * (actors - 1), 0)
        else:
            p.put(FREE_ACTOR, 0)
    elif failure == "texture":
        p.put(FLOOR, p.get(TOP) - 0x200)
    else:
        p.put(FREE_CONTROLLER, 0)
    entries, results, writes = [], [], []

    def observe(cpu, pc, *_):
        if pc == MAKE:
            require(not p.get(POOL + 0x6E0), "impact must start without a template")
            entries.append(pc)
        if pc in (0x802F006C, 0x802F0088):
            results.append((p.get(POOL + 0x6E0), p.reg(UC_MIPS_REG_V0)))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    attempt(p, 0x802F0024, 0x802F00B0, protected, writes)
    n = actors + 1 if protected else 6
    require(len(entries) == n, (failure, actors, len(entries)))
    expected = []
    for index in range(n):
        if index < actors:
            expected.append((0x8005F2EC, phys(POOL + STRIDE * (index + 1)) + 0x708, 4, 1))
        if failure == "controller":
            expected.append((0x8005F2EC, 0x708, 4, 1))
            if protected:
                break
        actor = ACTOR_POOL + 0x118 * index if index < actors else 0
        for pc, offset in ((0x802F0084, 0x14), (0x802F00AC, 0x18)):
            result, speed = results.pop(0)
            require(actor == result and ((speed + 99999) & 0xFFFFFFFF) < 200000,
                    (index, hex(actor), hex(result), hex(speed)))
            expected.append((pc, phys(actor) + offset, 4, speed))
            if not actor and protected:
                break
    require(not results and writes == expected, (failure, actors, writes, expected))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for available, protected in ((True, False), (False, False), (False, True)):
        capture(rom, available, protected)
    for actors in range(7):
        impacts(rom, actors, False)
        if actors != 6:
            impacts(rom, actors, True)
    for failure in ("texture", "controller"):
        for protect in (False, True):
            impacts(rom, 0, protect, failure)
    print("Prison gate clone and six-impact loop passed 20 bounded cases")
