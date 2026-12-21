"""Run the stock Water geometry startup through its first wait."""
import argparse

from engine_contracts import CURRENT, FREE_CONTROLLER, PARENT, POOL, STACK, STRIDE, Probe
from layout import read_rom, require, rows


def check(rom, selector, capacity):
    p = Probe(rom)
    bank = next(row for row in rows("config/files.tsv") if row["id"] == "A1")
    p.cpu.mem_write(0x2ECE30, rom[int(bank["start"], 16):int(bank["end"], 16)])
    p.put(CURRENT, PARENT)
    p.put(PARENT + 0x6F4, 0x802F2C10)
    p.put(0x802C18F8, selector, 2)
    p.put(0x802F2E7C, 0)
    nodes = [POOL + i * STRIDE for i in range(capacity)]
    head = 0
    for node in reversed(nodes):
        p.put(node, head)
        head = node
    p.put(FREE_CONTROLLER, head)
    p.run(0x802F0A84, end=0x80028794)
    require(p.get(0x802F2E7C) == 2 and p.get(FREE_CONTROLLER) == 0, "wait state")
    for i in range(6):
        actual = p.get(STACK - 0x58 + 0x10 + 4 * i)
        require(actual == (nodes[i] if i < capacity else 0), "child slot")
    require(all(p.get(n + 8) == 0x8003A694 for n in nodes[:6]), "geometry entry")
    if capacity == 7:
        require(p.get(nodes[6] + 8) == 0x8003ABF8, "motion entry")
        require(p.get(nodes[6] + 0x6F4) == nodes[0 if selector < 4 else 2], "target")
        require(p.get(nodes[6] + 0x704) == 0x802F2E7C, "completion word")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    stock = read_rom(parser.parse_args().rom)
    for stage in (3, 4):
        for available in range(8):
            check(stock, stage, available)
    print("Water geometry startup passed 16 capacity and selector cases")
