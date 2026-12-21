"""Exercise five stock status queries with synthetic state and guarded BSS."""
import argparse

from engine_contracts import Probe, phys
from layout import read_rom, require

STATE = 0x80300000
START = 0x800BA5A0
END = 0x800BA7A0
TRACKS = 0x80303000
# First byte rotations distinguish the three arrays and the two voice flags.
ARRAYS = ((0x18, 0x80301000, 24), (0x1C, TRACKS, 80), (0x20, 0x80307000, 20))
# Entry, count, array index, flag.
TABLES = (
    (0x80083EE0, 0x800A8014, 0, 0x80),
    (0x80084080, 0x800A8018, 1, 0x80),
    (0x80084268, 0x800A800C, 2, 0x80),
    (0x80084404, 0x800A800C, 2, 0x40),
)


def check(rom):
    p = Probe(rom)
    flags = []
    for index, (offset, array, stride) in enumerate(ARRAYS):
        p.put(STATE + offset, array)
        flags.append([((i + index) % 4) << 6 for i in range(128)])
        for i, value in enumerate(flags[index]):
            p.put(array + stride*i, value, 1)
    for i in range(128):
        p.put(TRACKS + 80*i + 13, 255 - i, 1)

    for state in (0, STATE):
        p.put(0x800BA54C, state)
        for j, (entry, count, index, mask) in enumerate(TABLES):
            target = START + 128*j
            for value in (0, 1, 2, 3, 4, 5, 126, 127, 128, 129, 0xFFFFFFFF):
                for _, addr, _, _ in TABLES:
                    p.put(addr, 17)
                p.put(count, value)
                # Compare complete contents. Hooking stores in the branch delay
                # slots here can raise a spurious CPU exception in Unicorn 2.1.4.
                expected = bytearray([0xA5]) * (END - START + 8)
                p.fill(START - 4, len(expected), 0xA5)
                result, _, _ = p.run(entry)
                require(result == target, "table address")
                if state:
                    n = min(value, 127)
                    digits = bytes(49 if v & mask else 48 for v in flags[index][:n])
                    offset = target - START + 4
                    expected[offset:offset + n + 1] = digits + b"\0"
                require(p.cpu.mem_read(phys(START - 4), len(expected)) == expected,
                        ("table contents and guards", hex(entry), value))
        for i in (0, 1, 65, 127):
            level, _, writes = p.run(0x8008421C, args=(i,), watch=(START, END))
            require(level == (255 - i if state else 0xFFFFFFFF) and not writes, "level")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    check(read_rom(parser.parse_args().rom))
    print("Verified 88 table and 8 level queries with and without state.")
