"""Bounded resident motion probes for Fire and Water, using local stock inputs."""
from argparse import ArgumentParser
from struct import unpack_from

from unicorn.mips_const import UC_MIPS_REG_SP

from engine_contracts import ARGS, CURRENT, FREE_CONTROLLER, OBJECT, PARENT, POOL, STACK, STRIDE, Probe, phys
from layout import read_rom, require, rows
from packages import decode


def payload(rom, file_id):
    bank = next(row for row in rows("config/files.tsv") if row["id"] == file_id)
    raw = rom[int(bank["start"], 16):int(bank["end"], 16)]
    return bytes(decode(raw)[0]) if bank["flag"] == "1" else raw


ENTRY, WAIT, EXIT = 0x8003A990, 0x80028794, 0x80028564
PAN, SEND, DATA = 0x800650EC, 0x80080D40, 0x802F1908
BASE, FLAG = 0x80320000, 0x80312000


def alternate(rom, capacity):
    # File 41 starts with a wall table followed by the floor count and data.
    data = payload(rom, "41")
    magic, walls = unpack_from(">II", data)
    first = 12 + 60 * walls
    require(magic == 0x112233 and first - 0xB8 == 8, "alternate geometry")
    p = Probe(rom)
    p.cpu.mem_write(phys(BASE), data)
    p.cpu.mem_write(0x2ECE30, payload(rom, "9D"))
    p.put(CURRENT, PARENT)
    p.put(PARENT + 0x6F4, 0x800A43EC)
    p.put(0x800C2564, 1)
    p.put(0x8009A910, 5)
    p.put(0x800C2568, BASE + first)
    p.put(0x802E73DC, OBJECT)
    p.fill(DATA, 20, 0x56)
    nodes = [POOL + i * STRIDE for i in range(capacity)]
    head = 0
    for node in reversed(nodes):
        p.put(node, head)
        head = node
    p.put(FREE_CONTROLLER, head)
    p.run(0x802EDCE0, end=WAIT)
    require(p.get(FREE_CONTROLLER) == 0, "remaining slots")
    if capacity < 2:
        require(all(p.get(n + 8) == 0x8003A694 for n in nodes), "unexpected launch")
        return
    child = nodes[1]
    require(p.get(child + 8) == ENTRY and p.get(child + 0x6F4) == POOL, "motion entry")
    require(p.get(p.get(POOL + 0x704), 2) == 0xFFFF, "alternate floor sentinel")
    require(p.get(child + 0x708) == 0x800A43E8, "inherited wall list")
    p.put(CURRENT, child)
    p.reg(UC_MIPS_REG_SP, STACK)
    p.run(ENTRY, end=PAN)
    require(p.reg(ARGS[0]) == p.get(BASE + 8), "sentinel address")

    p.reg(UC_MIPS_REG_SP, STACK)
    p.run(ENTRY, end=SEND, stubs={PAN: 57})
    require(p.reg(ARGS[0]) == 0x43E8 + 19 and p.reg(ARGS[1]) == DATA, "inherited slot")
    require(p.get(DATA) == 0x56565656 and p.get(DATA + 5, 1) == 57, "unexpected setup")


def move(rom, stage, height):
    p = Probe(rom)
    p.put(CURRENT, PARENT)
    p.put(PARENT + 0x6F4, POOL)
    p.put(PARENT + 0x6F8, 0)
    p.put(PARENT + 0x6FC, 0)
    p.put(PARENT + 0x700, 3)
    p.put(PARENT + 0x704, FLAG)
    p.put(PARENT + 0x708, 0)
    p.put(FLAG, 2)
    p.put(POOL + 0x6F8, height & 0xFFFFFFFF)
    p.put(POOL + 0x704, BASE)
    p.put(BASE, 11, 2)
    p.put(0x800C2568, BASE)
    p.put(BASE + 11 * 184, 640)
    p.put(0x802E73DC, OBJECT)
    p.put(0x8009A910, stage)
    p.fill(DATA, 20, 0x56)
    p.put(DATA, 11)
    end = WAIT if height else EXIT
    # Stop at wait/exit on Water with no sound calls modeled.
    stubs = {}
    if stage == 5:
        p.run(ENTRY, end=SEND, stubs={PAN: 57})
        require(p.reg(ARGS[0]) == 19 and p.reg(ARGS[1]) == DATA, "send arguments")
        expected = [117, 57] if height else [0, 0x56]
        require([p.get(DATA + i, 1) for i in (4, 5)] == expected, "message fields")
        stubs = {PAN: 57, SEND: 0}
        p.put(FLAG, 2)
    p.reg(UC_MIPS_REG_SP, STACK)
    _, _, writes = p.run(ENTRY, end=end, stubs=stubs, watch=(DATA, DATA + 20))
    require(writes == ([] if stage == 2 else [4, 5] if height else [4]), "write footprint")
    require(p.get(POOL + 0x6F8) == 0 and p.get(FLAG) == (2 if height else 0), "step")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    stock = read_rom(parser.parse_args().rom)
    for n in range(3):
        alternate(stock, n)
    for stage_id in (2, 5):
        for y in (-3, 0, 3):
            move(stock, stage_id, y)
    print("Fire alternate launch and first send, six Fire and Water motion cases passed")
