"""Stock Water selector-six startup checks with synthetic processes, no interrupts."""
import argparse
from struct import unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_V1

from census import census
from engine_contracts import (CONTROLLER_COUNT, CURRENT, FREE_CONTROLLER, PARENT,
                              POOL, Probe, RETURN, SENTINEL, STRIDE)
from layout import layout, read_rom, require, rows
from packages import decode

NODES = {POOL + STRIDE*i for i in range(65)}
RESTORE = 0x8007CA9C


def chain(p, head):
    result = []
    while head:
        require(head in NODES and head not in result, "invalid link")
        result.append(head)
        head = p.get(head)
    return result


def partition(p, expected):
    active = chain(p, p.get(SENTINEL))
    free = chain(p, p.get(FREE_CONTROLLER))
    require(len(active) == expected == p.get(CONTROLLER_COUNT, 2), "unexpected live count")
    require(len(active) + len(free) == len(NODES) and set(active + free) == NODES, "lost node")
    return active


def clone(p, parent, kind, entry):
    p.put(CURRENT, parent)
    child = p.run(0x8002830C, args=(kind, entry))[0]
    require(child and p.get(parent) == child and p.get(child + 8) == entry, "clone")
    return child


def callbacks(p, mode):
    # Use the real table, activation gates open. Each callback runs first
    # after insertion at the sentinel. Stop at the context restore in exit.
    p.put(0x802ECE18, mode, 2)
    p.put(0x802ECE2C, 0, 2)
    p.put(0x802C100A, 1, 2)
    p.put(0x801AF410, 1, 2)
    p.put(0x800C255A, 0, 2)
    before = (p.get(SENTINEL), p.get(FREE_CONTROLLER), p.get(CONTROLLER_COUNT, 2))
    entries = set()
    observed = set()
    for i in range(64):
        entry = p.get(0x8009A9D8 + i*8)
        if not entry:
            continue
        entries.add(entry)
        child = clone(p, SENTINEL, p.get(0x8009A9D4 + i*8, 2), entry)
        p.put(CURRENT, child)
        hook = p.cpu.hook_add(UC_HOOK_CODE, lambda cpu, pc, *_: observed.add(pc))
        try:
            p.run(entry, end=RESTORE, count=512)
        finally:
            p.cpu.hook_del(hook)
        require(before == (p.get(SENTINEL), p.get(FREE_CONTROLLER), p.get(CONTROLLER_COUNT, 2)),
                ("unrecycled callback", i))
        require(p.get(0x802ECE18, 2) == mode and p.get(0x802ECE2C, 2) == 0, "mode change")
    require(len(entries) == 43 and not observed.intersection((0x8002830C, 0x80028794, 0x80015864)),
            "unexpected input dispatch")


def handler_paths(rom):
    # A late Start release can restore mode two. Include the full input
    # dispatch tables, not just the mode checks exercised above.
    p = Probe(rom)
    heads = set()
    for table in (0x800A09C4, 0x800A0CC4):
        for i in range(12):
            row = p.get(table + 4*i)
            heads.update(p.get(row + 4*j) for j in range(30))
    heads.discard(0)
    require(len(heads) == 8, "history callbacks")
    # 8004A148 tests the third word of a trigger record. Entry pointers
    # from the fourth word can be installed on a fighter but are not called.
    for address in (0x800B0F0C, 0x800B0F68, 0x800B0F98, 0x800B1028):
        while p.get(address, 2):
            heads.add(p.get(address + 8))
            address += 44
    require(len(heads) == 15, "trigger predicates")
    heads.update(p.get(0x800A6268 + 4*i) for i in range(47))
    require(len(heads) == 39, "item handlers")
    census(rom)
    graph = {}
    for row in rows("build/flow.tsv"):
        if row["scope"] == "global":
            graph.setdefault(int(row["entry"], 16), []).append(row)
    visited = set()
    indirect = set()
    while heads:
        entry = heads.pop()
        if entry in visited or entry == 0x80028564:
            continue
        visited.add(entry)
        require(entry in graph, ("unknown callback path", hex(entry)))
        require(not 0x80028280 <= entry < 0x800288D8 or entry == 0x80028510,
                ("unexpected controller operation", hex(entry)))
        for row in graph[entry]:
            kind = row["kind"]
            if kind in ("call", "tail_candidate", "trampoline", "cross_branch"):
                heads.add(int(row["target"], 16))
            elif kind == "jalr":
                indirect.add(row["site"])
            else:
                require(kind in ("return", "case", "branch", "jump", "trap"), row)
    require(indirect == {"8004A148"}, indirect)


def nested(rom):
    p = Probe(rom)
    p.run(0x80028280, end=0x800282F4)
    parent = clone(p, SENTINEL, 0x15, RETURN)
    menu = clone(p, parent, 0x100, 0x80073588)
    p.put(CURRENT, menu)
    p.run(0x80028870)
    p.put(0x802ECE18, 0x16, 2)
    p.put(0x802ECE2C, 1, 2)
    # Force the release callback into the isolated list. Stub audio resume.
    release = clone(p, SENTINEL, 0x15, 0x80015428)
    p.put(CURRENT, release)
    p.run(0x80015428, end=RESTORE, stubs={0x800807D4: 0})
    require(p.get(0x802ECE18, 2) == 2 and not p.get(0x802ECE2C, 2), "late release")
    # Simulate a nested launch and restoration using both stock helpers.
    inner = clone(p, SENTINEL, 0x100, 0x80073588)
    p.put(CURRENT, inner)
    p.run(0x80028870)
    p.run(0x800288A8)
    p.run(0x80028564, end=RESTORE)
    require(p.get(SENTINEL) == menu, "inner rejoin")
    p.put(CURRENT, menu)
    p.run(0x800288A8)
    require(not p.get(SENTINEL), "outer rejoin has no root")


def setup(rom, position):
    p = Probe(rom, "overlay_water")
    p.run(0x80028280, end=0x800282F4)
    # Fill the initialized chain, then apply the 800160AC sweep with the
    # dispatching process in three distinct positions, including both ends.
    for _ in NODES:
        clone(p, SENTINEL, 0x15, RETURN)
    owner = partition(p, len(NODES))[position]
    p.put(CURRENT, owner)
    p.run(0x80028488, args=(0, 0))
    require(partition(p, 1) == [owner], "mask sweep")
    # Exercise both isolation contexts with an existing successor.
    clone(p, owner, 0x15, RETURN)
    before = partition(p, 2)
    p.run(0x80028870)
    for mode in (1, 0x16):
        callbacks(p, mode)
    p.put(CURRENT, owner)
    p.run(0x800288A8)
    require(partition(p, 2) == before, "rejoin")

    # Construct a conservative occupancy, keeping two optional helpers
    # alongside the loader, loading panel, player and HUD.
    for mode in (6, 0x1A):
        callbacks(p, mode)
    loader = clone(p, owner, 0x15, 0x8000F7D0)
    clone(p, loader, 0x15, 0x8000D940)
    clone(p, loader, 1, RETURN)
    clone(p, loader, 0x15, 0x8005BFB0)
    partition(p, 6)
    # Also restrict one case to nine reachable nodes. No gameplay
    # explanation for 56 detached records is needed or implied.
    if position == 32:
        free = chain(p, p.get(FREE_CONTROLLER))
        p.put(free[2], 0)
    p.run(0x802ECF24, end=0x802ECF90)
    child = p.get(0x801AE548)
    require(p.get(loader) == child and p.get(child + 8) == 0x80071B20, "spawn entry")
    require(p.get(child + 0x6D8, 2) == 0x71 and p.get(child + 0x6D0, 2) == 1, "setup store")
    require(p.get(child + 0x6E0) == 0x21 and p.get(child + 0x6FC) == 11, "spawn arguments")
    if position == 32:
        require(len(chain(p, p.get(FREE_CONTROLLER))) == 2, "remaining two")
    else:
        partition(p, 7)


def waits(rom):
    p = Probe(rom)
    p.put(SENTINEL, PARENT)
    for extra in (0, 1, 63, 0x7FFF, 0x8000, 0x8001):
        p.put(0x802ECD44, extra, 2)
        for initial in (1, 64):
            p.reg(UC_MIPS_REG_V1, SENTINEL)
            p.put(PARENT + 0x6DA, initial, 2)
            p.run(0x80028664, end=0x8002868C)
            remaining = p.get(PARENT + 0x6DA, 2)
            require(remaining == ((initial - 1 - extra) & 0xFFFF), "wait arithmetic")


def roots(rom):
    # Direct stores only. An indirect link rewrite must be reviewed separately.
    stores = set()
    for region in layout()[0]:
        if region.role == "cpu":
            for pos in range(region.start, region.end, 4):
                word = unpack_from(">I", rom, pos)[0]
                if word >> 26 == 43 and word & 0xFFFF in (0x1EAC, 0x1DC8, 0x1FC0, 0x0F98):
                    stores.add((region.name, region.vma + pos - region.start))
    require(stores == {("global", pc) for pc in (
        0x800282B0, 0x800282B8, 0x800283D8, 0x80028458, 0x800284E0, 0x800285B4,
        0x80028888, 0x80028890, 0x8002889C, 0x800288C4, 0x800288CC)}, "root store sites")


def payload(rom, name):
    row = next(r for r in rows("config/files.tsv") if r["id"] == name)
    blob = rom[int(row["start"], 16):int(row["end"], 16)]
    return decode(blob)[0] if row["flag"] == "1" else blob


def data(rom):
    geometry = payload(rom, "74")
    count = unpack_from(">I", geometry, 4)[0]
    pos = 8 + count*60
    pos += 4 + unpack_from(">I", geometry, pos)[0]*184
    require(unpack_from(">I", geometry, pos)[0] == 8, "non-six movement clones")
    player = payload(rom, "87")
    stream = unpack_from(">I", player)[0]
    require(unpack_from(">I", player, stream)[0] > 16, "player command")
    scene, table = payload(rom, "76"), payload(rom, "77")
    magic, count = unpack_from(">II", scene)
    require(magic == 0xAABBCCDD and count == 26, "scene")
    frames = [unpack_from(">h", scene, 24 + 72*i + 58)[0] for i in range(count)]
    require([(i, f) for i, f in enumerate(frames) if f > 0] == [(11, 121)], "animation")
    face = 24 + count*72 + 121*32
    for i in range(12):
        size, source = unpack_from(">ii", scene, 24 + 72*i)
        if i == 11:
            require(size > 0 and source == -1, "first face")
            index = unpack_from(">h", scene, face + 6)[0]
            require(index == 0x81F and unpack_from(">h", table, index*8 - 0x3FFC + 2)[0] == 0x85,
                    "texture")
        elif source == -1:
            face += size*36


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    roots(rom)
    data(rom)
    waits(rom)
    handler_paths(rom)
    nested(rom)
    for position in (0, 32, 64):
        setup(rom, position)
    print("Water startup checks passed. Three sweep positions, 43 callbacks in four modes.")
