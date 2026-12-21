"""Bounded N64 inventory dispatch and XP checks on synthetic state.

Use the stock menu's indirect call and slot removal branch. Stub the one sound
service. Timer checks stub process creation and waits. No input processing,
stage setup or scheduler is modeled.
"""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_PC,
                                UC_MIPS_REG_S0, UC_MIPS_REG_S5, UC_MIPS_REG_S6)

from engine_contracts import Probe, STACK
from layout import read_rom, require

LIVE, USE_TABLE, EMPTY = 0x800A600C, 0x800A6268, 0xFFFFFFFF
GATE, AWARDS = 0x800C2406, 0x802C0D54
PENDING, VISIBLE = 0x802ECCC6, 0x800A5FA0
SOUND, SOUND_ID = 0x8007EF30, 0x801AF414
PLAYER, ACTOR, ATTACHED = 0x80300000, 0x80301000, 0x80302000
XP, STAGE, CAPS = 0x8011200C, 0x8009A910, 0x800A63FC

# Expected entry addresses are scoped to the resident program. The three
# Wind key IDs use a different order from their pickup parameters.
KEYS = {
    14: (0x800721D4, 1), 15: (0x8007226C, 4), 16: (0x80072220, 2),
    17: (0x800720F0, 1), 18: (0x8007213C, 2), 19: (0x80072188, 4),
    20: (0x800722B8, 1), 21: (0x80072304, 2), 22: (0x80072350, 4),
}
CRYSTALS = {
    32: (0x8007239C, 0x9B800, 8),
    33: (0x80072400, 0x3B3800, 16),
    34: (0x80072464, 0x233400, 32),
}


def check_dispatch(rom):
    p = Probe(rom)
    p.put(0x802C1AC0, PLAYER)
    p.put(PLAYER + 0x6E0, ACTOR)
    p.put(PLAYER + 0x650, ATTACHED)
    p.put(0x802E73DC, ACTOR)
    p.put(SOUND_ID, 0x4A)
    p.reg(UC_MIPS_REG_S5, LIVE)
    p.reg(UC_MIPS_REG_S0, EMPTY)
    events = []

    def observe(cpu, pc, *_):
        if pc == SOUND:
            require(p.reg(UC_MIPS_REG_A0) == 0x4A, "unexpected sound argument")
            events.append((p.get(LIVE), p.get(AWARDS)))

    p.cpu.hook_add(UC_HOOK_CODE, observe, begin=SOUND, end=SOUND)

    def use(item, entry, consume, *, rest=(), gate=0, before=0, after=0, sounds=()):
        require(p.get(USE_TABLE + 4*item) == entry, ("item callback", item))
        p.put(STACK + 0x10, 0)  # physical slot
        p.put(STACK + 0x14, 0)  # visible row
        p.fill(LIVE, 40, 0xFF)
        p.put(LIVE, item)
        for i, other in enumerate(rest, 1):
            p.put(LIVE + 4*i, other)
        p.put(GATE, gate, 2)
        p.put(AWARDS, before)
        events.clear()
        p.run(0x800739CC, 0x80073A68, stubs={SOUND: 0})
        require(p.get(LIVE) == (EMPTY if consume else item), ("slot", item))
        require(p.get(AWARDS) == after, ("award flags", item))
        expected = [(EMPTY, after)] if consume else [(item, value) for value in sounds]
        require(events == expected, ("sound ordering", item, events))

    for item in (13, 26, 27, 28, 35):
        use(item, 0x80071F50, False)
    for item in (0, 1, 7, 8, 9, *range(36, 47)):
        use(item, 0x80071F58, True)
    for item, (entry, bit) in KEYS.items():
        for gate in range(8):
            expected = 0x80 | (gate & bit)
            use(item, entry, False, gate=gate, before=0x80, after=expected,
                sounds=(expected,) if gate & bit else ())
    for base, entry in ((23, 0x8007206C), (29, 0x80071FE8)):
        for item in range(base, base+3):
            # Even duplicates count. The comparison is for exactly three slots.
            for count in range(1, 5):
                for gate in (3, 7):
                    hit = gate == 7 and count == 3
                    use(item, entry, False, rest=(item,)*(count-1), gate=gate,
                        before=0x80, after=7 if hit else 0x80,
                        sounds=(7 if base == 29 else 0x80,) if hit else ())
    for item, (entry, left, bit) in CRYSTALS.items():
        for before in (0, 24, 56):
            for dx in (-1, 0, 0x19000, 0x19001):
                for dy in (0, 1):
                    p.put(ACTOR + 0x2C, left + dx)
                    p.put(ACTOR + 0x30, (dy - 0x151A00) & EMPTY)
                    hit = dy == 0 and 0 <= dx <= 0x19000 and (item != 34 or before == 24)
                    use(item, entry, hit, before=before, after=before | bit if hit else before)

    for item, entry, flag, mask in ((2, 0x800726D0, 2, 0x2000), (3, 0x80072584, 1, 0x1000),
                                   (6, 0x80072770, 4, 0x4000), (11, 0x800724DC, 8, 0)):
        p.put(PLAYER + 0x6BC, 1, 2)
        p.put(PENDING, 0x10, 2)
        p.put(VISIBLE, 0x20, 2)
        p.put(0x801AE47C, 2, 2)
        use(item, entry, item != 11, sounds=(0,))
        require(p.get(PLAYER + 0x6BC, 2) == 1 | mask and p.get(PENDING, 2) == 0x10 | flag
                and p.get(VISIBLE, 2) == 0x20 | flag, ("status", item))
        if item == 3:
            for actor in (ACTOR, ATTACHED):
                require(p.get(actor + 0x8C, 2) == 0x4000 and p.get(actor + 0x64) == 0x2000
                        and all(p.get(actor + offset, 2) == 32 for offset in (0xFC, 0xFE, 0x100)),
                        "eye appearance")
        if item == 11:
            require(p.get(0x801AE47C, 2) == 3, "strength counter")

    p.put(0x8010BCFC, 3)
    use(10, 0x80071FCC, True)
    require(p.get(0x8010BCFC) == 4, "life count")
    for item, entry in ((4, 0x80071F60), (5, 0x80071FAC), (12, 0x80071F94)):
        for start in (0, 82, 83, 84, 165, 166):
            p.put(PLAYER + 0x654, start, 2)
            p.put(PLAYER + 0x656, 12, 2)
            p.put(PLAYER + 0x658, 34, 2)
            use(item, entry, True)
            hp = min(start + 83, 166) if item == 4 else 166
            expected = (hp, 166, 166) if item == 5 else (hp, 12, 34)
            require(tuple(p.get(PLAYER + off, 2) for off in (0x654, 0x656, 0x658)) == expected,
                    ("recovery", item))


def check_effects(rom):
    p = Probe(rom)
    launch, wait, finish = 0x8002830C, 0x80028794, 0x80028564
    calls = []
    waits = []

    def observe(cpu, pc, *_):
        if pc == launch:
            calls.append((p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A1)))
        elif pc == wait:
            waits.append(p.reg(UC_MIPS_REG_A0))
            if len(waits) == 2:
                p.put(PLAYER + 0x654, 0, 2)

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    p.put(PENDING, 0x1F, 2)
    p.run(0x80073BD0, finish, stubs={launch: 0})
    entries = [0x80072644, 0x80072714, 0x800727B4, 0x80072540]
    require(calls == [(0x100, entry) for entry in entries] and p.get(PENDING, 2) == 0x10,
            "pending mask and launch order")
    for i, entry in enumerate(entries):
        p.put(0x802C1AC0, PLAYER)
        p.put(PLAYER + 0x6E0, ACTOR)
        p.put(PLAYER + 0x654, 1, 2)
        p.put(PLAYER + 0x6BC, 0xFFFF, 2)
        p.put(VISIBLE, 0x1F, 2)
        p.put(0x801AE47C, 1, 2)
        waits.clear()
        p.run(entry, finish, stubs={wait: 0}, count=200)
        require(waits == ([1200], [1, 1], [1800], [180])[i], "requested waits")
        require(p.get(VISIBLE, 2) == 0x1F ^ (1 << i), "icon cleared")
        mask = (0x1000, 0x2000, 0x4000, 0)[i]
        require(p.get(PLAYER + 0x6BC, 2) == 0xFFFF ^ mask, "controller bits cleared")
        require(p.get(0x801AE47C, 2) == int(i != 3), "strength cleared")


def check_slots(rom):
    p = Probe(rom)
    slot, row = PLAYER, PLAYER+4
    p.fill(LIVE, 40, 0xFF)
    for i, item in ((1, 7), (4, 8), (9, 7)):
        p.put(LIVE+4*i, item)
    p.put(slot, 1)
    p.put(row, 0)
    for entry, positions in ((0x80075370, (1, 2, 2)), (0x800753E0, (1, 0, 0))):
        for i, visible in enumerate(positions):
            code, _, _ = p.run(entry, args=(slot, row))
            require((p.get(slot), p.get(row)) == ((1, 4, 9)[visible], visible), "cursor")
            require(code == (0x4000 if i == 2 else 0x8000), "movement result")
    p.run(0x8007ACCC, args=(7,))
    require(all(p.get(LIVE+4*i) == (8 if i == 4 else EMPTY) for i in range(10)),
            "remove identical items without compaction")


def check_combination(rom):
    """Exercise the menu between its second selection and the sound call."""
    p = Probe(rom)
    p.reg(UC_MIPS_REG_S5, LIVE)
    p.reg(UC_MIPS_REG_S6, EMPTY)
    p.put(SOUND_ID, 1)
    p.put(0x800C2844, 2)
    # Synthetic pairs in two occupied slots with a gap. Only ID 4 has
    # special swapping behavior, even where the shift aliases another ID.
    accepted = {(1, 4): 12, (4, 1): 12, (4, 33): 12, (1, 36): 1}
    for first in range(47):
        for second in range(47):
            for i, j in ((0, 2), (2, 0)):
                p.reg(UC_MIPS_REG_S0, first)
                p.put(STACK + 0x10, i)
                p.put(STACK + 0x14, i // 2)
                p.put(STACK + 0x18, j)
                p.put(STACK + 0x1C, j // 2)
                slots = [EMPTY] * 10
                slots[i], slots[j] = first, second
                p.m.write(LIVE & 0x1FFFFFFF, slots)
                p.cpu.emu_start(0x800738C4, SOUND, count=100)
                result = accepted.get((first, second))
                if result is not None:
                    slots[0], slots[2] = result, EMPTY
                require(p.reg(UC_MIPS_REG_PC) == SOUND and p.reg(UC_MIPS_REG_S0) == EMPTY
                        and p.reg(UC_MIPS_REG_A0) == (1 if result is not None else 2)
                        and p.m.read(LIVE & 0x1FFFFFFF, 10) == tuple(slots),
                        ("combination", first, second, i))


def check_tiers(rom):
    p = Probe(rom)
    # Canonical Wiki XP-and-Progression thresholds, independent of C arithmetic.
    thresholds = (85, 258, 834, 1410, 2323, 3315, 4503, 5911, 7354)
    for stage in range(11):
        p.put(STAGE, stage)
        cap = p.get(CAPS + 2*stage, 2) if stage < 10 else 0x7FFF
        require(cap < 0x8000, "expected nonnegative stage cap")
        for threshold in thresholds:
            for xp in (threshold-1, threshold):
                p.put(XP, xp)
                tier, _, _ = p.run(0x80074FBC, args=(xp,))
                expected = min(xp, cap)
                require(p.get(XP) == expected and tier == sum(expected >= t for t in thresholds),
                        ("tier", stage, xp, tier))
    p.put(STAGE, 0)
    p.put(XP, 0)
    tier, _, _ = p.run(0x80074FBC, args=(85,))
    require(tier == 1 and p.get(XP) == 0, "argument differs from global XP")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    check_dispatch(rom)
    check_effects(rom)
    check_slots(rom)
    check_combination(rom)
    check_tiers(rom)
    print("All 47 item IDs, 4,418 pair trials, bounded menu effects and XP tier edges passed.")
