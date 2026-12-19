"""Private stock probes for sequence lists, validation wrappers and VLQ helpers."""
import argparse

from unicorn import UC_HOOK_CODE

from engine_contracts import ARGS, Probe, phys
from layout import read_rom, require


def vlq(p):
    out, result = 0x80302000, 0x80302100
    cases = {0, 0xFFFFFFFF, 0x12345678}
    for bit in range(32):
        cases.update((1 << bit, (1 << bit) - 1, (1 << bit) + 1))
    for value in sorted(cases):
        length = max(1, (value.bit_length() + 6) // 7)
        encoded = bytes((value >> (7*i) & 127) | (128 if i else 0)
                        for i in reversed(range(length)))
        p.fill(out - 1, 7, 0xAA)
        require(p.run(0x80084924, args=(value,))[0] == length, "VLQ length")
        require(p.run(0x800848B4, args=(out, value))[0] == out + length, "VLQ destination")
        require(p.cpu.mem_read(phys(out - 1), 7) == b"\xaa" + encoded + b"\xaa"*(6-length),
                "VLQ bytes and guards")
        require(p.run(0x80084860, args=(out, result))[0] == out + length
                and p.get(result) == value, "VLQ round trip")
    return len(cases)


def lists(p):
    state, table, entries = 0x80300000, 0x80300100, 0x80300200
    indices, buffer = 0x80301000, 0x80310000
    p.put(0x800BA54C, state)
    p.put(0x800BCE00, state)
    p.put(0x800BCE08, 4)
    p.put(0x800BCE0C, 1)
    p.put(0x800A8028, 16)
    p.put(state + 12, table)
    p.put(table + 32, entries)
    calls = []

    def observe(uc, pc, *_):
        if pc in (0x800880EC, 0x8007DDAC):
            calls.append((p.reg(ARGS[0]), p.reg(ARGS[1])))

    hook = p.cpu.hook_add(UC_HOOK_CODE, observe)
    try:
        for enabled in (0, 1):
            p.put(0x800BCE20, enabled)
            for ids in ((), (2,), (0, 1, 2, 3), (3, -2, 4, 1, 2), (0, 0, 3)):
                for i, n in enumerate((*ids, -1)):
                    p.put(indices + 2*i, n & 65535, 2)
                for i in range(4):
                    p.put(entries + 16*i, 1, 2)
                    p.put(entries + 16*i + 4, i*8)
                    p.put(entries + 16*i + 12, buffer if i % 2 == 0 else 0)
                unloaded = [n for n in ids if n in (1, 3) and enabled]
                size = sum(16 + i*8 for i in unloaded)
                require(p.run(0x80088970, args=(indices,))[0] == size, "list size")
                calls.clear()
                total = p.run(0x800889E8, args=(indices, buffer), stubs={0x800880EC: 24})[0]
                require(calls == [(n, buffer + i*24) for i, n in enumerate(unloaded)]
                        and total == len(unloaded)*24 and p.get(0x800BCE0C) == 1, "list load")
                require(p.run(0x80088A94, args=(indices,))[0] == bool(enabled and ids), "free list")
                for i in range(4):
                    kept = i % 2 == 0 and not (enabled and i in ids)
                    require(p.get(entries + 16*i + 12) == (buffer if kept else 0), "entry pointer")
                for count in (0, 4, 4):
                    got = p.run(0x80088C3C, args=(0, count))[0]
                    require(got == bool(enabled and count), "free range")
                require(p.get(entries + 12) == (0 if enabled else buffer), "range pointer")

        p.put(entries + 12, buffer)
        for entry in (0x800847E0, 0x80084828):
            for first in (0, 1, 4, 0xFFFFFFFF):
                calls.clear()
                p.run(entry, args=(first, 2, 3))
                ids = [first, 2] if first == 0 and entry == 0x80084828 else [first]
                require([i for i, _ in calls] == ids, "validation calls")
    finally:
        p.cpu.hook_del(hook)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    probe = Probe(read_rom(parser.parse_args().rom))
    lists(probe)
    print("10 list scenarios, 8 validation cases and", vlq(probe), "VLQ round trips passed")
