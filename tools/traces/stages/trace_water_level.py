"""Bounded USA Rev. 0 Water probes. Synthetic process, frame and event state."""
import argparse
from struct import unpack_from

from engine_contracts import (CURRENT, OBJECT, PARENT, Probe, QUEUE_COUNT, QUEUE_CURSOR,
                              QUEUE_FULL, QUEUE_PAYLOAD, STACK, STATE, phys)
from layout import read_rom, require, rows
from packages import decode

TRIGGERS = 0x80318000
REGIONS = 0x80320000
FLOORS = 0x80340000
BOXES = 0x80350000
PLAYER = 0x80360000
RESOURCES = 0x80370000


def geometry(rom):
    row = next(r for r in rows("config/files.tsv") if r["id"] == "74")
    data = rom[int(row["start"], 16):int(row["end"], 16)]
    if row["flag"] == "1":
        data = decode(data)[0]
    require(unpack_from(">I", data)[0] == 0x112233, "Water geometry")
    pos = 4
    tables = []
    for stride in (60, 184, 184, 60):
        count = unpack_from(">I", data, pos)[0]
        start = pos + 4
        pos = start + count * stride
        tables.append(data[start:pos])
    require(len(tables[3]) == 60 * 97, "unexpected Water trigger count")
    return tables


def stage(rom, tables):
    p = Probe(rom)
    # The bank includes the mode heights beyond the text range.
    bank = next(r for r in rows("config/files.tsv") if r["id"] == "A1")
    p.cpu.mem_write(phys(0x802ECE30), rom[int(bank["start"], 16):int(bank["end"], 16)])
    for pointer, table, data in ((0x802E729C, BOXES, tables[0]),
                                 (0x800C2568, FLOORS, tables[1]),
                                 (0x801114F4, TRIGGERS, tables[3])):
        p.put(pointer, table)
        p.cpu.mem_write(phys(table), bytes(data))
    p.put(0x80111FF8, REGIONS)
    p.put(CURRENT, PARENT)
    p.put(0x802E73DC, PLAYER)
    return p


def level(rom, tables, selector, area, index, mode, flags):
    p = stage(rom, tables)
    p.put(0x802C18F8, selector, 2)
    for i, value in enumerate((mode, area, index, STATE)):
        p.put(PARENT + 0x6F4 + 4*i, value)
    p.put(STATE, flags)
    p.put(QUEUE_COUNT, 0)
    p.put(QUEUE_FULL, 0)
    p.put(QUEUE_CURSOR, QUEUE_PAYLOAD)

    # Repeat the scanner's +16 adjustment. Place the synthetic player exactly
    # at the bottom edge, so the stock distance and rectangle tests qualify.
    water = TRIGGERS + 60*index
    y = p.get(water + 4) + 16
    p.put(water + 4, y)
    p.put(PLAYER + 0x2C, (p.get(water) << 8) & 0xFFFFFFFF)
    p.put(PLAYER + 0x30, y << 8)
    top = p.get(0x802F2C64 + 4*mode)
    require(top == (1152, 1152, 1136)[mode], "missing mode maximum")
    full = mode == (1 if selector in (4, 5) else 0) or (mode == 2 and selector == 3)
    frame = STACK - 0xB8
    p.fill(frame + 0x18, 20, 0xA5)
    p.put(frame + 0x5C, 0x1F)

    # Status 3 skips both sound constructors. Run the real tag-update queue,
    # but stub synchronization, the first wait and the platform visibility test.
    stubs = {0x80028794: 0, 0x8007EFA0: 3, 0x80064E90: 3,
             0x80083C3C: 0, 0x80083C7C: 0, 0x800353D0: 1}
    p.run(0x802EEB34, end=0x802EF740, stubs=stubs)
    step = 2 if mode == 2 else 4
    height = top if full else 32
    delta = {0: 0, 0x4000: step, 0x2000: -step}[flags]
    blocked = height + delta > top or height + delta < 32
    if not blocked:
        height += delta
    require(p.get(water + 16) == height and p.get(STATE) == (0 if blocked else flags),
            ("height transition", selector, mode, flags))
    require(p.get(frame + 0x5C) == (0x20 if full else 2), "incoming counter or reset")
    surface = y - height
    expected = 0xFFFE0C00 if not full and flags != 0x4000 else surface
    require(p.get(REGIONS + area*72 + 0x30) == expected,
            ("event region height", mode, selector, flags))
    if mode:
        require(p.get(FLOORS + 184*(34 + mode) + 4) == surface - 32, "platform height")
        require(p.get(BOXES + 60*(68 + mode) + 4) == surface + 136, "box height")
    if full or flags == 0x4000:
        require(p.get(QUEUE_COUNT) == 1 and p.get(QUEUE_PAYLOAD) == mode + 16, "tag")
        raw = bytes(p.cpu.mem_read(phys(QUEUE_PAYLOAD + 4), 20))
        require(raw == b"\xA5"*4 + b"\x7F" + b"\xA5"*15, "inherited sound payload")
    else:
        require(p.get(QUEUE_COUNT) == 0, "unexpected sound update")


def patrol(rom, tables, phase):
    p = stage(rom, tables)
    p.put(0x802E82B8, RESOURCES)
    p.put(PARENT + 0x6E0, OBJECT)
    for i, value in enumerate((0x4C, 0x100, 0x4D, 0x21)):
        p.put(PARENT + 0x6F4 + 4*i, value)
    # Put the player at the bottom edge of the animation gate.
    gate = TRIGGERS + 60*0x4D
    for off in (0, 4):
        p.put(PLAYER + 0x2C + off, (p.get(gate + off) << 8) & 0xFFFFFFFF)
    frame = STACK - 0x68
    p.put(frame + 0x1C, phase)
    # Model a successful palette and actor setup, waits and animation calls.
    # Execute the actual trigger tests. Stop on the advance call only if odd.
    stubs = {0x8001C528: 128, 0x800281A0: OBJECT, 0x80024650: 0, 0x800304C0: 0,
             0x80028794: 0, 0x80028510: 0, 0x80030484: 0}
    p.run(0x802F1314, end=0x802F19C8, stubs=stubs)
    require(p.get(frame + 0x1C) == phase, "incoming phase")
    if phase & 1:
        p.run(0x802F19C8, end=0x802F19E4)
        p.run(0x802F19E4, end=0x802F1534, stubs=stubs)
    else:
        p.run(0x802F19C8, end=0x802F1534, count=12)
    require(p.get(frame + 0x1C) == ((phase + 1) & 0xFFFFFFFF), "phase increment")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    tables = geometry(rom)
    starts = [unpack_from(">III", tables[3], i + 28)
              for i in range(0, len(tables[3]), 60)
              if unpack_from(">H", tables[3], i + 26)[0] == 0x8030]
    require(sorted(m for a, i, m in starts) == [0, 1, 2], "three level modes")
    for area, index, mode in starts:
        for selector in (2, 3, 4, 5):
            for flags in (0, 0x4000, 0x2000):
                level(rom, tables, selector, area, index, mode, flags)
    for phase in (0, 1, 0xFFFFFFFF):
        patrol(rom, tables, phase)
    print("Water passed 36 level, region and queue cases and three patrol phase cases")
