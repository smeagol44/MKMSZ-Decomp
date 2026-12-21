"""Track burst successor stores and owner lifetime on synthetic controller lists."""
from argparse import ArgumentParser

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_PROT_EXEC,
                     UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_SP

from engine_contracts import (CONTROLLER_COUNT, CURRENT, FREE_ACTOR, FREE_CONTROLLER,
                              OBJECT, RETURN,
                              SENTINEL, STACK, phys)
from layout import read_rom, require
from traces.actors.trace_burst_contracts import BURST, fixture
from traces.actors.trace_effect_ownership import ACTIVE, CLONE, DISPATCH, FLOOR, PAL_ACTIVE, REFS, TOP, handles
from traces.inventory.trace_inventory_isolation import chain
from traces.stages.trace_prison_intro import payload
from traces.stages.trace_water_successor import PALETTE

STORE = 0x800607A0
REMOVE = 0x80028408


def active(p):
    actors = []
    node = p.get(ACTIVE)
    while node:
        require(node not in actors and len(actors) < 80, "actor chain")
        actors.append(node)
        node = p.get(node)
    return actors


def setup(rom, bank, live, parked, successor, actors):
    p, owner, prior = fixture(rom, bank, live, parked, successor)
    p.reg(UC_MIPS_REG_SP, STACK)
    p.run(0x80024520)
    p.put(TOP, 0x80400000)
    p.put(FLOOR, 0x80350000)
    p.put(0x802C16C0, 0xFFFFFFFF)
    p.put(PAL_ACTIVE, 0xFFFF, 2)
    p.put(0x802ECE2C, 0, 2)
    p.put(0x802ECD44, 0, 2)
    for node in chain(p, SENTINEL):
        if node != owner:
            p.put(node + 0x6DA, 500, 2)
    for _ in range(80 - actors):
        require(p.run(0x800245A4)[0], "reserve actor")
    return p, owner, prior


def tick(p, count=1):
    for _ in range(count):
        p.run(DISPATCH, count=200000)


def exercise(rom, bank, live, actors, *, parked=0, successor=False, protect=False, cancel=None):
    p, owner, prior = setup(rom, bank, live, parked, successor, actors)
    source, free = p.get(FREE_ACTOR), p.get(FREE_CONTROLLER)
    target = free or prior
    writes = []

    def record(cpu, access, address, size, value, user):
        if p.reg(UC_MIPS_REG_PC) == STORE:
            writes.append((address, size, value & 0xFFFFFFFF, p.get(owner), p.get(owner + 0x680)))

    destination = phys(target + 0x6F4)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, record, begin=destination, end=destination)
    p.put(0x6F4, 0xABC)
    if protect:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_READ | UC_PROT_EXEC)
    try:
        tick(p)
    except UcError as err:
        require(protect and err.errno == UC_ERR_WRITE_PROT and p.reg(UC_MIPS_REG_PC) == STORE,
                ("unexpected fault", err, hex(p.reg(UC_MIPS_REG_PC))))
    else:
        require(not protect, "missing protection fault")
    require(writes == [(destination, 4, owner, target, 0)], ("attempt", writes))
    require(p.get(owner + 0x6E0) == source and source in active(p), "live source")
    handles(p, True)
    if protect:
        require(not p.get(owner + 0x680) and p.get(0x6F4) == 0xABC, "fault before publication")
        return
    require(p.get(target + 0x6F4) == owner and p.get(owner + 0x680) == 1, "credit")
    if not free or actors == 1:
        require(p.get(owner) == prior and p.get(FREE_CONTROLLER) == free, "no surviving child")
        tick(p, 64)
        require(source == p.get(ACTIVE) and owner in chain(p, SENTINEL)
                and p.get(owner + 0x680) == 1, "no completion")
        handles(p, True)
        return
    require(p.get(free + 8) == 0x800287B8 and p.get(owner) == free, "linked child")
    actors_at_wait = active(p)
    require(len(actors_at_wait) == 2, "live pair")
    if cancel:
        p.put(CURRENT, SENTINEL)
        p.run(REMOVE, args=(free if cancel == "child" else owner,))
        if cancel == "child":
            tick(p, 64)
            require(active(p) == actors_at_wait and p.get(owner + 0x680) == 1
                    and owner in chain(p, SENTINEL), "interrupted before decrement")
            handles(p, True)
            return
        require(p.run(CLONE, args=(0x35, RETURN))[0] == owner, "reused owner")
        require(p.get(owner + 0x680) == 1, "counter survives reuse")
        p.put(owner + 0x6DA, 500, 2)
        p.put(owner + 0x680, 7)
    tick(p, 47)
    require(active(p) == actors_at_wait and p.get(owner + 0x680) == (7 if cancel else 1),
            "before child completion")
    tick(p)
    require(p.get(ACTIVE) == source and not p.get(source) and free not in chain(p, SENTINEL)
            and p.get(owner + 0x680) == (6 if cancel else 0), "decrement original address")
    handles(p, True)
    if cancel:
        tick(p, 16)
        require(p.get(ACTIVE) == source and p.get(owner + 8) == RETURN, "no owner cleanup")
        handles(p, True)
        return
    tick(p)
    require(not p.get(ACTIVE) and p.get(FREE_ACTOR) == source, "remove source")
    tick(p)
    handles(p, True)
    tick(p)
    handles(p, False)
    require(owner not in chain(p, SENTINEL), "owner exit")


def palette(rom, bank):
    for source in ("absent", "actor", "controller"):
        keys = (0,) if source == "absent" else (0, 0xD, 0xE, 0xF, 0x10, 0x13, 0x14, 0x18, 0x19, 0xFFFF)
        for key in keys:
            p, owner, prior = setup(rom, bank, 64, 0, True, 2)
            record = {"absent": 0, "actor": OBJECT, "controller": prior}[source]
            p.put(owner + 0x6E0, record)
            if record:
                p.put(record + 0x78, key, 2)
            p.run(BURST, PALETTE)
            alternate = key in (14, 15) or 20 <= key <= 24
            require(p.reg(UC_MIPS_REG_A0) == (0x800B1994 if alternate else 0x800B1950),
                    (source, key))


def pair(rom, bank, mirror):
    # Use the player-launch allocation, substituting the 80056780 caller's
    # entry and a synthetic subject. Everything from dispatch runs on stock code.
    p, launcher, _ = setup(rom, bank, 2, 0, False, 12)
    p.put(launcher + 8, 0x800566AC)
    p.put(OBJECT + 0x2C, 0x50000)
    p.put(OBJECT + 0x30, 0x10000)
    p.put(OBJECT + 0x34, 0x101)
    p.put(OBJECT + 0x8C, 0x10 if mirror else 0, 2)
    launches = []

    def observe(*args):
        c = p.get(CURRENT)
        launches.append((step, p.get(0x800A1614, 2),
                         [p.get(c + i) for i in range(0x6F4, 0x70C, 4)]))

    p.cpu.hook_add(UC_HOOK_CODE, observe, begin=BURST, end=BURST)
    for step in range(54):
        tick(p)
        if step == 4:
            require(launcher not in chain(p, SENTINEL) and not p.get(0x800A1614, 2), "launcher")
            require(p.get(REFS, 2) == 2 and sorted(p.get(a + 0x8C, 2) for a in active(p))
                    == [0x1040] * 6 + [0x1050] * 6, "concurrent render groups")
        if step == 51:
            require(not active(p) and p.get(REFS, 2) == 1, "one palette reference")
    x = 0x4B000 if mirror else 0x53200
    bounds = [x, x, 0x15000, 0x15000, 0x101, 5]
    require(launches == [(0, 0, bounds), (2, 0x10, bounds)], "paired endpoints")
    require(not active(p) and p.get(CONTROLLER_COUNT, 2) == 1, "only player remains")
    handles(p, False)


def failure(rom, bank, texture):
    p, owner, _ = setup(rom, bank, 64, 0, False, 1 if texture else 0)
    if texture:
        p.put(FLOOR, p.get(TOP) - 0x200)
    tick(p)
    require(not active(p), "source absent")
    if texture:
        require(owner not in chain(p, SENTINEL), "negative texture exits now")
    else:
        handles(p, True)
        tick(p)
        require(owner in chain(p, SENTINEL), "missing selector still waits")
        tick(p)
        require(owner not in chain(p, SENTINEL), "delayed owner exit")
    handles(p, False)


def main():
    args = ArgumentParser(description=__doc__)
    args.add_argument("rom")
    rom = read_rom(args.parse_args().rom)
    bank = payload(rom, "87")
    palette(rom, bank)
    for flag in (False, True):
        pair(rom, bank, mirror=flag)
        failure(rom, bank, texture=flag)
    for parked in (0, 32):
        exercise(rom, bank, 64, 2, parked=parked)
        exercise(rom, bank, 64, 1, parked=parked)
        exercise(rom, bank, 65, 2, parked=parked, successor=True)
        exercise(rom, bank, 65, 2, parked=parked)
        exercise(rom, bank, 65, 2, parked=parked, protect=True)
    for which in ("child", "owner"):
        exercise(rom, bank, 64, 2, cancel=which)
    print("Verified burst stores, child completion, interruption and delayed owner release")


if __name__ == "__main__":
    main()
