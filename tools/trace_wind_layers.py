"""Bounded Wind first-dispatch and scene-layer traces for the stock N64 ROM."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0

from engine_contracts import ARGS, CONTROLLER_COUNT, CURRENT, FREE_ACTOR, POOL, SENTINEL, Probe, STACK, phys
from layout import read_rom, require, rows

LAYERS, FIGHTER, STAGE = 0x80300000, 0x80310000, 0x80368000
ACTORS, STRIDE = 0x8010BD20, 0x118
EFFECT, ALLOC, WAIT = 0x80064010, 0x800245A4, 0x80028794
RANDOM, SOUND, PEEK, SUBMIT = 0x80015F80, 0x80064EC8, 0x8002018C, 0x8001EAE4
NODE = 0x803A0000


def fixture(rom, selector, state, fillers=0, later=None):
    p = Probe(rom)
    for ident, dest in [('80', LAYERS), ('87', FIGHTER), ('A2', 0x802ECE30)]:
        row, = [r for r in rows('config/files.tsv') if r['id'] == ident]
        require(row['flag'] == '0', 'bank format')
        p.cpu.mem_write(phys(dest), rom[int(row['start'], 16):int(row['end'], 16)])
    p.run(0x80028280, 0x800282F4)
    p.reg(UC_MIPS_REG_SP, STACK)
    p.run(0x8002830C, args=(0x15, 0x8000F004))
    p.put(CURRENT, POOL)
    for _ in range(fillers):
        p.run(0x8002830C, args=(0x15, 0x8000F004))
    p.put(0x8009A910, 1)
    p.put(0x802C18F8, selector, 2)
    p.put(0x802ECE18, state, 2)
    p.put(0x802E72C8, int(selector != 1))
    p.put(0x800EED78, 4, 2)
    p.put(0x80291C10, FIGHTER)
    p.put(0x80111EA8, LAYERS)
    p.put(0x80111FF8, STAGE)
    p.put(0x801114F4, STAGE + 0x16000)
    p.put(0x800C2568, STAGE + 0x17000)
    p.put(0x802C1790, STAGE + 0x18000)
    p.put(0x80112014, STAGE + 0x20000)
    allocations = []
    p.cpu.hook_add(UC_HOOK_CODE, lambda *args: allocations.append(p.get(FREE_ACTOR)),
                   begin=ALLOC, end=ALLOC)
    stubs = {0x8001C528: 0x90, 0x8001C2B4: 10, 0x8001C6D0: 0, 0x80000A48: 0,
             0x80065CE0: 0x1000, 0x8006643C: 0x803B0000, 0x80065D64: 0, 0x80080A88: 0}
    # Only the loading, display, sound and texture/palette services are stubbed.
    p.run(0x8000F53C, 0x80028564, stubs=stubs, count=50000)
    p.run(0x80028564, 0x8007CA9C)
    node = p.get(SENTINEL)
    stubs.update({0x8000322C: 0, 0x8001BF70: 0, 0x8001CA68: 0})
    observed = []
    # First dispatch only. Advance manually when the real entry reaches wait.
    while node and p.get(node + 8) != EFFECT:
        observed.append(p.get(node + 8))
        require(len(observed) <= 11, 'unexpected startup entries')
        p.put(CURRENT, node)
        p.reg(UC_MIPS_REG_SP, STACK)
        p.run(observed[-1], WAIT, stubs=stubs, count=25000)
        node = p.get(node)
    expected = [0x8001710C if state == 0x19 else 0x80017024]
    if selector != 9:
        expected += [0x80063C3C, 0x80071500]
    expected += [0x80061678, 0x80072800, 0x8004DBF0, 0x8005BFB0,
                 0x8006363C, 0x800385A0, 0x8003BAF0, 0x80064788]
    if later is not None:
        expected = expected[len(expected) - later:]
    require(node and observed == expected, 'first dispatch order')
    p.put(CURRENT, node)
    p.reg(UC_MIPS_REG_SP, STACK)
    p.run(EFFECT, 0x80064080)
    require(allocations == [ACTORS + i * STRIDE for i in range(4)], 'Wind allocation sequence')
    actor = allocations[-1]
    require(p.get(actor + 0x8C, 2) == 0x200 and p.get(actor + 0x98) == LAYERS, 'layer actor')
    require([p.get(0x800A16A0 + i * 4) for i in range(4)] == [1, 0, 4, 5], 'auxiliary indices')
    start = LAYERS + p.get(LAYERS) + 16
    require(all(not p.get(start + i * 24 + 3, 1) for i in range(6)), 'six live pieces')
    require(p.get(start + 6 * 24 + 3, 1) != 0, 'end marker')
    return p, len(expected)


def trace(p, roll, high):
    """Force valid generator results for one cycle and check the modified layer records."""
    slot = (0 if high else 1) if roll >= 6 else (2 if roll <= 2 else 3)
    duration = (60 if high else 41) if slot < 2 else (30 if high else 26)
    delay = 18 if high else 11
    draws = [(16, roll)]
    if slot < 2:
        draws.append((10, 10 if high else 1))
    draws.extend([(2, 2), (380, 100), (32, 8)])
    if slot < 2:
        draws.extend([(20, duration - 40), (16, 16), (15, 1), (16, 1), (15, 2)])
        draws.extend([(16, 1)] * (duration - 2))
    else:
        draws.extend([(8, delay - 10), (5, duration - 25)])
    it = iter(draws)
    waits, sounds, submissions = [], [], []
    base = LAYERS + p.get(LAYERS) + 16
    p.put(0x800BF304, 0x3B)
    p.fill(NODE, 0x58, 0xCC)
    for i in range(6):
        p.put(base + i * 24, 0x909192 + i, 3)
    color = 0x909192 + slot

    def intercept(cpu, pc, *_):
        if pc == RANDOM:
            pair = next(it, None)
            if pair is None:
                cpu.emu_stop()
                return
            n, v = pair
            require(p.reg(ARGS[0]) == n and 0 < v <= n, 'random range')
            p.reg(UC_MIPS_REG_V0, v)
        elif pc == WAIT:
            waits.append((p.reg(ARGS[0]), p.get(base + 24 * slot, 3)))
        elif pc == SOUND:
            require([p.reg(r) for r in ARGS[1:]] == [13, 0, 0x802F6990], 'sound arguments')
            sounds.append(p.reg(ARGS[0]))
        elif pc == PEEK:
            p.reg(UC_MIPS_REG_V0, NODE)
        elif pc == SUBMIT:
            submissions.append(p.reg(ARGS[0]))
        else:
            return
        p.reg(UC_MIPS_REG_PC, p.reg(UC_MIPS_REG_RA))

    p.cpu.hook_add(UC_HOOK_CODE, intercept)
    p.cpu.emu_start(0x80064080, 0x803FFFFC, count=25000)
    require(p.reg(UC_MIPS_REG_PC) == RANDOM, 'next cycle')
    expected = [(128, color)] + ([(delay, color)] if slot >= 2 else [])
    for i in range(1, duration + 1):
        value = 80 - i if slot < 2 else 255 - 8 * i
        expected.append((2, value * 0x010101))
    require(waits == expected, 'fade/timing')
    require(sounds == ([101, 100] if slot < 2 else [104] if slot == 2 else [99]), 'sound slots')
    require(submissions == ([0] if slot == 3 else []), 'quad count')
    if slot == 3:
        require(p.get(NODE + 0x48, 2) == 1 and p.get(NODE + 0x4E, 2) == 2, 'quad fields')
        require(p.get(NODE + 0x50) == 0x0C084000, 'quad mode')
        for i, (x, y) in enumerate([(-160, -120), (160, -120), (160, 120), (-160, 120)]):
            vertex = NODE + 8 + i * 16
            require(p.get(vertex, 2) == x % 65536 and p.get(vertex + 2, 2) == y % 65536, 'corner')
            require(p.get(vertex + 4, 2) == 0x3B and p.get(vertex + 12) == 0xFFFFFFFF, 'white')
    affected = {slot: (580, 40 if slot == 2 else 64)}
    if slot == 3:
        affected.update({1: (612, 96), 0: (580, 32), 4: (676, 64), 5: (652, 94)})
    elif slot == 2:
        affected.update({0: (548, 8)})
    for i in range(6):
        pos = base + i * 24
        if i in affected:
            require((p.get(pos + 4), p.get(pos + 8)) == affected[i], 'translated layer')
            require(p.get(pos, 3) == color, 'copy primary RGB')
        else:
            require(p.get(pos, 3) == 0x909192 + i, 'unrelated layer')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom')
    rom = read_rom(parser.parse_args().rom)
    for selector in range(1, 10):
        for state in (0, 0x19):
            p, count = fixture(rom, selector, state)
            if state == 0 and selector in (1, 9):
                # Keep only a suffix of the later insertions, including none.
                # The launcher's own controller has just been returned.
                spare = 64 - p.get(CONTROLLER_COUNT, 2)
                for later in range(count):
                    fixture(rom, selector, state, spare + count - later, later)
            trace(p, (1, 2, 3, 4, 5, 6, 16, 7, 10)[selector - 1], state != 0)
    print('Wind passed 18 setup and layer cycles plus 20 pressure cases')


if __name__ == '__main__':
    main()
