"""Stock Fire opponent wall contacts and the mutable damage halfword.

Install the real Fire wall list and overlay, synthetic process/actor inputs.
Return from sound and pause at waits. The optional continuation simulates
only a wait return with the same saved registers, not other processes.
"""

from argparse import ArgumentParser
from struct import unpack_from

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_READ,
                     UC_HOOK_MEM_WRITE, UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0

from engine_contracts import (
    ARGS, CONTROLLER_COUNT, CURRENT, FREE_CONTROLLER, OBJECT, PARENT, POOL,
    SENTINEL, STRIDE, Probe, phys,
)
from layout import read_rom, require
from traces.stages.trace_fire_geometry import SCENE, TRIGGERS, WAIT, jet_events, tables

SCAN, STORE, SOUND = 0x802EF538, 0x802EF8E0, 0x80064C18
STUMBLE, LAUNCH = 0x80051280, 0x80051450
CHILD, PLAYER, BOUNDS = POOL + STRIDE, OBJECT + 0x400, OBJECT + 0x200
MASK = 0xFFFFFFFF


def init_opponent(p, target, hp, x, top, height):
    p.put(target + 0x6D8, 2, 2)
    p.put(target + 0x654, hp, 2)
    p.put(target + 0x6E0, OBJECT)
    p.put(target + 0x6B2, 3, 2)
    p.put(OBJECT + 0x2C, x)
    # dy -6 and offset 108, both doubled before conversion to 24.8
    p.put(OBJECT + 0x30, (top + 102 * 512) & MASK)
    p.put(OBJECT + 0x7C, BOUNDS)
    p.put(BOUNDS + 14, 0xFFFA, 2)
    p.put(BOUNDS + 6, height, 2)
    p.put(OBJECT + 0xD8, 108)
    p.put(OBJECT + 0x78, 10, 2)
    p.put(OBJECT + 0x64, 0x2020)


def check(rom, i, dx, dy, height, response, *, mode="ok", hp=100, replace=False):
    p = Probe(rom)
    tables(p, rom)
    ids = [p.get(0x802F10D0 + 2*j, 2) for j in range(7)]
    require(ids == [3, 4, 5, 6, 33, 34, 35], "Fire block indices")
    walls = [unpack_from(">ii", p.cpu.mem_read(phys(SCENE + 8 + 60*k), 8)) for k in ids]
    require(min(b[0] - a[0] for a, b in zip(walls, walls[1:])) == 383, "separate X intervals")
    x, y = walls[i]
    p.put(CURRENT, PARENT)
    p.put(SENTINEL, PARENT)
    p.put(PARENT, POOL)
    p.put(PARENT + 0x6D8, 0x23, 2)
    p.put(CONTROLLER_COUNT, 2, 2)
    p.put(0x802E73DC, PLAYER)
    init_opponent(p, POOL, hp, x * 256 + dx, y * 256 + dy, height)
    p.put(OBJECT + 0x8C, 0x30 if dx < 0 else 0x20, 2)
    if replace:
        p.put(OBJECT + 0x64, 0x2820)
    if mode == "ok":
        p.put(FREE_CONTROLLER, CHILD)
    before = p.get(0x6E0)
    if mode == "protected":
        p.cpu.mem_protect(0, 4096, UC_PROT_READ | UC_PROT_EXEC)
    events = []

    def stop_at_sound(uc, pc, *_):
        events.append(tuple(p.reg(r) for r in ARGS[:3]))

    def write(uc, access, address, size, value, user):
        if p.reg(UC_MIPS_REG_PC) == STORE or phys(address) < 4096:
            events.append((p.reg(UC_MIPS_REG_PC), phys(address), size, value & MASK,
                           p.reg(UC_MIPS_REG_V0), p.reg(ARGS[0])))

    p.cpu.hook_add(UC_HOOK_CODE, stop_at_sound, begin=SOUND, end=SOUND)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write)
    fault = False
    try:
        p.run(SCAN, end=WAIT, stubs={SOUND: 0})
    except UcError as exc:
        if exc.errno != UC_ERR_WRITE_PROT:
            raise
        fault = True
    require(fault == (mode == "protected"), "fault outcome")
    if not response:
        require(not events and not p.get(POOL + 8) and p.get(POOL + 0x654, 2) == hp
                and p.reg(ARGS[0]) == 2 and p.get(FREE_CONTROLLER) == CHILD, "miss")
        return
    require(p.get(POOL + 8) == response and p.get(POOL + 12) == p.get(POOL + 16) == POOL + 0x620
            and p.get(POOL + 0x6DA, 2) == 1 and p.get(POOL + 0x6BE, 2) == 4
            and p.get(POOL + 0x6B2, 2) == 3, "reaction replaces stack and preserves +6B2")
    require(p.get(OBJECT + 0x8C, 2) == (0x20 if dx < 0 else 0x30)
            and p.get(OBJECT + 0x64) == (0x800 if replace else 0)
            and p.get(POOL + 0x654, 2) == max(0, hp - (6 if replace else 12)), "side and damage")
    child = CHILD if mode == "ok" else 0
    slot = child + 0x6E0
    require(events == [(0x146, 0, 64), (STORE, phys(slot), 4, PLAYER, child, 60)]
            and p.get(STORE - 4) == 0x0C00A1E5 and p.get(STORE) == 0xAC4306E0,
            ("sound and store in wait delay slot", events))
    require(p.get(slot) == (before if fault else PLAYER) and p.get(PARENT) == (child or POOL)
            and p.get(CONTROLLER_COUNT, 2) == (3 if child else 2), "slot and insertion")
    if child:
        require(p.get(child + 8) == 0x800604CC and p.get(child + 0x6D8, 2) == 0x35
                and p.get(child) == POOL, "effect class and entry")
    for node in (PARENT, child) if child else (PARENT,):
        package = [(x - 42)*256, (x + 42)*256, (y - 42)*256 + 0xD800, y*256 + 0xD800, 0, 8]
        require([p.get(node + 0x6F4 + 4*j) for j in range(6)] == [v & MASK for v in package],
                "inherited effect box")
    if fault:
        return
    # Finish the cached scan with the original controller unlinked.
    # Watch for any reads through it, its actor or the allocation result.
    p.put(PARENT, 0)
    reads = []

    def read(uc, access, address, size, value, user):
        if (phys(POOL) <= phys(address) < phys(CHILD + STRIDE)
                or phys(OBJECT) <= phys(address) < phys(PLAYER) or phys(address) < 4096):
            reads.append(address)

    hook = p.cpu.hook_add(UC_HOOK_MEM_READ, read)
    p.run(p.reg(UC_MIPS_REG_RA), end=WAIT)
    p.cpu.hook_del(hook)
    require(not reads and p.reg(ARGS[0]) == 2, "no dependence before short wait")
    if replace:
        # Same stack, new class 2 at the next lookup. Clear the old
        # mitigation flag. The first reduction still changes this hit.
        target = POOL + 2*STRIDE
        p.put(PARENT, target)
        init_opponent(p, target, 50, x*256, y*256 - 42*256, 21)
        p.run(p.reg(UC_MIPS_REG_RA), end=WAIT, stubs={SOUND: 0})
        require(p.get(target + 8) == STUMBLE and p.get(target + 0x654, 2) == 44
                and p.reg(ARGS[0]) == 60, "damage survives opponent replacement")


def damage_tests(rom):
    p = Probe(rom)
    addr = OBJECT + 0x800
    p.put(POOL + 0x6E0, OBJECT)
    p.put(0x802C1AC0, PARENT)
    for flags, state, action, kind, expected in (
            (0, 0, 0, 10, 13), (0x800, 0, 0, 10, 6), (0, 0x2000, 0, 10, 6),
            (0x800, 0x2000, 0, 10, 3), (0, 0x4000, 0, 10, 0),
            (0, 0, 0x504, 10, 0), (0, 0, 0, 29, 0)):
        p.put(OBJECT + 0x64, flags)
        p.put(OBJECT + 0x78, kind, 2)
        p.put(POOL + 0x6BC, state, 2)
        p.put(POOL + 0x6AA, action, 2)
        for hp in (3, 13, 14):
            p.put(addr, 13, 2)
            p.put(POOL + 0x654, hp, 2)
            result, _, _ = p.run(0x8002E1FC, args=(POOL, addr))
            require(p.get(addr, 2) == expected and p.get(POOL + 0x654, 2) == max(hp - expected, 0)
                    and result == (0x8000 if hp <= expected else 0x4000), "damage and result")


def reaction_tests(rom):
    """Check both callback prefixes, including the real velocity setter."""
    for entry in (STUMBLE, LAUNCH):
        for facing in (0, 0x10):
            p = Probe(rom)
            p.put(CURRENT, POOL)
            p.put(POOL + 0x6E0, OBJECT)
            p.put(OBJECT + 0x78, 10, 2)
            p.put(OBJECT + 0x8C, facing, 2)
            p.put(0x8009A910, 5)
            preamble, animation = 0x80053028, 0x80030E98
            stubs = {0x80064FA4: 0, 0x80064B98: 0, preamble: 0, WAIT: 0, 0x800572C4: 0,
                     animation: 0}
            calls = []

            def monitor(uc, pc, *_):
                if pc in (preamble, WAIT, animation):
                    count = {preamble: 4, WAIT: 1, animation: 2}[pc]
                    calls.append((pc, *(p.reg(r) for r in ARGS[:count])))

            p.cpu.hook_add(UC_HOOK_CODE, monitor)
            if entry == STUMBLE:
                p.run(STUMBLE, end=0x800328FC, stubs=stubs)
                velocity = (0x56666 if facing else -0x56666) & MASK
                require(calls == [(preamble, 0, 0x800533C8, 0, 0), (WAIT, 8), (animation, 6, 32)]
                        and p.get(OBJECT + 0x14) == p.get(OBJECT + 0x58) == velocity,
                        "stumble launch order and velocity")
            else:
                p.run(LAUNCH, end=0x800321D0, stubs=stubs)
                sp = p.reg(UC_MIPS_REG_SP)
                require(calls == [(preamble, 0, 0, 0, 0)]
                        and [p.reg(r) for r in ARGS] == [OBJECT, 0x64CCC, -0xB47AE & MASK, 0x8EE1]
                        and [p.get(sp + i) for i in (16, 20)] == [4, 30], "airborne arguments")


def jet_resume(rom):
    """The class-2 center test can wait before testing jets with a cached box."""
    distances = []
    for i in range(4):
        for event in jet_events(rom):
            p = Probe(rom)
            tables(p, rom)
            base = p.get(TRIGGERS)
            center = base + 60*p.get(0x802F16E6 + 6*i, 2)
            x, y = unpack_from(">ii", p.cpu.mem_read(phys(center), 8))
            p.put(CURRENT, PARENT)
            p.put(SENTINEL, PARENT)
            p.put(PARENT, POOL)
            p.put(PARENT + 0x6D8, 0x25, 2)
            p.put(0x802F18C0, 1, 2)
            p.put(0x802F18CE, i, 2)
            init_opponent(p, POOL, 100, x*256, y*256, 21)
            p.run(0x802F02A8, end=WAIT)
            require(p.get(POOL + 0x654, 2) == 64 and p.reg(ARGS[0]) == 8, "center hit")
            p.put(PARENT, 0)
            # Even if a new event selects any of the nine groups and all
            # three mask bits turn on during the waits, no X match is possible.
            p.put(0x802F18C2, 7, 2)
            p.put(0x802F18C4, p.get(base + 60*event + 28), 2)
            for j in range(3):
                jet = p.get(base + 60*event + 32 + 4*j)
                p.put(0x802F18C6 + 2*j, jet, 2)
                distances.append(abs(x - p.get(base + 60*jet)))
            for delay in (160, 2):
                _, reads, _ = p.run(p.reg(UC_MIPS_REG_RA), end=WAIT, stubs={0x800627B0: 0},
                                    watch=(POOL, POOL + STRIDE))
                require(not reads and p.reg(ARGS[0]) == delay, "no class-2 read after center wait")
    require(min(distances) == 1443 and min(distances) > 128 + 24 + 40 + 24,
            "center and jet X intervals are disjoint")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    damage_tests(rom)
    reaction_tests(rom)
    jet_resume(rom)
    for i in range(7):
        for dx in (-66*256, -1, 0, 67*256 - 1):
            check(rom, i, dx, -42*256, 21, STUMBLE)
        for dx in (-66*256 - 1, 67*256):
            check(rom, i, dx, -42*256, 21, None)
        for top, reaction in ((-84*256 - 1, None), (-84*256, LAUNCH), (255, LAUNCH), (256, None)):
            check(rom, i, -1, top, 21, reaction)
    check(rom, 0, 0, 0, 21, None, hp=0)
    check(rom, 0, 0, 0, 21, LAUNCH, hp=5)
    check(rom, 0, 0, 0, 21, LAUNCH, mode="protected")
    check(rom, 0, 0, 0, 21, LAUNCH, mode="writable", replace=True)
    print("Fire 802EF538: seven blocks, contact edges, two reactions, clone success and both "
          "failure mappings, continuation and damage across a class-2 replacement verified.")


if __name__ == "__main__":
    main()
