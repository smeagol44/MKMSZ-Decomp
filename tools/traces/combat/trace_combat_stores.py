"""Check combat callers issuing stores after controller allocation.

The allocator is real. Pool heads and actors are synthetic. Animation,
waits, motion, and external services are modeled. No child executes.
See docs/campaigns/omega/12/omega12-low-access.md for the limits of the guest memory model.
"""
from argparse import ArgumentParser

from unicorn import (
    UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_PROT_EXEC, UC_PROT_READ, UcError,
)
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_V0

from engine_contracts import (
    ARGS, CURRENT, FREE_CONTROLLER, OBJECT, PARENT, POOL, SENTINEL, STATE, STRIDE, Probe, phys,
)
from layout import read_rom, require

PLAYER, CLONE, WAIT = 0x802C1AC0, 0x8002830C, 0x80028794
MASK = 0xFFFFFFFF
CASES = ((1, False), (0, False), (0, True))
SHOTS = ((0x80043DD4, 4, 0), (0x80043E00, 1, 0), (0x80043E2C, 2, 1),
         (0x80043E58, 5, 1), (0x80043E84, 3, 2))


def world(rom, slots):
    p = Probe(rom)
    p.put(0x802E7204, STATE + 0x800)
    p.put(CURRENT, PARENT)
    p.put(PARENT + 0x6E0, OBJECT)
    p.put(PARENT + 0x6D8, 2, 2)
    p.put(PLAYER, STATE)
    if slots:
        p.put(FREE_CONTROLLER, POOL)
        for index in range(slots - 1):
            p.put(POOL + index * STRIDE, POOL + (index + 1) * STRIDE)
    return p


def check(p, start, stubs, requests, stores, protected):
    """Check the exact order, address, width, value and instruction for each store."""
    calls, writes = [], []

    def allocate(*_):
        calls.append((p.reg(ARGS[0]), p.reg(ARGS[1]), p.get(FREE_CONTROLLER)))

    def write(_, access, address, size, value, data):
        writes.append((p.reg(UC_MIPS_REG_PC), phys(address), size, value & MASK))

    p.cpu.hook_add(UC_HOOK_CODE, allocate, begin=CLONE + 4, end=CLONE + 4)
    # Only hook payload writes. A Unicorn MIPS store hook in a delay
    # slot can cause the next PC hook to run twice. Count outgoing calls
    # at their branch sites. Both immediate targets below start with a
    # LUI into a caller-saved register, discarded by the modeled helper.
    for base in (0, POOL, POOL + STRIDE):
        p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=phys(base) + 0x63C, end=phys(base) + 0x69F)
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_READ | UC_PROT_EXEC)
        stop = next(i for i, (_, a, _) in enumerate(stores) if a < 0x1000)
        stores = stores[:stop + 1]
        before = p.get(stores[-1][1])
    try:
        p.run(start, stubs=stubs)
        require(not protected, "missing protected write")
    except UcError as error:
        require(protected and error.errno == UC_ERR_WRITE_PROT and
                p.get(stores[-1][1]) == before, ("unexpected fault", error))
    require(calls == requests, ("allocation requests", calls, requests))
    expected = [(pc, phys(address), 4, value) for pc, address, value in stores]
    require(writes == expected, ("store sequence", writes, expected))
    for _, address, value in stores[:len(stores) - int(protected)]:
        require(p.get(address) == value, ("committed store", hex(address)))


def shot(rom, choice, kind, second, slots, protected):
    # For the second site, consume an additional slot at the first site.
    p = world(rom, slots + second)
    entry, sequence, strike = SHOTS[choice]
    row = 0x800A0CF4 + 0xA0 * choice + 40 * (kind - 21)
    values = [p.get(row + i * 4) for i in range(10)]
    p.put(OBJECT + 0x78, kind, 2)
    p.put(OBJECT + 0x8C, 0x150, 2)
    p.put(OBJECT + 0x2C, 0x123400)
    p.put(OBJECT + 0x30, 0xFFFE0000)
    p.put(PARENT + 0x6B4, 0xFFFF8000)
    p.put(PARENT + 0x6BC, 0xFFFF, 2)
    p.put(STATE + 0x6AA, 0x610 if second else 0x60F, 2)
    p.put(0x80111528, 0x80200000)
    p.put(0x802E823C, 0x80220000)
    first = POOL if slots or second else 0
    requests = [(0x806, 0x80043EB0, first)]
    stores = [(0x80043BE0 + 8 * i, first + 0x680 + i * 4, values[i]) for i in range(5)]
    stores += [(0x80043C0C, first + 0x694, values[5]), (0x80043C1C, first + 0x69C, strike),
               (0x80043C20, first + 0x698, values[6])]
    if second:
        base = POOL + STRIDE if slots else 0
        requests.append((0x207, 0x8005E1FC, base))
        stores += [(0x80043D54, base + 0x684, 0x80220000), (0x80043D5C, base + 0x690, 1),
                   (0x80043D64, base + 0x688, 0x19134), (0x80043D68, base + 0x68C, 0),
                   (0x80043D70, base + 0x680, 0x3900)]

    calls = []

    def record(_, pc, *_args):
        calls.append((pc, *(p.reg(reg) for reg in ARGS[:3])))

    stubs = dict.fromkeys((0x80032880, 0x8002FE54, 0x800304C0, WAIT, 0x80032734, 0x80031070), 0)
    for pc in stubs:
        p.cpu.hook_add(UC_HOOK_CODE, record, begin=pc, end=pc)
    check(p, entry, stubs, requests, stores, protected)
    require(calls[1][:3] == (0x8002FE54, 1, sequence), "wrapper sequence")
    # Kind is the delay slot at 80043BD4. Both coordinates precede the
    # second clone, with Y in its delay slot at 80043D30.
    inherited = (values[8], values[9], kind)
    for base in (PARENT, first) if first else (PARENT,):
        require(tuple(p.get(base + i) for i in (0x6F4, 0x6F8, 0x6FC)) == inherited, "shot inputs")
    stop = protected and not second
    require([a for pc, a, _, _ in calls if pc == WAIT] == [2] * 3 + [1] * (0 if stop else 24),
            "waits")
    speed = values[7]
    require(speed < 0x80000000, "nonnegative stock recoil")
    expected = []
    for _ in range(0 if stop else 20):
        expected.append(speed)
        speed -= speed >> 2
    require([v for pc, _, _, v in calls if pc == 0x80032734] == expected, "recoil")
    if second:
        for base in (PARENT, POOL + STRIDE) if slots else (PARENT,):
            require((p.get(base + 0x714), p.get(base + 0x718)) == (0x123400, 0xFFFE0000), "XY")
        require(p.get(OBJECT + 0x78, 2) == 20 and p.get(OBJECT + 0x98) == 0x80200000, "actor")
        require(p.get(OBJECT + 0x8C, 2) == (0x150 if protected else 0x50), "post-store flags")


def reaction(rom, player, slots, protected):
    p = world(rom, slots)
    owner = PARENT if player else STATE
    p.put(PLAYER, owner)
    p.put(PARENT + 0x63C, OBJECT + 0x200)
    p.put(OBJECT + 0x78, 4, 2)
    p.put(OBJECT + 0x278, 12, 2)
    base = POOL if slots else 0
    calls = []
    stubs = dict.fromkeys((0x80064FA4, 0x80064B98, 0x80053028, 0x800556A4, 0x80064C18,
                           0x80001F8C, 0x800321D0, 0x80064D78, 0x80054158), 0)
    for pc in (0x80058A44, 0x80058A78, 0x80058AE8, 0x80058B40):
        p.cpu.hook_add(UC_HOOK_CODE, lambda _, a, *_args: calls.append(a), begin=pc, end=pc)
    check(p, 0x80058A3C, stubs, [(0x100, 0x8003FD30, base)],
          [(0x80058AE4, base + 0x680, 7), (0x80058AEC, base + 0x684, owner)], protected)
    expected = [0x80058A44, 0x80058A78]
    if not protected:
        expected += [0x80058AE8] + ([0x80058B40] if player else [])
    require(calls == expected, "reaction services")


def ice_clone(rom, facing, slots, protected):
    p = world(rom, slots)
    p.put(PLAYER, PARENT)
    p.put(0x802E73DC, OBJECT)
    p.put(OBJECT + 0x8C, facing, 2)
    p.put(PARENT + 0x63C, OBJECT + 0x200)
    p.put(PARENT + 0x640, STATE)
    p.put(PARENT + 0x6E4, OBJECT + 0x400)
    p.put(0x802C0CE8, 0x1234)
    base = POOL if slots else 0
    stubs = dict.fromkeys((0x8002B74C, 0x8002FE54, 0x800321D0, 0x80031EF0, 0x800304C0,
                           WAIT, 0x800328FC), 0)
    calls = []
    for pc in (0x800597F0, 0x80059888):
        p.cpu.hook_add(UC_HOOK_CODE, lambda _, a, *_args: calls.append(a), begin=pc, end=pc)
    check(p, 0x80059750, stubs, [(0x204, 0x800598BC, base)],
          [(0x800597E0, base + 0x63C, OBJECT + 0x200), (0x800597F4, base + 0x640, STATE)], protected)
    require(p.get(0x80111FD4) == 0x1234 and p.get(0x802E7DFC) == 0x8009F988 and
            p.get(PARENT + 0x6AA, 2) == (0x202 if protected else 0x304), "clone state")
    require(calls == ([] if protected else [0x800597F0, 0x80059888]), "animation")
    if not protected:
        require(p.get(OBJECT + 0x14) == ((0x64CCC if facing else -0x64CCC) & MASK), "retreat")


def change_kind(rom, kind, slots=0, protected=False):
    p = world(rom, slots)
    p.reg(ARGS[0], OBJECT)
    p.put(OBJECT + 0x78, kind, 2)
    p.put(OBJECT + 0x8C, 0x140, 2)
    p.put(OBJECT + 0x2C, 0x112200)
    p.put(OBJECT + 0x30, 0xFFFFA000)
    p.put(PARENT + 0x6E4, 0x80330000)
    p.put(PARENT + 0x6B4, 0xFFFF8000)
    p.put(PARENT + 0x6BC, 0xFFFF, 2)
    p.put(0x801AE46C, 0x801D0000)
    p.put(0x801114C0, 0x801E0000)
    p.put(0x802E7268, 0x801F0000)
    base = POOL if slots else 0
    if kind == 2:
        new_kind, resource = 1, 0x801D0000
        stores = [(0x80057368, base + 0x684, resource), (0x80057370, base + 0x68C, 1),
                  (0x80057378, base + 0x688, 0x22AD8), (0x8005737C, base + 0x690, 0),
                  (0x80057388, base + 0x680, 0x4300)]
    elif kind == 5:
        new_kind, resource = 26, 0x801E0000
        stores = [(0x80057410, base + 0x688, 0xA264), (0x80057418, base + 0x684, 0x801F0000),
                  (0x8005741C, base + 0x68C, 0), (0x80057420, base + 0x690, 0),
                  (0x80057428, base + 0x680, 0x2C00)]
    else:
        check(p, 0x800572C4, {}, [], [], False)
        require(p.get(OBJECT + 0x78, 2) == kind and p.get(OBJECT + 0x8C, 2) == 0x140, "other")
        return
    check(p, 0x800572C4, {0x8002FE54: 0}, [(0x207, 0x8005E1FC, base)], stores, protected)
    require((p.get(OBJECT + 0x78, 2), p.get(OBJECT + 0x98), p.get(OBJECT + 0x74)) ==
            (new_kind, resource, 0x80330000), "kind and stream")
    for node in (PARENT, POOL) if slots else (PARENT,):
        require((p.get(node + 0x714), p.get(node + 0x718)) == (0x112200, 0xFFFFA000), "position")
    expected = 0xFFFF if protected else ((p.get(0x8009A644 + 4 * new_kind) | 1) & 0xFFFF)
    require(p.get(PARENT + 0x6BC, 2) == expected and
            p.get(OBJECT + 0x8C, 2) == (0x140 if protected else 0x40), "kind flags")


def clone_contact(rom, kind, hit, slots=1, protected=False, *, x=0, y=0, hp=100, action=0, index=2):
    p = world(rom, slots)
    target, actor, bounds = PARENT + 0x800, OBJECT + 0x200, OBJECT + 0x400
    p.put(SENTINEL, PARENT)
    p.put(PARENT, target)
    p.put(PARENT + 0x6D8, 0x204, 2)
    p.put(PARENT + 0x63C, OBJECT + 0x600)
    p.put(target + 0x6D8, index, 2)
    p.put(target + 0x6AA, action, 2)
    p.put(target + 0x654, hp, 2)
    p.put(target + 0x6E0, actor)
    p.put(actor + 0x78, kind, 2)
    p.put(actor + 0x2C, x & MASK)
    p.put(actor + 0x30, y & MASK)
    p.put(bounds + 4, 0x00090009)
    for obj in (OBJECT, actor):
        p.put(obj + 0x7C, bounds)
    base = POOL if slots else 0
    stubs = {0x80064FA4: 64, 0x80064C18: 0, 0x8002B05C: 0, 0x8002E078: 0}
    calls = []

    def observe(_, pc, *_args):
        calls.append((pc, p.reg(ARGS[0]), p.reg(ARGS[1])))

    for pc in (0x8002B05C, 0x8002E078, 0x80064C18):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)
    requests, stores, services = [], [], []
    if hit and kind == 12:
        services = [(0x80064C18, 0x145, 0)]
        requests = [(0x28, 0x8003FDD0, base)]
        stores = [(0x80059F8C, base + 0x680, 8), (0x80059F94, base + 0x688, MASK - 0x9FF),
                  (0x80059F98, base + 0x684, PARENT)]
    elif hit and kind != 29:
        services = [(0x8002B05C, OBJECT + 0x600, 0x8009F988), (0x8002E078, 0x800557E0, target)]
    check(p, 0x80059D6C, stubs, requests, stores, protected)
    require(calls == services, ("clone response", calls, services))
    expected = (actor, target) if hit and kind not in (12, 29) else (0, 0)
    require((p.get(STATE + 0x63C), p.get(STATE + 0x640)) == expected, "clone target")
    if not protected:
        require(p.reg(UC_MIPS_REG_V0) == (0x8000 if hit else 0x4000), "clone result")


def check_contacts(rom):
    for slots, protected in CASES:
        clone_contact(rom, 12, True, slots, protected)
    clone_contact(rom, 29, True)
    clone_contact(rom, 2, True, index=5)
    clone_contact(rom, 12, False, action=0x502)
    clone_contact(rom, 12, False, hp=0)
    clone_contact(rom, 12, False, index=6)
    for axis, edge, step in (("x", -13, -1), ("x", 12, 1), ("y", -9, -1), ("y", 18, 1)):
        clone_contact(rom, 12, True, **{axis: edge * 512})
        clone_contact(rom, 12, False, **{axis: edge * 512 + step})
    print("PASS: 16 Ice Clone contact fixtures, asymmetric inclusive bounds and responses")


def verify(rom):
    check_contacts(rom)
    for kind in range(30):
        if kind in (2, 5):
            for slots, protected in CASES:
                change_kind(rom, kind, slots, protected)
        else:
            change_kind(rom, kind)
    print("PASS: two kind changes and 28 negative controls, 34 fixtures")
    for choice in range(5):
        for slots, protected in CASES:
            for kind in range(21, 25):
                shot(rom, choice, kind, False, slots, protected)
            shot(rom, choice, 24, True, slots, protected)
    for slots, protected in CASES:
        for player in (False, True):
            reaction(rom, player, slots, protected)
            ice_clone(rom, int(player) * 16, slots, protected)
    print("PASS: 12 reaction and Ice Clone fixtures including delay-slot stores")
    print("PASS: five shot wrappers, four rows, conditional second request, 75 fixtures")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    verify(read_rom(parser.parse_args().rom))
