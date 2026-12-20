"""Bounded stock transfer and phrase tests. No hardware, scheduler or OS execution."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_A0
from engine_contracts import Probe
from layout import read_rom, require


def chunks(rom):
    for length in (0, 1, 0x5FFF, 0x6000, 0x6001, 0xC000, 0xC001):
        p = Probe(rom)
        calls = []

        def submitted(cpu, addr, size, user):
            node = p.reg(UC_MIPS_REG_A0)
            calls.append((node, *(p.get(node + k) for k in (8, 12, 16, 20))))
            # Supply completion only for the last node. A wait on an
            # intermediate node would now exceed the instruction limit.
            if calls[-1][1] + calls[-1][3] == 0x10000 + length:
                p.put(node + 20, 0x8002)

        p.cpu.hook_add(UC_HOOK_CODE, submitted, begin=0x80001618, end=0x80001618)
        p.run(0x80001530, args=(0x10000, 0x80300000, length, 2), stubs={0x80001618: 0})
        expected = [(0x802E6E60 + 28*i, 0x10000 + n, 0x80300000 + n, min(length-n, 0x6000), 2)
                    for i, n in enumerate(range(0, max(length, 1), 0x6000))]
        require(calls == expected, (length, calls))


def queues(rom):
    active, first, second = 0x8009A590, 0x80300000, 0x80300020
    masks = {0x8008E920: 0x123, 0x8008EB50: 1}
    for flags in (0, 8, 16, 24):
        p = Probe(rom)
        p.put(active, 0x80310000)
        p.fill(0x800B755C, 16, 0)
        for node in (first, second):
            p.put(node + 20, flags | 0x8000)
            result, _, _ = p.run(0x80001618, args=(node,), stubs=masks)
            require(result == node and p.get(node + 20) == flags, "queue completion flag")
        head = 0x800B7564 if flags & 8 else 0x800B755C
        order = (second, first) if flags & 16 else (first, second)
        require((p.get(head), p.get(head + 4)) == order, "queue order")
        for node in (*order, 0):
            result, _, _ = p.run(0x800023D8, args=(head,), stubs=masks)
            require(result == node and (not node or p.get(node, 8) == 0), "unlink")


def phrases(rom):
    p = Probe(rom)
    table, slot, width = 0x80300000, 0x80310000, 0x80310004
    p.put(0x80112014, table)
    p.run(0x8007C8C0, count=40000)
    require(p.get(0x801114E8) == table, "dictionary location")
    for k in range(256):
        entry = table + k*8
        address = table + 4096*8 + k
        require((p.get(entry), p.get(entry+4), p.get(address, 1)) == (1, address, k), k)
    for bits in range(9, 13):
        for n in ((1 << bits)-3, (1 << bits)-2):
            p.put(slot, n)
            p.put(width, bits)
            p.run(0x8007C938, args=(0x80320000, 7, slot, width))
            require((p.get(table+n*8), p.get(table+n*8+4)) == (7, 0x80320000), "borrowed entry")
            require(p.get(slot) == n+1 and p.get(width) == min(12, bits + (n+1 == (1 << bits)-1)),
                    "early width change")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    chunks(rom)
    queues(rom)
    phrases(rom)
    print("7 split cases, 4 queue orders, 256 literals and 8 width boundaries passed")
