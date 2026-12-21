"""Run bounded display, draw-queue and angle contracts in the stock N64 code.

Use the private verified ROM and research dependencies. No OS event sources,
RSP, RDP, VI timing, audio synthesis or game loop are modeled here.
"""
import argparse
from math import pi, tan

from unicorn import UC_HOOK_CODE

from engine_contracts import ARGS, Probe
from layout import read_rom, require

MASK = 0xFFFFFFFF
LISTS, FRAMES, TASK = 0x802C1B38, 0x80111FE0, 0x8009A548
WRITING, PENDING, RUNNING = 0x80291C00, 0x8010BD0C, 0x800EEC24
RENDERING, SWAPPING, DISPLAYED = 0x802E7DAC, 0x802E7298, 0x802ECCC0
CURSOR, COUNT, HEADS = 0x802C1BB8, 0x802E8234, 0x802D0E40


def handoff(rom, slot, yielded):
    """Follow one submission through SP release, DP swap and a frame tick."""
    p = Probe(rom)
    calls = []
    other = 1 - slot
    command = 0x80291C20 + slot * 0x17800
    buffer = 0x80300000 + other * 0x25800
    # Model message sends, task starts, yield request and result, and VI.
    # The event loop is driven manually in this one specified order.
    stubs = {0x8008F320: 0, 0x800011F0: 0, 0x8008A7E0: 0, 0x8008A800: int(yielded),
             0x8008ADE0: 0, 0x8008A850: buffer}

    def observe(cpu, pc, *_):
        if pc in stubs:
            calls.append((pc, p.reg(ARGS[0]), p.reg(ARGS[1])))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    for address in (WRITING, PENDING, RUNNING, RENDERING, SWAPPING):
        p.put(address, MASK)
    p.put(DISPLAYED, slot)
    for i in (0, 1):
        p.put(LISTS + i * 20, 0x80291C20 + i * 0x17800)
        p.put(LISTS + i * 20 + 12, 0)
        p.put(FRAMES + i * 8, 0x80300000 + i * 0x25800)
        p.put(FRAMES + i * 8 + 4, int(i == other))
    require(p.run(0x800008E4)[0] == MASK, "no available list")
    available = LISTS + slot * 20 + 12
    p.put(available, 1)
    for _ in range(2):
        require(p.run(0x800008E4)[0] == 0, "select or reuse")
        require(p.get(WRITING) == slot and p.get(available) == 0, "claim list")
        require(p.get(0x802C18F0) == command, "command base")
        p.put(0x802C18F0, command + 72)
    p.run(0x800009AC, stubs=stubs)
    require(p.get(WRITING) == MASK and p.get(PENDING) == slot, "publish")
    require(calls == [(0x8008F320, 0x802C1970, 4)], "scheduler wake")
    p.run(0x80000F4C, stubs=stubs)
    require(p.get(PENDING) == MASK and p.get(RUNNING) == slot, "schedule")
    require(p.get(RENDERING) == other and not p.get(FRAMES + other * 8 + 4), "claim framebuffer")
    require(p.get(command) == 0xBC000406 and p.get(command + 4) == buffer & 0x1FFFFFFF,
            "patch physical address")
    require(p.get(TASK + 48) == command and p.get(TASK + 52) == 72, "task data and byte size")

    # Queue a synthetic non-null audio task during a graphics task.
    audio = 0x80360000
    p.put(0x8009A538, audio)
    p.run(0x80000F4C, stubs=stubs)
    require(calls[-1][0] == 0x8008A7E0, "yield requested")
    p.run(0x80000B6C, stubs=stubs)
    require(p.get(available) == int(not yielded), "release only if graphics completed")
    p.run(0x80000B6C, stubs=stubs)
    p.run(0x80000F4C, stubs=stubs)
    starts = [a0 for pc, a0, _ in calls if pc == 0x800011F0]
    require(starts == [TASK, audio] + ([TASK] if yielded else []), "task order")
    if yielded:
        p.run(0x80000B6C, stubs=stubs)
    require(p.get(available) == 1 and p.get(RUNNING) == MASK, "list released")
    require(not p.get(FRAMES + other * 8 + 4), "framebuffer still busy")

    p.put(0x8009A540, 0)  # bypass VI mode reconfiguration
    p.run(0x80000C5C, stubs=stubs)
    require(p.get(RENDERING) == MASK and p.get(SWAPPING) == other, "swap")
    require([a0 for pc, a0, _ in calls if pc == 0x8008ADE0] == [buffer], "VI address")
    p.put(0x8009A530, 0)  # disable audio production and frame callback
    p.put(0x800B43C0, 0)
    p.run(0x80000E24, stubs=stubs)
    require(p.get(DISPLAYED) == other and p.get(SWAPPING) == MASK, "display")
    require(p.get(FRAMES + slot * 8 + 4) == 1, "release old framebuffer")


def submit(rom, entry, match, full):
    p = Probe(rom)
    head = HEADS + 7 * 0x58
    first, second, new = 0x80300000, 0x80300058, 0x803000B0
    p.put(head, first)
    p.put(first, second)
    p.put(first + 0x4A, 8, 2)
    p.put(second + 0x4A, 9, 2)
    p.put(new + 0x4A, 9 if match else 10, 2)
    p.put(CURSOR, new)
    p.put(COUNT, 999 if full else 998)
    for peek in (0x8002018C, 0x80017E70):
        require(p.run(peek)[0] == new and p.get(CURSOR) == new, "peek only")
    p.run(entry, args=(0x407,))
    require(p.get(COUNT) == 999 and p.get(CURSOR) == new + (0 if full else 0x58), "queue cap")
    expected = [first, second]
    if not full:
        expected.insert(int(match and entry != 0x8001EBB8), new)
    for address in expected:
        require(p.get(head) == address, "submission order")
        head = address
    require(p.get(head) == 0, "bucket tail")


def brightness(rom):
    p = Probe(rom)
    node = 0x80300000
    for scale in (0, 64, 128, 255):
        p.fill(node, 0x58, 0x6D)
        p.put(0x800C1F80, scale, 2)
        expected = bytearray([0x6D] * 0x58)
        for v in range(4):
            for channel in range(3):
                offset = 0x14 + 16*v + channel
                value = 67*v + 18*channel
                p.put(node + offset, value, 1)
                expected[offset] = (value * scale // 128) & 0xFF
        p.run(0x8001D754, args=(node,))
        require(all(p.get(node + i, 1) == v for i, v in enumerate(expected)),
                "all RGB triples, alpha and surrounding node fields")


def playback(rom):
    p = Probe(rom)
    table, frames = 0x80300000, 0x80310000
    p.put(0x80111FF8, table)
    origin = (50, -90, 130)
    for i, value in enumerate(origin):
        p.put(table + 12 + 4*i, value & MASK)
    for index in range(4):
        for word in range(8):
            p.put(frames + index*32 + word*4, index*(word + 1))
    # Each pair includes a normal step and a wrap, in both directions.
    for forward, own, linked in ((True, 0x8003823C, 0x800382DC), (False, 0x800383E8, 0x80038488)):
        for entry, source in ((own, 0), (linked, 0), (linked, 1)):
            p.put(table + 0x3A, 2, 2)
            p.put(table + 0x3C, 0)
            p.put(table + source*0x48 + 0x3A, 4, 2)
            p.put(table + source*0x48 + 0x3C, frames)
            for start, end in (((1, 2), (3, 1)) if forward else ((2, 1), (1, 3))):
                p.put(table + 0x44, start)
                got = p.run(entry, args=(0, source))[0]
                require(got == p.get(table + 0x44) == end, "target frame index")
                output = [p.get(table + 0x18 + 4*i) for i in range(8)]
                expected = [end*(i + 1) for i in range(8)]
                if source:
                    expected[5:] = [(base + (end-1)*(i+6)) & MASK for i, base in enumerate(origin)]
                require(output == expected, "transform translation reference")


def angles(rom):
    p = Probe(rom)
    for fn, phase in ((0x800712E4, 0), (0x8007133C, 0), (0x800713E8, 1), (0x80071440, 1)):
        for i in range(5):
            expected = (0, 4096, 0, -4096)[(i + phase) % 4]
            require(p.run(fn, args=(i * 1024,))[0] == expected & MASK, "quarter turns")
    table = [p.get(0x800A4E30 + 4 * i) for i in range(1024)]
    require(all(abs(value - 4096 * tan(i * pi / 2048)) < 1 for i, value in enumerate(table)),
            "Q12 tangent thresholds")
    for value, angle in ((0, 0), (table[512]-1, 511), (table[512], 512),
                         (-table[512], -512), (table[-1], 1024), (-table[-1], 1024)):
        require(p.run(0x80071394, args=(value & MASK,), count=50000)[0] == angle & MASK,
                "strict upper bound or positive fallback")


def direction(rom):
    p = Probe(rom)
    for x, y, angle in ((0, 0, 0), (0, 2, 3072), (0, -2, 1024), (1, 0, 0),
                        (-2, 0, 2048), (1, 1, -512), (-1, 1, 2560), (-1, -1, 1536)):
        got = p.run(0x80003158, args=(x & MASK, y & MASK), count=50000)[0]
        require(got == angle & MASK, "direction of inverted Y")

    base = 0x80300000
    p.put(base, 13)
    p.put(base + 4, MASK - 8)
    for y in (0, 7, 0x7FFFFFFF, 0x80000000):
        for factor in (4096, -4096, 0x7FFFFFFF):
            p.put(base + 8, factor & MASK)
            got = p.run(0x80027E90, args=(base, base + 8, y))[0]
            product = ((y + 9) * factor) & MASK
            if product >= 1 << 31:
                product -= 1 << 32
            require(got == (13 + (product >> 12)) & MASK, "signed shift of low product")


def draw_copies(rom):
    # Predict three consecutive extents using independent, called bodies.
    # Only the local J in the insertion routine may need a new target.
    p = Probe(rom)
    dest = 0x80017E70
    jumps = 0
    for source, end in ((0x8002018C, 0x8002019C), (0x8001EAE4, 0x8001EBB8),
                        (0x80024508, 0x8002451C)):
        for pc in range(source, end, 4):
            word = p.get(pc)
            if word >> 26 == 2:
                target = (pc & 0xF0000000) | ((word & 0x3FFFFFF) << 2)
                require(source <= target < end, "nonlocal jump")
                word += (dest - source) // 4
                jumps += 1
            require(p.get(dest + pc - source) == word, "draw helper extent")
        dest += end - source
    require(jumps == 1 and dest == 0x80017F68, "draw block end")
    for selector in (0, 1, 0x7FF, 0x800, 0x7FFF, 0x8000, 0xFFFF, 0x12348000):
        for base in (0, 0x80001000, MASK):
            signed = ((selector & 0xFFFF) ^ 0x8000) - 0x8000
            for entry in (0x80017F54, 0x80024508):
                require(p.run(entry, args=(selector, base))[0] == (base + signed * 8 - 0x3FFC) & MASK,
                        "tile address")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for slot in (0, 1):
        for yielded in (False, True):
            handoff(rom, slot, yielded)
    for entry in (0x80017E80, 0x8001EAE4, 0x8001EBB8):
        for match in (False, True):
            for full in (False, True):
                submit(rom, entry, match, full)
    draw_copies(rom)
    brightness(rom)
    playback(rom)
    angles(rom)
    direction(rom)
    print("Synthetic display handoffs 4, draw submissions 12, brightness cases 4, scene steps 12, angle calls 26, "
          "thresholds 1024, direction cases 8, axis projections 12")


if __name__ == "__main__":
    main()
