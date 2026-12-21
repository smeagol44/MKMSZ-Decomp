"""Check an unreferenced contact reaction in two builds, then stress N64 effect publication."""
from argparse import ArgumentParser
from struct import pack

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_READ,
                     UC_HOOK_MEM_WRITE_PROT, UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import (UC_MIPS_REG_0, UC_MIPS_REG_A0, UC_MIPS_REG_PC,
                                UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0)

from behavior import Machine
from census import walk
from engine_contracts import ARGS, CURRENT, FREE_ACTOR, FREE_CONTROLLER, POOL, STRIDE, Probe, phys
from layout import DELTA, read_rom, require
from paired_entries import call
from ports import load_ps
from traces.actors.trace_effect_ownership import ACTIVE, FLOOR, MAKE, OWNER, TOP, advance, fixture, handles
from traces.stages.trace_prison_intro import ACTOR_POOL
from workpkg import tail_references

N64 = (0x8004F7F8, 0x8004FA74, 0x8004FD64, 0x8004FF60)
PS1 = (0x80059EB0, 0x8005A150, 0x8005A464, 0x8005A684)
SOURCE = 0x80182000
SCRIPT = 0x80184000
SAMPLE = 0x2468
# Order of distinct direct calls in the middle interval.
ROLES = ("finish", "preamble", "cue", "query", "pan", "sound", "make", "draw",
         "motion", "land", "velocity", "select", "advance", "wait")


def boundaries(m):
    bounds = PS1 if m.ps else N64
    targets = []
    profiles = []
    for a, b, frame in zip(bounds, bounds[1:], (32, 48, 32)):
        code = m.read(phys(a), (b-a)//4)
        if a == bounds[1]:
            body, edges = walk(dict(zip(range(a, b, 4), code)), a, set(), {})
            require(body == set(range(a, b, 4)) and
                    all(edge[1] in ("branch", "jump", "call", "return") for edge in edges),
                    "review shared tails or transfers")
        require([w & 65535 for w in code if w >> 16 == 0x27BD] ==
                [65536-frame, frame] and code.count(0x03E00008) == 1 and
                code[-2] == 0x03E00008, "closed frame")
        calls = [0x80000000 | (w & 0x3FFFFFF) << 2 for w in code if w >> 26 == 3]
        for pc in calls:
            if pc not in targets:
                targets.append(pc)
        profiles.append([targets.index(pc) for pc in calls])
        if a == bounds[1]:
            roles = dict(zip(dict.fromkeys(calls), ROLES, strict=True))
    require(list(map(len, profiles)) == [17, 19, 12], "adjacent call counts")
    return profiles, roles


def paired(m, roles, air, face):
    # Only direct callees are stubbed. Execute the reaction's actual
    # pointer copies, argument setup, conditionals, stores and restores.
    ctrl, effect, base = 0x181000, 0x80183000, 0x80185000
    current, resources, offset = ((0xD8118, 0xD82F4, 0x3E0) if m.ps else
                                  (0x2ECE20, 0x2E82B8, 0x6E0))
    slot = ctrl + offset
    m.write(current, [0x80000000 | ctrl])
    m.write(resources, [base])
    m.write(slot, [SOURCE, SCRIPT])
    m.write(slot + 0x34, [1 if face else 0xFFFFFFFF, 0x30000])
    m.write(phys(SOURCE) + 0x2C, [0x400])
    m.cpu.mem_write(slot - 0x8C, pack(m.fmt + "H", 99))
    m.cpu.mem_write(phys(SOURCE) + 0x8C, pack(m.fmt + "H", 0x10 if face else 0))
    tokens = iter([0x4000, 0, 0x4000, 0x4002, 0x4000, 0, 0x4002])
    events, emissions = [], []
    advances = 0

    def visit(cpu, pc, *_):
        nonlocal advances
        if pc not in roles:
            return
        name = roles[pc]
        events.append(name)
        a, b, x, y = [cpu.reg_read(r) for r in ARGS]
        result = 0
        if name == "query":
            result = 0x8000 if air else 0x4000
        if name == "velocity":
            require((a, b) == (SOURCE, 0xF4CC if face else 0xFFFF0B34), "direction")
        if name == "select":
            require((a, b) == (0, 32), "sequence")
        if name == "advance":
            require(a == SOURCE and m.read(slot, 2) == (SOURCE, SCRIPT), "resumed source")
            result = next(tokens)
            advances += 1
        if name == "wait":
            require(a == 4, "wait")
        if name == "make":
            require(m.read(slot, 1) == (0,) and (a, b, x, y) ==
                    (3, base + 0x42D0, 0xFFFFE600 if face else 0x2200, 0x25800),
                    "effect inputs")
            require(m.read(phys(cpu.reg_read(UC_MIPS_REG_SP)) + 16, 2) == (0, 0), "stack args")
            m.write(slot, [effect, 0x80186000])
            emissions.append(advances)
        if name == "draw":
            require(a == 0x12000, "velocity bound")
            result = SAMPLE
        if name == "motion":
            require((a, b, x, y) == (SOURCE, 0x10333, 0xFFFA5C29, 0x7851), "motion")
        if name == "finish":
            require(a == SOURCE and m.read(slot, 1) == (SOURCE,), "source restored")
        cpu.reg_write(UC_MIPS_REG_V0, result)
        cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    hook = m.cpu.hook_add(UC_HOOK_CODE, visit)
    try:
        call(m, *(PS1 if m.ps else N64)[1:3])
    finally:
        m.cpu.hook_del(hook)
    require(emissions == ([0] if air else [1, 3, 6]) and
            events.count("wait") == (0 if air else 3) and events[-1] == "finish", events)
    require(m.read(phys(effect) + 0x14, 2) == (SAMPLE, 0xFFFDE000 if air else 0xFFFCE000),
            "effect velocity")
    return events


def pressure(rom, air, failure, protect):
    p = fixture(rom)
    slot = POOL + 0x6E0
    p.put(POOL + 0x654, 99, 2)
    p.put(POOL + 0x6B2, int(air), 2)
    p.put(slot, SOURCE)
    p.put(slot + 4, SCRIPT)
    p.put(slot + 0x34, 1)
    p.put(slot + 0x38, 0x30000)
    p.put(SOURCE + 0x2C, 0x400)
    p.put(SOURCE + 0x8C, 16, 2)
    # Run the stock field query, velocity setter, random range reduction,
    # constructor, allocators and list calls. One animated emission.
    stubs = {pc: 0 for pc in (0x80053028, 0x800579D4, 0x80064C18, 0x80065200,
                              0x800321D0, 0x800541D4, 0x8002FE54, 0x80028794, 0x800304C0)}
    stubs[0x80015F28] = 0x12000 + SAMPLE - 1
    if failure == "palette":
        stubs[0x8001C528] = 0xFFFFFFFF
    if failure == "texture":
        p.put(FLOOR, p.get(TOP) - 0x200)
    if failure == "actor":
        p.put(FREE_ACTOR, 0)
    if failure == "owner":
        p.put(FREE_CONTROLLER, 0)
    actor = 0 if failure else ACTOR_POOL
    phase = 0xFFFDE000 if air else 0xFFFCE000
    xpc, ypc = (0x8004FB88, 0x8004FB98) if air else (0x8004FCF8, 0x8004FD08)
    sites = {xpc: (actor + 0x14, SAMPLE), ypc: (actor + 0x18, phase)}
    if failure == "owner":
        sites = {0x8005F2EC: (0x708, 1), **sites}
    low = bytearray(p.cpu.mem_read(0, 4096))
    stops = list(sites)[:protect] if failure and protect else list(sites)
    order, faults, draws = [], [], []
    animation = iter([0x4000, 0x4002, 2])

    def observe(cpu, pc, *_):
        if pc == 0x800304C0:
            require(p.get(slot) == SOURCE and p.get(slot + 4) == SCRIPT, "restored stream")
            stubs[pc] = next(animation)
        if pc == MAKE:
            require(not p.get(slot) and p.reg(UC_MIPS_REG_A0) == 3, "new group")
        if pc == 0x80015FD8:
            draws.append(p.reg(UC_MIPS_REG_A0))
        if pc == 0x800321D0:
            require(p.get(slot) == SOURCE and p.reg(UC_MIPS_REG_A0) == SOURCE,
                    "motion uses saved actor")
        if pc not in sites:
            return
        ins = p.get(pc)
        address = p.reg(UC_MIPS_REG_0 + (ins >> 21 & 31)) + (ins & 65535)
        value = p.reg(UC_MIPS_REG_0 + (ins >> 16 & 31))
        require(ins >> 26 == 43 and (address, value) == sites[pc], ("sw", pc, address, value))
        if pc in (xpc, ypc):
            require(p.get(slot) == actor and p.get(ACTIVE) == actor, "published actor")
        if pc == ypc:
            require(p.get(actor + 0x14) == SAMPLE, "first velocity completed")
        order.append(pc)
        if len(order) == protect:
            cpu.mem_protect(0, 4096, UC_PROT_EXEC | UC_PROT_READ)

    def fault(cpu, mode, addr, size, value, _):
        faults.append((addr, size, value))
        return False

    def low_read(cpu, mode, addr, size, value, _):
        raise ValueError(("unexpected low read", hex(p.reg(UC_MIPS_REG_PC)), addr, size))

    hook = p.cpu.hook_add(UC_HOOK_CODE, observe)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE_PROT, fault)
    p.cpu.hook_add(UC_HOOK_MEM_READ, low_read, begin=0, end=4095)
    try:
        p.run(N64[1], 0x800328FC, stubs=stubs, count=100000)
    except UcError as exc:
        addr, value = sites[stops[-1]]
        require(failure and protect and exc.errno == UC_ERR_WRITE_PROT and
                faults == [(addr, 4, value)], (failure, protect, exc, faults))
    else:
        require(not faults and not (failure and protect) and p.get(slot) == SOURCE and
                p.reg(UC_MIPS_REG_A0) == SOURCE, "completed reaction")
        if not air:
            require(p.get(slot + 4) == SCRIPT, "animation cursor restored")
        handles(p, failure in (None, "owner"))
        if not failure:
            require(p.get(OWNER) == POOL + STRIDE and p.get(actor + 4) == p.get(OWNER)
                    and p.get(actor + 0x18) == phase, "effect ownership")
    require(order == stops and draws == ([0x12000] if xpc in stops else []),
            (failure, protect, order, draws))
    for pc in stops[:len(stops)-len(faults)]:
        addr, value = sites[pc]
        if addr < 4096:
            low[addr:addr+4] = value.to_bytes(4, "big")
    require(p.cpu.mem_read(0, 4096) == low, "other low-page changes")
    if not failure:
        p.cpu.hook_del(hook)
        advance(p, 80)
        require(not p.get(ACTIVE) and not p.get(POOL) and p.get(slot) == SOURCE,
                "independent owner cleanup")
        handles(p, False)


def query(rom):
    refs = tail_references(rom, "global", 0x8002B690, 0x8002B694)
    require(len(refs) == 10 and all("transfer to" in s for s in refs), "review motion calls")
    p = Probe(rom)
    p.put(CURRENT, POOL)
    p.put(POOL + 0x6E0, SOURCE)
    for marker in (0, 1, 0xFFFF, 0x8000):
        p.put(POOL + 0x6B2, marker, 2)
        for address in (SOURCE, POOL + 8, 0):
            result, reads, writes = p.run(0x8002B690, args=(address,),
                                          watch=(POOL, POOL + STRIDE))
            require(reads == [0x6B2, 0x6B3] and not writes and
                    result == (0x8000 if marker else 0x4000), "motion status")


def early(rom):
    p = fixture(rom)
    p.put(POOL + 0x654, 0, 2)
    p.put(POOL + 0x6E0, SOURCE)
    p.run(N64[1], 0x800328FC)
    require(p.reg(UC_MIPS_REG_A0) == SOURCE and p.reg(UC_MIPS_REG_RA) == 0x8004FAAC,
            "zero health reaches early recovery")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("ps1_zip")
    args = parser.parse_args()
    image = read_rom(args.rom)
    skip = set(range(N64[1] - DELTA, N64[2] - DELTA, 4))
    require(not tail_references(image, "global", *N64[1:3], skip), "review external entry")
    engines = (Machine(image[0x1000:0xB4FC0], False), Machine(load_ps(args.ps1_zip)[0], True))
    (left, nroles), (right, proles) = map(boundaries, engines)
    require(left == right, "three adjacent call profiles")
    query(image)
    early(image)
    for airborne in (False, True):
        for facing in (False, True):
            require(paired(engines[0], nroles, airborne, facing) ==
                    paired(engines[1], proles, airborne, facing), "paired behavior")
        for shortage in (None, "palette", "texture", "actor", "owner"):
            for protection in range(4 if shortage == "owner" else 3):
                pressure(image, airborne, shortage, protection)
    print("Three adjacent call profiles, four paired executions and 32 N64 pressure tests passed")
