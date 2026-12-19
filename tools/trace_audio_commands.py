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


def slot_cases(p):
    labels, stream = 0x80301000, 0x80302000
    p.put(0x800A818C, SLOTS)
    p.put(TRACK + 2, 1, 1)
    p.put(TRACK + 0x18, 2, 2)
    p.put(TRACK + 0x30, stream)
    p.put(TRACK + 0x38, labels)
    p.put(labels, 0x18)
    p.put(labels + 4, 0x54)
    total = 0
    for op, field, entry in ((20, 16, 0x80084D68), (21, 20, 0x80084E48), (24, 20, 0x800850CC)):
        require(p.get(0x800A80F0 + 4 * op) == entry, "slot dispatch")
        size = 3 if op == 24 else 5
        require(p.get(0x800A80A0 + op, 1) == size, "command length")
        p.put(SLOTS + 24 + field, DATA)
        for index in (0, 17, 255):
            for old in (0, 1, 2, 254, 255):
                for value in (0, 9, 255):
                    for label in ((0,) if op == 24 else (-32768, -1, 0, 1, 2, 256)):
                        p.put(TRACK + 0x34, COMMAND)
                        p.put(TRACK + 8, 0x4321)
                        p.put(TRACK, 0xA4, 1)
                        p.put(COMMAND, op << 16 | index << 8 | value, 3)
                        p.put(COMMAND + 3, label & 255, 1)
                        p.put(COMMAND + 4, (label >> 8) & 255, 1)
                        p.fill(DATA - 1, 258, 0x55)
                        p.put(DATA + index, old, 1)
                        _, reads, _ = p.run(entry, args=(TRACK,), watch=(labels, labels + 8))
                        jump = op != 24 and old != 0 and label in (0, 1)
                        expected = value if op == 24 or old == 255 else old
                        if op == 21 and 0 < old < 255:
                            expected -= 1
                        want = bytearray([0x55] * 258)
                        want[1 + index] = expected
                        require(p.cpu.mem_read(phys(DATA - 1), 258) == want, "slot and guards")
                        require(reads == (list(range(4*label, 4*label + 4)) if jump else []),
                                "label reads")
                        dest = stream + (0x18, 0x54)[label] if jump else COMMAND
                        require(p.get(TRACK + 0x34) == dest, "command destination")
                        require(p.get(TRACK + 8) == (0 if jump else 0x4321), "command delta")
                        require(p.get(TRACK, 1) == (0xA6 if jump else 0xA4), "command flags")
                        total += 1
        p.put(SLOTS + 24 + field, 0)
    return total


def key_cases(p):
    require(p.get(0x800A81A0 + 4 * 18) == 0x80087E94, "key dispatch")
    require(p.get(0x800A80A0 + 18, 1) == 2, "key command length")
    patch, elapsed = 0x80300800, 0x80300900
    p.put(0x800BCA7C, VOICES)
    p.put(0x800BCA88, elapsed)
    p.put(0x800BA460, 0x80303000)
    p.put(patch + 16, 10, 2)
    p.put(elapsed, 123)
    p.put(TRACK + 0x34, COMMAND)
    p.put(TRACK + 1, 4, 1)
    records = ((0, 4, 42), (192, 4, 42), (160, 3, 42),
               (160, 4, 42), (160, 4, 7), (160, 4, 42))
    total = 0
    for key in (7, 42, 255):
        p.put(COMMAND, 18 << 8 | key, 2)
        for count in (0, 4, len(records)):
            p.put(0x800BCA80, count)
            for release in (False, True):
                p.put(TRACK, 0xA4 | release, 1)
                for i, (flags, track, note) in enumerate(records):
                    addr = VOICES + 20*i
                    p.put(addr, flags << 24 | i << 8 | track)
                    p.put(addr + 4, note << 16)
                    p.put(addr + 8, patch)
                    p.put(addr + 16, 0)
                # Keep 8008789C real. Stub just its two synthesizer calls.
                p.run(0x80087E94, args=(TRACK,), stubs={0x80089B10: 0, 0x800899C0: 0})
                for i, (flags, track, note) in enumerate(records):
                    addr = VOICES + 20*i
                    match = i < count and flags == 160 and track == 4 and note == key
                    require(p.get(addr, 1) == (192 if release and match else flags), "release flags")
                    require(p.get(addr + 7, 1) == (match and not release), "key mark")
                    require(p.get(addr + 16) == (133 if release and match else 0), "release time")
                total += 1
    return total


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    probe = Probe(read_rom(parser.parse_args().rom))
    probe.put(TRACK + 0x34, COMMAND)
    print(reset_cases(probe), "reset cases and", voice_cases(probe), "voice cases passed")
    print(slot_cases(probe), "slot cases and", key_cases(probe), "key cases passed")
