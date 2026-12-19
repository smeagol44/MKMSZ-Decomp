"""Check edit settings and demonstrate two synthetic capacity hazards in stock code."""
import argparse

from unicorn.mips_const import UC_MIPS_REG_SP

from engine_contracts import Probe, STACK, phys
from layout import read_rom, require

STATE = 0x80300000
SLOTS = 0x80300100
TRACKS = SLOTS + 26 * 24
INDICES = 0x80302000
BUFFER = 0x80303000
SETTINGS = 0x800A7FB0
CREATE = 0x80083694
LOCKS = {0x80083C3C: 0, 0x80083C7C: 0}


def setup(rom):
    p = Probe(rom)
    p.run(0x800012EC, 0x80001390, stubs={0x80088DB0: 0})
    p.reg(UC_MIPS_REG_SP, STACK)
    require((p.get(0x800A8014), p.get(0x800A8018), p.get(0x800A8028)) == (26, 40, 16),
            "slot, track and index counts")
    require([p.get(SETTINGS + 4*i) for i in range(4)] == [2, 8, 15, 1], "edit defaults")
    p.put(0x800A7F88, 1)
    p.put(0x800BA54C, STATE)
    p.put(STATE + 10, 16, 1)
    p.put(STATE + 0x18, SLOTS)
    p.put(STATE + 0x1C, TRACKS)
    p.put(SLOTS + 12, INDICES)
    p.fill(INDICES, 32, 0xFF)
    return p


def check(rom):
    # Probe the stock four-word writer, including its return delay slot.
    p = setup(rom)
    args = (3, 2, 1, 1)
    _, _, writes = p.run(0x80083670, args=args, watch=(SETTINGS - 4, SETTINGS + 20))
    require(writes == list(range(4, 20)), "four adjacent writes")
    require(tuple(p.get(SETTINGS + 4*i) for i in range(4)) == args, "settings order")
    # The rate conversion uses 64-bit instructions outside the MIPS32 harness.
    stubs = {**LOCKS, 0x80083CC4: 0}
    result, reads, _ = p.run(CREATE, args=(BUFFER, 32, 160), stubs=stubs,
                             watch=(SETTINGS, SETTINGS + 16))
    require(result == 1 and reads == list(range(16)), "settings consumer")
    require([p.get(TRACKS + i*80 + 3, 1) for i in range(4)] == [0, 0, 1, 2], "track kinds")
    require([p.get(TRACKS + i*80 + 0x30) for i in range(4)] ==
            [BUFFER + i*32 + 12 for i in range(4)], "three label words")
    require(p.run(0x80083650)[0] == BUFFER and p.run(0x80083660)[0] == 160, "getters")

    # Give the synthetic list a guard region to observe writes beyond index 15.
    p = setup(rom)
    _, _, touched = p.run(CREATE, args=(BUFFER, 32, 768), stubs=stubs, count=30000,
                          watch=(INDICES, INDICES + 32))
    require(touched == list(range(24)), "default edit indices")
    require(p.cpu.mem_read(phys(INDICES), 24) == bytes(range(24)), "index order")

    # With all 26 slot flags set, the next tested word lies in the first track.
    p = setup(rom)
    for i in range(26):
        p.put(SLOTS + 24*i, 0x80, 1)
    _, reads, _ = p.run(CREATE, 0x800837CC, args=(BUFFER, 32, 768), stubs=LOCKS,
                        watch=(TRACKS, TRACKS + 80))
    require(reads == [0, 1, 2, 3], "first out-of-array read")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    check(read_rom(parser.parse_args().rom))
    print("Edit fields verified. Synthetic setup reached 24 indices and the first track word.")
