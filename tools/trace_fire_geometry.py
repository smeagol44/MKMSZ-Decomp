"""Exercise the Fire startup bound and the four normal geometry trigger paths."""
from argparse import ArgumentParser
from collections import Counter
from struct import unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_S0

from engine_contracts import (
    ARGS, CONTROLLER_COUNT, CURRENT, FREE_CONTROLLER, PARENT, POOL, SENTINEL,
    STACK, STRIDE, Probe, phys,
)
from layout import read_rom, require
from trace_geometry_sound import payload

CLONE, DISPATCH, WAIT, EXIT = 0x8002830C, 0x80028610, 0x80028794, 0x80028564
SCENE, MESH, TEX = 0x80310000, 0x80320000, 0x80340000
PLATFORMS, AWARDS = 0x802EDCE0, 0x802EE210
GEOMETRY, HEIGHT, MOTION, CAMERA = 0x8003A694, 0x8003A990, 0x8003ABF8, 0x802F0F58
FLAGS = (0x802F18FC, 0x802F1920, 0x802F1904, 0x802F191C)


def tables(p, rom):
    """Install authenticated data in private memory, including the 3A parser outputs."""
    p.cpu.mem_write(0x2ECE30, payload(rom, "9D"))
    data = payload(rom, "3A")
    p.cpu.mem_write(phys(SCENE), data)
    magic, walls = unpack_from(">II", data)
    base = 8 + walls * 60
    floors = unpack_from(">I", data, base)[0]
    offset = base + 4 + floors * 184
    moving = unpack_from(">I", data, offset)[0]
    require((magic, walls, floors, moving) == (0x112233, 56, 36, 3), "stock movement records")
    p.put(0x802E729C, SCENE + 8)
    p.put(0x800C2568, SCENE + base + 4)
    p.put(0x80291C04, moving)
    p.put(0x80111FF0, SCENE + offset + 4)
    p.put(0x80111FF8, MESH)
    p.put(0x80291C10, 0x80200000)
    p.cpu.mem_write(0x200000, payload(rom, "87"))
    p.cpu.mem_write(0x370000, payload(rom, "3C"))
    p.cpu.mem_write(phys(TEX), payload(rom, "38"))
    p.run(0x80002DA8, args=(TEX,))


def startup(rom, prior, selector, first, hot, slots):
    """Use stock context switches, waits, exits, dispatch and controller allocation."""
    p = Probe(rom)
    p.run(0x80028280)
    # Leave out the disputed node at index 64. Also test a shorter list.
    p.put(POOL + (slots - 1) * STRIDE, 0)
    for _ in range(prior):
        p.run(CLONE, args=(2, EXIT))
    p.run(CLONE, args=(0x15, 0x80016080))
    p.put(0x8009A910, 5)
    p.put(0x802E72C8, int(selector != 0))
    p.put(0x802C18F8, selector, 2)
    p.put(0x80291C0C, 1, 1)  # skip the separate menu and its own clear
    p.put(0x8009AFF6, 1, 2)  # include the optional process
    tables(p, rom)
    # Model interrupts, display, file I/O, arena, sound, player bounds,
    # random choices, scene advances, transform and render dependencies.
    # No boot or real-time loading interval is modeled.
    stubs = dict.fromkeys((
        0x800008D4, 0x800008DC, 0x80017F78, 0x8001C4E8, 0x8001C6D0,
        0x80070BA8, 0x80070D88, 0x800710F0, 0x80071088, 0x8001B928,
        0x8001C8D0, 0x800663E0, 0x80066390, 0x80065D64, 0x8008EA30,
        0x8008E980, 0x8001C98C, 0x80065CE0, 0x80002DC8, 0x80066478,
        0x80066410, 0x8007FCBC, 0x8007FA70, 0x800649F8, 0x80002588,
        0x8000322C, 0x8001BF70, 0x80031494, 0x800314CC, 0x80064E90, 0x80064EC8,
        0x80080D40, 0x8003823C, 0x800382DC, 0x8001BDA0, 0x80064C18,
    ), 0)
    stubs.update({0x8001C2B4: 5, 0x8001C528: 0x140,
                  0x80015F80: 2, 0x80015FD8: 2, 0x80016008: 0x8000})
    resources = {0x38: TEX, 0x87: 0x80200000, 0x3C: 0x80370000}
    launches = []
    visits = []

    def watch(cpu, pc, *_):
        if pc == 0x80065CE0:
            stubs[0x8006643C] = resources.get(p.reg(ARGS[0]), 0x80380000)
        if pc == 0x8000D940:  # charge a live panel even if it would finish early
            p.reg(ARGS[0], 120)
            p.reg(UC_MIPS_REG_PC, WAIT)
        if hot and pc == 0x802EFB68:
            fighter = p.get(0x802E73DC)
            # Synthetic contact with all three jets and the first wall.
            # Force the eighth-hit burst even on the first comparison.
            p.reg(UC_MIPS_REG_S0, 7)
            p.put(fighter + 0x2C, 0)
            p.put(fighter + 0xD8, 0)
            p.put(0x801114F4, MESH + 0x12000)
            p.put(0x802F18C2, 7, 2)
            p.put(0x802F18C4, 1, 2)
            p.fill(0x802F18C6, 6, 0)
            p.fill(SCENE + 8 + 60 * p.get(0x802F10D0, 2), 8, 0)
        if pc == CLONE:
            node = p.get(FREE_CONTROLLER)
            require(node, "unexpected empty pool")
            launches.append((p.reg(ARGS[1]), node))
        if pc in (0x800108FC, 0x802ECE30, AWARDS, PLATFORMS):
            visits.append(pc)

    p.cpu.hook_add(UC_HOOK_CODE, watch)
    p.run(DISPATCH, stubs=stubs, count=50000)
    require(p.get(CONTROLLER_COUNT, 2) == 3, "loader, optional process and panel")
    # Each case fills all sixteen input slots. The first four cases cover
    # every table index. Index 43 is the Start handler at 80015088.
    # The short-pool case drains a full queue on every tick of the loader
    # wait. Rotate the partitions, then submit only Start on the last pass.
    passes = 64 if first == 43 else 1
    for turn in range(passes):
        p.put(0x800C11D4, 0x800C1330)
        base = first if passes == 1 else (turn % 4) * 16
        for i in range(16):
            key = 43 if turn == 63 else base + i
            p.put(0x800C1310 + 2 * i, key, 2)
        p.run(0x800130F8, end=DISPATCH)
        if turn + 1 < passes:
            p.run(DISPATCH, stubs=stubs, count=50000)
            require(p.get(CONTROLLER_COUNT, 2) == 3, "input processes retained")
    p.put(0x802ECD44, 64 - passes, 2)
    p.run(DISPATCH, end=0x802EDD74, stubs=stubs, count=300000)
    require(visits == [0x800108FC, 0x802ECE30, AWARDS, PLATFORMS], "dispatch order")
    counts = Counter(entry for entry, _ in launches)
    require(counts[0x8001BC98] == 1 and counts[0x80036964] == 3, "file-dependent launches")
    require(counts[0x8005EDF4] == 2 * hot and counts[0x800604CC] == hot and
            counts[0x8006085C] == 8 * hot, "effect subtrees")
    geometry = [node for entry, node in launches if entry == GEOMETRY]
    require(len(geometry) == 4, "geometry children")
    for node, floor in zip(geometry, (0xFFFF, 11, 24, 30)):
        require(p.get(p.get(node + 0x704), 2) == floor, "first floor")
    active = set()
    node = p.get(SENTINEL)
    while node:
        require(node not in active, "loop in active list")
        active.add(node)
        node = p.get(node)
    expected = 38 + 11 * hot
    require(len(active) == expected == p.get(CONTROLLER_COUNT, 2), "population")
    require(set(geometry) <= active, "geometry lifetimes")
    require(bool(p.get(FREE_CONTROLLER)) == (expected < slots), "free head")


def trigger(rom, index, spare):
    """Check startup slots and subsequent motion handoffs with and without spare slots."""
    p = Probe(rom)
    tables(p, rom)
    p.put(CURRENT, PARENT)
    single = index == 3
    p.put(PARENT + 0x6F4, 0x802F1768 if single else 0x802F1738)
    p.put(FLAGS[index], 1)
    size = 1 if single else 3
    p.put(FREE_CONTROLLER, POOL)
    for i in range(size + spare - 1):
        p.put(POOL + i * STRIDE, POOL + (i + 1) * STRIDE)
    p.put(POOL + (size + spare - 1) * STRIDE, 0)
    p.run(AWARDS if single else PLATFORMS, end=EXIT if single else WAIT,
          stubs={0x80064C18: 0, 0x80064EC8: 0})
    for i in range(size):
        require(p.get(STACK - 0x48 + 0x10 + i * 4) == POOL + i * STRIDE, "stack slot")
    require(p.get(FLAGS[index]) == 2, "busy even if motion clone fails")
    requested = (2, 2, 3, 1)[index]
    head = 0 if spare <= requested else POOL + (size + requested) * STRIDE
    require(p.get(FREE_CONTROLLER) == head, "launch count")
    if not spare:
        return
    child = POOL + size * STRIDE
    if not single:
        if index == 2:
            require(p.get(child + 8) == HEIGHT and p.get(child + 0x6F4) == POOL + STRIDE,
                    "restart second platform")
            child += STRIDE
            spare -= 1
            if not spare:
                return
        require(p.get(child + 8) == CAMERA and p.get(child + 0x6F4) == 30, "camera")
        floor = p.get(0x800C2568) + (11, 24, 30)[index] * 184
        for offset, delta in ((0, -0x6000), (4, -0xA000)):
            coordinate = (p.get(floor + offset) << 8) + (delta if index == 2 else 0)
            require(p.get(child + 0x6F8 + offset) == coordinate & 0xFFFFFFFF, "camera position")
        child += STRIDE
        if spare == 1:
            return
    require(p.get(child + 8) == (HEIGHT if index < 2 else MOTION), "motion")
    require(p.get(child + 0x700) == (5, 4, 1, 6)[index], "motion step")
    require(p.get(child + 0x6F4) == POOL + (index % 3) * STRIDE and
            p.get(child + 0x704) == FLAGS[index], "target and completion word")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    stock = read_rom(parser.parse_args().rom)
    for case in ((0, 0, 0, True, 64), (31, 1, 16, False, 64), (63, 2, 32, True, 64),
                 (63, 3, 48, True, 64), (48, 4, 43, True, 49)):
        startup(stock, *case)
    for switch in range(4):
        for remaining in range(4):
            trigger(stock, switch, remaining)
    print("Fire geometry passed five startup cases and sixteen trigger handoffs")
