"""Exercise the stock seek routines on bounded synthetic sequence streams."""
import argparse

from unicorn import UC_HOOK_CODE

from engine_contracts import ARGS, Probe, phys
from layout import read_rom, require

STATE = 0x80300000
SLOT = 0x80300100
INDICES = 0x80300200
TRACK = 0x80300300
STREAM = 0x80300400
OUT = 0x80300500
LABELS = 0x80300600
LOCKS = {0x80083C3C: 0, 0x80083C7C: 0}
ADVANCE = 0x800821D0
SEEK = 0x80082404


def track(p, addr, start, delta):
    p.fill(addr, 80, 0)
    p.put(addr, 0xA0, 1)
    p.put(addr + 8, delta)
    p.put(addr + 0x30, start)
    p.put(addr + 0x34, start + 1)


def scan(p):
    # Deltas 2, 3, 129, 3, 7. Patch, two notes, no-op and end.
    p.cpu.mem_write(phys(STREAM), bytes([2, 7, 66, 1, 3, 17, 10, 20,
                                        0x81, 1, 18, 10, 3, 35, 7, 34]))
    total = 0
    seen = []
    targets = {p.get(0x800A80F0 + 4 * n): n for n in (7, 17, 18, 34, 35)}

    def record(cpu, pc, *_):
        if pc in targets:
            seen.append((targets[pc], p.reg(ARGS[0])))

    hook = p.cpu.hook_add(UC_HOOK_CODE, record)
    try:
        for entry in (ADVANCE, SEEK):
            base = 10 if entry == ADVANCE else 0
            for delta, next_event, cmd, out in (
                (0, 2, 1, 1 if entry == ADVANCE else 0),
                (2, 2, 1, 1 if entry == ADVANCE else 0),
                (3, 5, 5, 4), (5, 5, 5, 4), (6, 134, 10, 8),
                (134, 134, 10, 8), (135, 137, 13, 12),
                (137, 137, 13, 12), (138, 144, 15, 14),
                (144, 144, 15, 14), (145, 144, 15, 14),
            ):
                track(p, TRACK, STREAM, 2)
                p.put(TRACK + 0x20, 0x2ABCD)
                p.put(TRACK + 0x28, 8)
                seen.clear()
                result, _, _ = p.run(entry, args=(TRACK, base + delta, OUT))
                require(result == p.get(TRACK + 0x28) == base + min(delta, 144), "position")
                require(p.get(TRACK + 8) == max(next_event - delta, 0), "remaining delta")
                require(p.get(TRACK + 0x20) == 0, "fraction")
                require(p.get(TRACK + 0x34) == STREAM + cmd, "command")
                require(p.get(OUT) == STREAM + out, "output cursor")
                require(p.get(TRACK + 4, 2) == (66 if delta > 2 else 0), "patch")
                expected = [(n, TRACK) for n, at in ((7, 2), (35, 137)) if delta > at]
                require(seen == expected, "note suppression and dispatch")
                total += 1
    finally:
        p.cpu.hook_del(hook)
    # A taken command 32 branch reuses the local delta and clears bit 1.
    p.cpu.mem_write(phys(STREAM), bytes([2, 32, 0, 0, 34]))
    for entry in (ADVANCE, SEEK):
        track(p, TRACK, STREAM, 2)
        p.put(TRACK + 0x18, 1, 2)
        p.put(TRACK + 0x38, LABELS)
        p.put(LABELS, 4)
        result, _, _ = p.run(entry, args=(TRACK, 9, OUT))
        require(result == 4 and p.get(TRACK + 8) == 0, "branch delta")
        require(p.get(TRACK + 0x34) == STREAM + 4 and p.get(TRACK, 1) == 0xA0, "branch")
        require(p.get(OUT) == STREAM + (4 if entry == ADVANCE else 0), "branch cursor")
        total += 1
    return total


def handles(p):
    p.put(0x800BA54C, STATE)
    p.put(0x800A7F88, 1)
    p.put(0x800A8014, 1)
    p.put(STATE + 10, 4, 1)
    p.put(STATE + 0x18, SLOT)
    p.put(STATE + 0x1C, TRACK)
    p.put(SLOT, 0xC0, 1)
    p.put(SLOT + 4, 2, 1)
    p.put(SLOT + 12, INDICES)
    p.put(INDICES, 0x01FF0002)
    for i, length in enumerate((7, 11, 20)):
        start = STREAM + 4*i
        p.put(start, (length << 8) | 34, 2)
        track(p, TRACK + 80*i, start, length)
        p.put(TRACK + 80*i + 0x28, 19 + i)
    # Third track must be ignored after the count expires.
    cases = (
        (0x800828F0, 1, 0, 20, 19, 20),
        (0x80082090, 1, 0, 0, 0, 0),
        (0x80082638, 1, 4, 4, 4, 4),
        (0x80082638, 1, 5, 9, 7, 9),
        (0x80082798, 1, 3, 3, 3, 3),
        (0x80082798, 1, 19, 11, 7, 11),
        (0x80082638, 2, 1, 0, 7, 11),
        (0x80082798, 0, 3, 0, 7, 11),
    )
    for entry, handle, arg, result, one, two in cases:
        value, _, _ = p.run(entry, args=(handle, arg), stubs=LOCKS)
        require(value == result, "handle result")
        require([p.get(TRACK + 80*i + 0x28) for i in range(3)] == [one, two, 21],
                "selected tracks")
    return len(cases)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    probe = Probe(read_rom(parser.parse_args().rom))
    print(scan(probe), "track scans and", handles(probe), "handle cases passed")
