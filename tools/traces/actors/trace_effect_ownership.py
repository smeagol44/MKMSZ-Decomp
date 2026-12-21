"""Run the stock effect constructor, animation, followers and releases on seeded pools."""
from argparse import ArgumentParser

from unicorn.mips_const import UC_MIPS_REG_V0, UC_MIPS_REG_V1

from engine_contracts import (
    CURRENT, FREE_ACTOR, FREE_CONTROLLER, POOL, Probe, RETURN, STACK, phys,
)
from layout import read_rom, require
from traces.stages.trace_prison_intro import ACTOR_POOL, RESOURCE, payload
from workpkg import tail_references

CLONE, DISPATCH, MAKE = 0x8002830C, 0x80028610, 0x8005EF5C
OWNER, RESOURCES, ACTIVE = 0x800B8D1C, 0x802E82B8, 0x80111C98
FLOOR, TOP = 0x801AE478, 0x800BF2FC
# Initial dynamic handle 0x140, selector 0xC0, texture 0x200.
PAL_ACTIVE, REFS, BUSY = 0x80291002, 0x800B8054, 0x802EA3FE


def fixture(rom, temple=False, *, scope="global"):
    p = Probe(rom, "overlay_temple" if temple else scope)
    p.run(0x80028280)
    p.run(0x80024520)
    p.put(0x802ECE2C, 0, 2)
    p.put(0x802ECD44, 0, 2)
    p.put(RESOURCES, RESOURCE)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "60" if temple else "49")))
    p.put(TOP, 0x80400000)
    p.put(FLOOR, 0x80350000)
    p.put(0x802C16C0, 0xFFFFFFFF)
    p.put(PAL_ACTIVE, 0xFFFF, 2)
    parent = p.run(CLONE, args=(0x15, RETURN))[0]
    require(parent == POOL, "first controller")
    p.put(CURRENT, parent)
    p.put(parent + 0x6DA, 900, 2)
    p.put(parent + 0x6E0, 0)
    p.put(STACK + 0x10, 2)
    p.put(STACK + 0x14, 0)
    return p


def create(p, stop=RETURN):
    p.run(MAKE, end=stop, args=(3, 0x800B12DC, 0x4000, 0x5000), count=50000)
    return p.get(POOL + 0x6E0)


def handles(p, live):
    require((p.get(PAL_ACTIVE, 2), p.get(REFS, 2), p.get(BUSY, 2)) ==
            ((0xC0, 1, 1) if live else (0xFFFF, 0, 0)), "effect handles")


def reset(rom):
    p = fixture(rom)
    actor = create(p)
    for index in range(1, 80):
        require(p.run(0x800245A4)[0] == actor + 0x118*index, ("actor order", index))
    require(not p.run(0x800245A4)[0] and p.get(ACTIVE) == actor, "exhausted actor pool")
    # Deliberately reset under a live owner. Reset reconstructs the links,
    # leaving both payload and external references for the caller to manage.
    owner = p.get(OWNER)
    p.run(0x80024520)
    require(not p.get(ACTIVE) and p.get(owner + 0x6E0) == actor and
            p.get(actor + 4) == owner and p.get(actor + 0x2C) == 0x4000, "payload survives")
    node = p.get(FREE_ACTOR)
    for index in range(80):
        require(node == ACTOR_POOL + 0x118*index, ("reset order", index))
        node = p.get(node)
    require(not node, "terminal link")
    require(p.run(0x800245A4)[0] == actor and not p.get(actor + 4) and
            not p.get(actor + 0x2C), "actor cleared on reuse")


def failures(rom):
    p = fixture(rom)
    # Empty cache and every dynamic palette busy. Stock error handling
    # returns zero through v0. Only a negative result would abort here.
    p.put(PAL_ACTIVE, 0, 2)
    a = create(p)
    require(a and p.get(a + 0x9E, 2) == 0xFF80 and p.get(OWNER), "handle zero")
    p = fixture(rom)
    p.put(FLOOR, p.get(TOP) - 0x200)
    require(not create(p) and not p.get(ACTIVE) and not p.get(POOL), "texture failure")
    handles(p, False)
    p = fixture(rom)
    p.put(FREE_ACTOR, 0)
    require(not create(p) and not p.get(ACTIVE) and not p.get(POOL), "selector failure")
    handles(p, False)
    p = fixture(rom)
    p.put(FREE_CONTROLLER, 0)
    # Stop before jumping. The delay slot would store 1 through zero +708.
    require(not create(p, 0x8005F2E8) and not p.get(OWNER) and not p.get(ACTIVE) and
            p.get(FREE_ACTOR) == ACTOR_POOL and p.reg(UC_MIPS_REG_V0) == 1 and
            p.reg(UC_MIPS_REG_V1) == 0, "owner clone failure")
    handles(p, True)
    for head in (FREE_ACTOR, FREE_CONTROLLER):
        p = fixture(rom)
        a = create(p)
        owner = p.get(OWNER)
        free = p.get(FREE_ACTOR)
        p.put(head, 0)
        require(not create(p) and p.get(OWNER) == owner == p.get(POOL) and
                p.get(ACTIVE) == a and not p.get(a), "duplicate failure")
        require(p.get(FREE_ACTOR) == (0 if head == FREE_ACTOR else free), "duplicate return")
        handles(p, True)


def advance(p, count):
    for _ in range(count):
        p.run(DISPATCH, count=50000)


def pair(rom, swap):
    p = fixture(rom)
    a = create(p)
    owner = p.get(OWNER)
    b = create(p)
    follower = p.get(POOL)
    require(a == ACTOR_POOL and b == a + 0x118 and p.get(a) == b, "two actors")
    require(p.get(a + 4) == p.get(b + 4) == owner == p.get(follower + 0x714), "owner")
    require(p.get(a + 0x7C) == p.get(b + 0x7C) == a + 0x108, "borrowed inline bounds")
    require(p.get(owner + 0x708) == 1 and p.get(follower) == owner, "published latch")
    if swap:
        p.run(0x800287C8, args=(owner, follower))
    advance(p, 1)
    require((p.get(a + 0x74) == p.get(b + 0x74)) == swap, "first frame order")
    advance(p, 27)
    handles(p, True)
    advance(p, 1)
    handles(p, False)
    require(not p.get(owner + 0x708) and p.get(owner + 0x6DA, 2) == 6, "owner clears")
    if not swap:
        require(p.get(ACTIVE) == b and p.get(FREE_ACTOR) == a, "borrower still linked")
        # The bounds pointer is now into an immediately reusable actor.
        require(p.run(0x800245A4)[0] == a and p.get(b + 0x7C) == a + 0x108, "reuse")
        advance(p, 4)
    require(not p.get(ACTIVE) and p.get(FREE_ACTOR) == b and
            p.get(FREE_CONTROLLER) == follower and p.get(POOL) == owner, "follower released")
    advance(p, 6 if swap else 2)
    require(not p.get(POOL) and p.get(FREE_CONTROLLER) == owner == p.get(OWNER), "stale global")


def temple_burst(rom):
    p = fixture(rom, temple=True)
    p.put(0x80111FF8, 0x80330000)
    p.put(0x8033002C, 28)
    p.put(0x80330030, 43)
    p.run(0x802F0918, args=(0,), count=100000)
    owner = p.get(OWNER)
    child = p.get(POOL)
    require(owner == child and p.get(owner + 8) == 0x8005EDF4, "swap to front")
    for offset in (-128, -64, 0, 64, 128):
        actor = p.get(child + 0x6E0)
        require(p.get(actor + 4) == owner and
                p.get(actor + 0x2C) == ((28 + offset) << 8) & 0xFFFFFFFF, "temple order")
        if child != owner:
            require(p.get(child + 8) == 0x8005EE94 and p.get(child + 0x714) == owner, "follower")
        child = p.get(child)
    require(child == 0, "five children")
    advance(p, 52)
    handles(p, True)
    advance(p, 1)
    handles(p, False)
    require(not p.get(ACTIVE) and p.get(POOL) == owner and not p.get(owner), "group release")
    advance(p, 6)
    require(not p.get(POOL), "group complete")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    refs = tail_references(image, "global", MAKE, MAKE + 4)
    require(len(refs) == 41 and all("transfer to" in r for r in refs), "effect call sites")
    reset(image)
    failures(image)
    for reorder in (False, True):
        pair(image, reorder)
    temple_burst(image)
    print("80 actors, 41 constructor sites, six exhaustion cases, both child orders and Temple burst checked")
