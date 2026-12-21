"""Exercise stock marker records and handle loops in isolated N64 memory."""
import argparse
from itertools import product

from engine_contracts import Probe, phys
from layout import read_rom, require

STATE, TABLE, TRACKS, INDICES = 0x80310000, 0x80310100, 0x80310300, 0x80310600
# Run the real nested critical sections, replacing only the CP0 leaves.
INTERRUPTS = {0x80088CC0: 1, 0x80088CE0: 0}


def markers(p):
    require(p.get(0x800A8024) == 0, "stock callback capacity")
    p.put(STATE + 0x10, TABLE)
    cases = 0
    for enabled, capacity, occupied, key, remove in product(
            (0, 1), (0, 1, 3, 0x103), range(8), (1, 255), (False, True)):
        p.put(0x800A7F88, enabled)
        p.put(0x800A8024, capacity)
        p.fill(TABLE - 1, 26, 0xAA)
        limit = capacity & 255
        count = 0
        for i in range(3):
            occupied_slot = (occupied >> i) & 1
            p.put(TABLE + i*8, occupied_slot, 1)
            p.put(TABLE + i*8 + 1, (1, 255, 1)[i], 1)
            if i < limit:
                count += occupied_slot
        p.put(STATE + 9, count, 1)
        expected = p.cpu.mem_read(phys(TABLE - 1), 26)
        if enabled:
            for i in range(limit):
                pos = 1 + i*8
                if remove and expected[pos] and expected[pos + 1] == key:
                    expected[pos] = 0
                    count -= 1
                    break
                if not remove and not expected[pos]:
                    expected[pos + 1:pos + 8] = bytes([key, 0, 0, 1, 2, 3, 4])
                    count += 1
                    break
        p.run(0x8007F8D0 if remove else 0x8007F7D0,
              args=(key, 0x01020304), stubs=INTERRUPTS)
        require(p.cpu.mem_read(phys(TABLE - 1), 26) == expected and
                p.get(STATE + 9, 1) == count, ("marker", enabled, capacity, occupied, key, remove))
        require(p.get(0x800A8048) == 0, "unbalanced exclusion")
        cases += 1

    # Registration can select the same inactive record twice. No invented activation.
    p.put(0x800A8024, 2)
    p.put(STATE + 9, 0, 1)
    p.fill(TABLE, 16, 0)
    for i in (1, 2, 3):
        p.run(0x8007F7D0, args=(i, i), stubs=INTERRUPTS)
    p.run(0x8007F8D0, args=(2,), stubs=INTERRUPTS)
    require(p.get(STATE + 9, 1) == 2 and p.get(TABLE, 8) == 0x0002000000000002
            and p.get(TABLE + 8, 8) == 0, "repeat registration")
    return cases + 1


def handles(p):
    p.put(0x800A8014, 1)
    p.put(STATE + 0x18, TABLE)
    p.put(STATE + 0x1C, TRACKS)
    p.put(TABLE + 12, INDICES)
    p.put(INDICES, 0xFF020001)
    p.put(STATE + 10, 4, 1)
    cases = 0
    for enabled, held, status, handle in product((0, 1), (0, 0x40), (0, 1, 2), (0, 1, 2)):
        p.put(0x800A7F88, enabled)
        p.put(TABLE, held, 1)
        p.put(TABLE + 1, status, 1)
        result = p.run(0x800818B8, args=(handle,))[0]
        want = status + 1 if enabled and held and status < 2 and handle == 1 else 0
        require(result == want, "status")
        cases += 1

    p.put(0x800A7F88, 1)
    for length, rate, first_factor in product((1, 2, 3), (0, 60, 0xFFFF), (0, 120)):
        p.put(TABLE, 0x40, 1)
        p.put(TABLE + 4, length, 1)
        order = [2, 0, 1]
        factors = [first_factor, 90, 45]
        for i, factor in zip(order, factors):
            p.fill(TRACKS + i*80, 80, 0x55)
            p.put(TRACKS + i*80 + 20, factor, 2)
        p.run(0x80081F38, args=(1, rate), stubs=INTERRUPTS)
        step = 0
        for j, i in enumerate(order):
            at = TRACKS + i*80
            if j < length and not step:
                signed = rate if rate < 0x8000 else rate - 0x10000
                product64 = (signed * 65536 * factors[j]) % (1 << 64)
                step = (product64 // 60 // 120) & 0xFFFFFFFF
            require(p.get(at + 22, 2) == (rate if j < length else 0x5555)
                    and p.get(at + 28) == (step if j < length else 0x55555555), "rate caching")
        require(p.get(0x800A8048) == 0, "unbalanced exclusion")
        cases += 1
    return cases


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    probe = Probe(read_rom(parser.parse_args().rom))
    probe.put(0x800BA54C, STATE)
    print(markers(probe), "marker cases and", handles(probe), "handle cases passed")
