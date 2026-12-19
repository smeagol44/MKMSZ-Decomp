"""Invoke the stock driver commands using private synthetic slot and voice records."""
import argparse

from engine_contracts import Probe, phys
from layout import read_rom, require

TRACK = 0x80300000
COMMAND = 0x80300100
SLOTS = 0x80300200
DATA = 0x80300400
VOICES = 0x80300600


def reset_cases(p):
    p.put(0x800A818C, SLOTS)
    p.put(TRACK + 2, 1, 1)
    total = 0
    for command, width, field, entry in ((22, 0x800A801C, 16, 0x80084F34),
                                         (23, 0x800A8020, 20, 0x80085000)):
        require(p.get(0x800A80F0 + 4 * command) == entry, "reset dispatch")
        p.put(SLOTS + 24 + field, DATA)
        for length in (0, 1, 7, 255, 256, 259):
            p.put(width, length)
            for index in [255, *range(min(length, 255))]:
                p.fill(DATA - 1, 261, 0x55)
                p.put(COMMAND, command << 8 | index, 2)
                p.run(entry, args=(TRACK,))
                want = bytearray([0x55] * 261)
                if index == 255:
                    want[1:1 + length % 256] = bytes([255] * (length % 256))
                else:
                    want[index + 1] = 255
                require(p.cpu.mem_read(phys(DATA - 1), 261) == want, (command, length, index))
                total += 1
        p.put(SLOTS + 24 + field, 0)
    return total


def voice_cases(p):
    require(p.get(0x800A81A0 + 4 * 14) == 0x80087380, "voice dispatch")
    p.put(0x800BCA7C, VOICES)
    p.put(0x800BCA80, 5)
    p.put(TRACK + 1, 4, 1)
    total = 0
    for argument in (0, 1, 255):
        for remaining in (0, 1, 2):
            p.put(TRACK, 0xA4 | bool(argument), 1)
            p.put(TRACK + 17, remaining, 1)
            p.put(COMMAND, 14 << 8 | argument, 2)
            for i, (flags, track) in enumerate(((0, 4), (128, 3), (192, 4), (128, 4), (128, 4))):
                p.put(VOICES + 20*i, flags << 24 | track)
                p.put(VOICES + 20*i + 7, 1, 1)
            p.run(0x80087380, args=(TRACK,), stubs={0x8008789C: 0})
            require(p.get(TRACK, 1) == 0xA4 | (argument == 0), "track flag")
            marks = [p.get(VOICES + 20*i + 7, 1) for i in range(5)]
            cleared = remaining if not argument else 0
            require(marks == [1]*3 + [0]*cleared + [1]*(2-cleared), "voice marks")
            total += 1
    return total


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    probe = Probe(read_rom(parser.parse_args().rom))
    probe.put(TRACK + 0x34, COMMAND)
    print(reset_cases(probe), "reset cases and", voice_cases(probe), "voice cases passed")
