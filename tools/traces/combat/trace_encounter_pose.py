"""Bounded stock turn and region tests. See docs/campaigns/omega/13/omega13-collision.md.

Use stock pose streams, controller dispatch, facing, movement and pose
decoding. Inject an actor pair and an initial horizontal running speed.
No stage boot, player AI, barriers, separation or hardware timing.
"""
from argparse import ArgumentParser
from struct import pack, unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2

from engine_contracts import CURRENT, Probe, phys
from layout import read_rom, require
from traces.stages.trace_fire_freeze import CLONE, DISPATCH, EXTRA, MASK, PLAYER, PLAYER_ACTOR, motion
from traces.audio.trace_geometry_sound import payload

BANK, POSES, ACTOR, HERO = 0x80330000, 0x80301000, 0x80304000, 0x80304400
FORWARD, REVERSE, TURN = 0x800672B0, 0x80067754, 0x8006A354
REGION, ENCOUNTER = 0x80066F94, 0x802C1900
# The 8006F588 route positions and plays sound 0x209 before turning.
SOUND = {0x80065200: 0, 0x80064C18: 0}
# Caller, file, stream pointer slot, pose slot, controller slot, selector,
# part count, frame limit, gap before next stream.
ROUTES = (
    (0x8006A594, "50", 0x802E829C, 0x8010BCA0, 0x800C11CC, 3, 15, 58, 0),
    (0x8006F588, "54", 0x802C1AB8, 0x802ECD70, 0x800C11DC, 3, 15, 35, 2),
    (0x802F059C, "2D", 0x802F2214, 0x801AE460, 0x802F2228, 10, 19, 33, 2),
)


def decoded(data, offset):
    """Independent sign-magnitude interpretation of a complete 18-byte record."""
    fields = int.from_bytes(data[offset:offset + 12], "big")
    values = []
    for i in range(9):
        field = (fields >> (86 - 10 * i)) & 1023
        values.append((field & 511) * (-16 if field & 512 else 16))
    return tuple(values), unpack_from("<hhh", data, offset + 12)


def check_frame(p, data, start, count, limit, frame):
    for part in range(count):
        base = POSES + 0x48 * part
        matrix = unpack_from(">9h", p.cpu.mem_read(phys(base + 0x18), 18))
        xyz = unpack_from(">iii", p.cpu.mem_read(phys(base + 0x2C), 12))
        expected = decoded(data, start + 8 + 18 * (part * limit + frame))
        require((matrix, xyz) == expected, ("decoded record", part, frame))
        require(p.get(base + 0x44) == (0xABABABAB if part else frame), "frame word")
        require(p.get(base + 0x2A, 2) == 0xABAB and p.get(base + 0x38, 2) == 0xABAB,
                "pose neighbors")


def turn(rom, route, initial, alternate=False):
    entry, file_id, bank_slot, pose_slot, owner_slot, selector, count, limit, gap = route
    p = Probe(rom, "overlay_bridge" if file_id == "2D" else "global")
    data = payload(rom, file_id)
    start, following = unpack_from("<II", data, 4 * selector)
    end = start + 8 + 18 * count * limit
    require(unpack_from("<II", data, start) == (count, limit)
            and following == end + gap and end + 18 <= len(data), ("stream extent", file_id))
    p.cpu.mem_write(phys(BANK), data)
    p.fill(POSES, count * 0x48, 0xAB)
    p.run(0x80028280)
    owner = p.run(CLONE, args=(0x15, entry))[0]
    require(owner, "initial controller")
    for address, value in ((bank_slot, BANK), (pose_slot, POSES), (owner_slot, owner),
                           (PLAYER_ACTOR, HERO), (ENCOUNTER, ACTOR), (owner + 0x6E0, ACTOR),
                           (ACTOR + 0x7C, POSES), (HERO + 0x2C, (initial << 8) & MASK)):
        p.put(address, value)
    if alternate:
        # Bit 0 selects the signed +E0 comparison, independent of X.
        p.put(owner + 0x6BC, 1, 2)
        p.put(HERO + 0xE0, MASK)
    if file_id == "2D":
        p.put(0x802F220C, 0, 1)
    if file_id == "50":
        p.put(0x8009A8D8, 1)
    # A horizontal velocity used by actor_start_run. No position or
    # facing write after setup. Advance the stock movement slice twice.
    p.run(0x8002B1EC, args=(HERO, 0x90000))
    steps = []

    def observe(cpu, pc, *_):
        steps.append(pc)

    for site in (TURN, FORWARD, REVERSE):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=site, end=site)
    turns_back = initial + 54 >= 0 and not alternate
    expected = (1, 1, limit, limit, limit - 1) if turns_back else (1, 1, 2, 2, 3)
    for tick, frame in enumerate(expected):
        p.put(EXTRA, 0, 2)
        _, reads, writes = p.run(DISPATCH, stubs=SOUND, count=300000,
                                  watch=(BANK + end, BANK + end + 18))
        require(not writes and reads == (list(range(18)) if tick == 2 and turns_back else []),
                ("past nominal stream", file_id, tick, reads, writes))
        require(p.get(owner + 0x6DA, 2) == 2 - (tick & 1)
                and p.get(owner + 0x6E4) == BANK + start, "wait and stream retention")
        check_frame(p, data, start, count, limit, frame)
        if tick < 2:
            motion(p, HERO)
    require(p.get(HERO + 0x2C) == (((initial + 54) << 8) & MASK), "horizontal motion")
    require(steps == [TURN, FORWARD] + [REVERSE if turns_back else FORWARD] * 2, "turn direction")
    return expected[2]


def check_projection(rom):
    # Use a nonzero index and a deliberately asymmetric pose. Stub only
    # the overlap result here. trace_contact_bounds checks its real edges.
    for entry, scope, slot, factor, can_force in (
        (0x80066EB0, "global", 0x8010BCA0, 0xE0, False),
        (0x8006C954, "global", 0x802ECD70, 0x70, True),
        (0x802F1664, "overlay_bridge", 0x801AE460, 0x80, True),
        (0x802ED478, "overlay_fortress", 0x8011152C, 0xC1, False),
    ):
        p = Probe(rom, scope)
        index, player = 0x80305000, 0x80306000
        saved = HERO if scope == "overlay_bridge" else ACTOR
        p.put(index, 2)
        p.put(slot, POSES)
        p.put(POSES + 2 * 0x48 + 0x2C, 81)
        p.put(POSES + 2 * 0x48 + 0x30, (-51) & MASK)
        p.put(PLAYER, player)
        p.put(ENCOUNTER, saved)
        p.put(0x802C19C8, ACTOR)
        p.put(ACTOR + 0x2C, 201 << 8)
        p.put(ACTOR + 0x30, 129 << 8)
        p.put(ACTOR + 0x88, factor, 2)
        calls = []

        def capture(cpu, pc, *_):
            calls.append((p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A1), p.reg(UC_MIPS_REG_A2),
                          p.get(ENCOUNTER)))

        p.cpu.hook_add(UC_HOOK_CODE, capture, begin=REGION, end=REGION)
        for facing in (0, 16):
            p.put(ACTOR + 0x8C, facing, 2)
            dx, dy = 81 * factor // 256, -51 * factor // 256
            point = (index, 201 + (dx if facing else -dx), 129 + dy, ACTOR)
            for action, force in ((0, 0), (0x503, 0), (0x503, 1)):
                calls.clear()
                p.put(player + 0x6AA, action, 2)
                result = p.run(entry, args=(index, force), stubs={REGION: 0x8000})[0]
                skip = action == 0x503 and scope != "overlay_fortress" and not (can_force and force)
                require(result == (0x4000 if skip else 0x8000) and calls == ([] if skip else [point])
                        and p.get(ENCOUNTER) == saved, ("region projection", hex(entry), calls))


def check_strike(rom):
    """An encounter callback publishes the links even without overlap."""
    for entry, slot, owner in ((0x80066A84, 0x8010BCA0, 0x800C11CC),
                               (0x8006C370, 0x802ECD70, 0x800C11DC),
                               (0x802F1B00, 0x801AE460, 0x802F2228)):
        bridge = entry == 0x802F1B00
        p = Probe(rom, "overlay_bridge" if bridge else "global")
        player, boss, other, rect = 0x80305000, 0x80306000, 0x80307000, 0x80308000
        saved = HERO if bridge else ACTOR
        for address, value in ((slot, POSES), (owner, boss), (PLAYER, player), (PLAYER_ACTOR, HERO),
                               (CURRENT, other), (ENCOUNTER, saved), (0x802C19C8, ACTOR)):
            p.put(address, value)
        p.cpu.mem_write(phys(rect), pack(">hhhh", 50, 0, 100, 200))
        # Leave encounter health at zero for the sound-only hit.
        for x, expected in ((1000, 0x4000), (0, 0x8000)):
            p.put(player + 0x63C, 0)
            p.put(player + 0x640, 0)
            p.put(ACTOR + 0x2C, x << 8)
            result = p.run(entry, args=(rect,), stubs={**SOUND, 0x80064D78: 0, 0x80016008: 0x4000})[0]
            require(result == expected and p.get(ENCOUNTER) == saved, ("strike", hex(entry), x))
            require(p.get(player + 0x63C) == HERO and p.get(player + 0x640) == other,
                    "links published before geometry result")


def check_swap(rom):
    p = Probe(rom)
    for slot, value in ((0x802ECD70, POSES), (0x80112014, 0x80306000),
                        (0x802C1A00, 0x80307000), (0x802E82A0, 0x80308000)):
        p.put(slot, value)
    arrays = [(POSES, 0x48), (0x80307000, 4), (0x80308000, 4)]
    for addr, stride in arrays:
        for i in range(32):
            p.fill(addr + i * stride, stride, i)
    for swapped in (True, False):
        p.run(0x8006FFC8)
        for addr, stride in arrays:
            for i in range(32):
                expected = {9: 31, 31: 9}.get(i, i) if swapped else i
                require(p.cpu.mem_read(phys(addr + i * stride), stride) == bytes([expected]) * stride,
                        ("Bridge swap", hex(addr), i))


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for route in ROUTES:
        frames = [turn(rom, route, initial) for initial in (-55, -54, -53)]
        require(turn(rom, route, -53, alternate=True) == 2, "alternate comparison")
        print(f"PASS: file {route[1]} selector {route[5]}, resumed frames {frames}, "
              f"wrap reads {18 - route[-1]} bytes in the next stream")
    check_projection(rom)
    check_strike(rom)
    check_swap(rom)
    print("PASS: four region projections, both facings, 0x503 gates, strike links and Bridge swaps")


if __name__ == "__main__":
    main()
