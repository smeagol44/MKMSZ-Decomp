"""Check the resident opponent camera launch, lookup and update loop.

Run python3 tools/run_trace.py opponent_camera ROM. Synthetic controllers and
actor positions, no game boot or scheduler timing. All writes stay in Unicorn.
"""
import sys
from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_A0

from engine_contracts import CURRENT, SENTINEL, Probe
from layout import layout, read_rom, require
from workpkg import tail_references

CAMERA = 0x800167D8
WAIT = 0x80028794
RESTART = 0x8007CB84
HERO, RIVAL = 0x80310000, 0x80311000
SCALE = 0x802C1BB4
MASK = 0xFFFFFFFF
BOUNDS = {12: (600, 750), 11: (512, 800), 27: (512, 800), 29: (512, 800),
          13: (512, 600), 28: (512, 600), 19: (512, 600)}


def references(rom):
    for dest, sites in (
        (CAMERA, [0x8000B8F8, 0x8000B9CC, 0x8000BA24]),
        (0x8000B8A0, [0x80003708, 0x800039B4, 0x80028EB4]),
        (0x80071B20, [0x800635F4, 0x800658DC, 0x80071A84, 0x802ECF3C, 0x802ED858]),
    ):
        refs = tail_references(rom, 'global', dest, dest+4)
        require([int(row.split()[1], 16) for row in refs] == sites, refs)
    # Low-immediate store screen, including each CPU overlay. Does not
    # identify writes through computed aliases or packed file data.
    writers = []
    for region in layout()[0]:
        if region.role != 'cpu':
            continue
        for off in range(region.start, region.end, 4):
            w = int.from_bytes(rom[off:off+4], 'big')
            if w >> 26 in (40, 41, 42, 43, 44, 45, 46, 57, 61, 63):
                require(w & 0xFFFF not in range(0xB000, 0xB008), (region.name, off))
                if w & 0xFFFF == 0x5F50:
                    writers.append((region.name, region.vma + off - region.start))
    require(set(writers) == {('overlay_water', 0x802ED77C), ('overlay_wind', 0x802ED5B8),
                             ('overlay_earth', 0x802EFC00), ('overlay_fire', 0x802ED424)},
            writers)


def signed(x):
    return ((x + 2**31) & MASK) - 2**31


def run(rom, kind, slot, selector):
    p = Probe(rom)
    require((p.get(0x8009B000), p.get(0x8009B004), p.get(0x800A5F50, 2)) == (4, 5, 2),
            'unexpected camera shifts or slot count')
    p.run(0x80028280, 0x800282F4)  # normal pool links, stop before context save
    player = p.run(0x8002830C, args=(1, 0x80028EAC))[0]
    p.put(0x802C1AC0, player)
    p.put(player + 0x6E0, HERO)
    p.put(HERO + 0x78, 4, 2)
    p.put(0x8009A910, 9)
    p.put(0x802C18F8, selector, 2)
    if slot == 3:
        occupied = p.run(0x8002830C, args=(2, 0x80028EAC))[0]
    # The ordinary selector and constructor. Model the character package,
    # render setup and animation, and stop at each nonreturning restart.
    p.run(0x800719F0, args=(0, kind))
    enemy = p.get(SENTINEL)
    require(p.get(enemy + 8) == 0x80071B20 and p.get(enemy + 0x6D8, 2) == slot + 0x6F
            and p.get(enemy + 0x6E4) == 0, 'queued spawn')
    if slot == 3:
        p.run(0x80028408, args=(occupied,))  # exercise fallback to class 3
    p.put(CURRENT, enemy)
    p.put(RIVAL + 0x78, kind, 2)
    p.run(0x80071B20, RESTART, stubs={0x8002FCDC: RIVAL, 0x8002FE20: 0,
                                      0x80024650: 0, 0x80031724: 0, 0x80030484: 0})
    require(p.get(enemy + 8) == 0x800039AC and p.get(enemy + 0x6D8, 2) == slot
            and p.get(enemy + 0x6E0) == RIVAL, 'installed fighter')
    p.run(0x800039AC, RESTART, stubs={0x80064D78: 0, 0x80064FA4: 0, 0x80064C18: 0})
    camera = p.get(enemy)
    low, high = BOUNDS[kind]
    require(p.get(camera + 8) == CAMERA and p.get(camera + 0x6D8, 2) == 0x51
            and p.get(camera + 0x680) == low and p.get(camera + 0x684) == high,
            'camera contract')
    p.put(CURRENT, camera)
    chosen = p.run(0x80028510, args=(2, 0xFFFF))[0] or p.run(0x80028510, args=(3, 0xFFFF))[0]
    if kind == 29 and slot == 3:
        # The missing class 2 has been filled by a companion. It already
        # has the inherited actor before it has even run its first slice.
        require(chosen == p.get(camera) and p.get(chosen + 8) == 0x8004889C and
                p.get(chosen + 0x6E0) == RIVAL, 'companion priority')
    else:
        require(chosen == enemy, 'unexpected class priority')
    p.put(chosen + 0x654, 1, 2)
    points = [(500000, 0), (-500000, 0), (-500000, -499999),
              (500000, -500001), (300000, 300001), (0, -2**31)]
    scale, center, initial = low, 250000, True
    tick = 0

    def place():
        x, y = points[tick]
        p.put(HERO + 0x2C, x & MASK)
        p.put(RIVAL + 0x2C, y & MASK)

    def on_wait(cpu, pc, *_):
        nonlocal tick, scale, center, initial
        x, y = points[tick]
        half = signed(abs(signed(x-y))) >> 1
        target = max(low, min(high, half >> 7))
        if target < scale:
            initial = False
        shift = 4 if initial else 3
        scale += (1 if target > scale else -1) * (abs(target-scale) >> shift)
        mid = signed(min(x, y) + half)
        delta = signed(abs(mid-center)) >> shift
        center = signed(center + (delta if mid > center else -delta))
        radius = scale << (5 if initial else 7)
        center = max(x-radius, min(x+radius, center))
        if selector >= 8:
            center = max(-0x4C500, min(0x4C500, center))
        require(p.reg(UC_MIPS_REG_A0) == 1 and p.get(SCALE) == scale
                and p.get(0x80111E10) == p.get(0x80111E14) == center & MASK
                and p.get(0x80111E18) == p.get(0x8009FBE8, 2) == 1,
                (kind, slot, selector, tick, scale, center, p.get(SCALE), signed(p.get(0x80111E10))))
        tick += 1
        if tick == len(points):
            p.put(chosen + 0x654, 0, 2)
        else:
            place()

    place()
    p.cpu.hook_add(UC_HOOK_CODE, on_wait, begin=WAIT, end=WAIT)
    p.run(CAMERA, 0x80028564, stubs={WAIT: 0})
    require(tick == len(points) and p.get(SCALE) == low and
            p.get(0x80111E18) == p.get(0x8009FBE8, 2) == 0, 'camera teardown')


if __name__ == '__main__':
    original = read_rom(sys.argv[1])
    references(original)
    for actor in BOUNDS:
        for opponent in (2, 3):
            for region_selector in (7, 8):
                run(original, actor, opponent, region_selector)
    print('Opponent camera launch and teardown, 28 cases, 168 updates')
