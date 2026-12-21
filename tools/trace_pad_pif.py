"""Run the stock pad packet builders, result parser and VI buffer accessor."""
import argparse
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_S0

from engine_contracts import Probe, phys
from layout import layout, read_rom, require
from workpkg import tail_references

COUNT, COMMAND, PIF = 0x80111EB6, 0x802C0FE8, 0x800C1200
ACQUIRE, RELEASE, TRANSFER, RECEIVE = 0x80093354, 0x800933C0, 0x80093240, 0x8008F1A0
PORTS, PRESENT = 0x800C1150, 0x80111EA4


def channel_domain(rom, p):
    # Displacements around COUNT include aligned byte, halfword, word
    # and doubleword stores. This does not establish arbitrary alias safety.
    stores = []
    for region in layout()[0]:
        if region.role in ("cpu", "asm"):
            for i, (word,) in enumerate(struct.iter_unpack(">I", rom[region.start:region.end])):
                if word >> 26 in (40, 41, 42, 43, 44, 45, 46, 63) and 0x1EB0 <= word & 65535 <= 0x1EB7:
                    stores.append(region.vma + 4 * i)
    require(stores == [0x8008B550, 0x8008B798, 0x8008B7A8], "channel stores")
    require(not tail_references(rom, "global", COUNT, COUNT + 1), "materialized channel address")
    p.run(0x8008B548, 0x8008B554)
    require(p.get(COUNT, 1) == 4, "boot count")
    for n in range(256):
        p.run(0x8008B770, args=(n,), stubs={ACQUIRE: 0, RELEASE: 0})
        require(p.get(COUNT, 1) == min(n, 4) and p.get(COMMAND, 1) == 0xFE, ("channel clamp", n))


def packets(p):
    for count in range(5):
        p.put(COUNT, count, 1)
        for pc, command, data in ((0x8008B36C, 1, b"\xff\x01\x04\x01"),
                                  (0x8008B6B4, 0, b"\xff\x01\x03\x00")):
            p.fill(PIF, 64, 0x55)
            p.run(pc, args=(command,))
            expected = (data + b"\xff" * 4) * count + b"\xfe"
            require(p.cpu.mem_read(phys(PIF), 64) == expected.ljust(63, b"\0") + b"\1",
                    ("packet", count, command))
        # Each pair of high bits controls one port's response.
        for flags in range(4**count):
            p.fill(PORTS, 16, 0xAA)
            mask, expected = 0, bytearray(b"\xaa" * 16)
            for i in range(count):
                error = (flags >> (2 * i)) & 3
                p.put(PIF + 8 * i + 2, (error << 6) | 3, 1)
                p.put(PIF + 8 * i + 4, 0x341280FF + (i << 8))
                expected[4 * i + 3] = error << 2
                if not error:
                    mask |= 1 << i
                    expected[4 * i:4 * i + 3] = bytes((0x12, 0x34, 0x80 + i))
            p.run(0x8008B600, args=(PRESENT, PORTS))
            require(p.get(PRESENT, 1) == mask and p.cpu.mem_read(phys(PORTS), 16) == expected,
                    ("status", count, flags))


def read_start(p):
    events = []
    queue = 0x802E72A8

    def observe(cpu, pc, *_):
        if pc == TRANSFER:
            events.append((pc, p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A1),
                           bytes(cpu.mem_read(phys(PIF), 64))))
        elif pc == RECEIVE:
            events.append((pc, p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A1), p.reg(UC_MIPS_REG_A2)))
        elif pc in (ACQUIRE, RELEASE):
            events.append((pc, p.get(COMMAND, 1)))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    p.put(COUNT, 1, 1)
    packet = bytes.fromhex("ff010401 ffffffff fe").ljust(63, b"\0") + b"\1"
    empty = bytes.fromhex("000000ff") * 15 + bytes(4)
    for command in (0, 1, 0xFE):
        for result in (0, 0xFFFFFFFF):
            events.clear()
            p.put(COMMAND, command, 1)
            code = p.run(0x8008B220, args=(queue,),
                         stubs={ACQUIRE: 0, RELEASE: 0, TRANSFER: result, RECEIVE: 0})[0]
            expected = [(ACQUIRE, command)]
            if command != 1:
                expected.extend([(TRANSFER, 1, PIF, packet), (RECEIVE, queue, 0, 1)])
            expected.extend([(TRANSFER, 0, PIF, empty), (RELEASE, 1)])
            require(events == expected and code == result, ("read start", events))


def framebuffer(p):
    # Swap submission writes the pending record. The read must return the
    # current record, then its successor after the real VI pointer exchange.
    current, pending, lock, restore = 0x800A9320, 0x800A9324, 0x8008EAB0, 0x8008EAD0
    first, second = p.get(current), p.get(pending)
    restored = []

    def observe(cpu, pc, *_):
        if pc == restore:
            restored.append(p.reg(UC_MIPS_REG_A0))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    p.cpu.mem_map(0x04400000, 4096)
    p.put(first + 4, 0x80300000)
    p.run(0x8008ADE0, args=(0x80325800,), stubs={lock: 1, restore: 0})
    require(p.get(second + 4) == 0x80325800, "pending framebuffer")
    restored.clear()
    require(p.run(0x8008A850, stubs={lock: 1, restore: 0})[0] == 0x80300000, "current buffer")
    require(restored == [1], "restore enabled")
    p.reg(UC_MIPS_REG_S0, second)
    p.run(0x8008B0A4, 0x8008B100)
    require((p.get(current), p.get(pending)) == (second, first), "VI exchange")
    require(p.get(first + 4) == 0x80325800, "copy new current address back into pending")
    p.put(first + 4, 0x80300000)
    require(p.run(0x8008A850, stubs={lock: 0, restore: 0})[0] == 0x80325800, "swapped buffer")
    require(restored == [1, 0], "restore disabled")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    p = Probe(rom)
    channel_domain(rom, p)
    packets(p)
    read_start(p)
    framebuffer(Probe(rom))
    print("Channel count, 10 packets, 341 status masks, 6 reads and VI exchange passed")
