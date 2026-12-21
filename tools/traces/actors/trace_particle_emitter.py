"""Bounded emitter execution with real N64 arena, actor, model and callback paths."""
import argparse

from unicorn import (UC_HOOK_CODE, UC_PROT_EXEC, UC_PROT_READ,
                     UC_ERR_WRITE_PROT, UcError)
from unicorn.mips_const import UC_MIPS_REG_0, UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_S7

from engine_contracts import CURRENT, DESCRIPTOR, FREE_ACTOR, OBJECT, PARENT, STACK, Probe, phys
from layout import layout, read_rom, require, rows
from ports import load_ps
from traces.actors.trace_particle_contracts import POOL, STRIDE, records

ENTRY, WAIT, EXIT = 0x80039564, 0x80028794, 0x80028564
ACTIVE, CURSOR = 0x80111C98, 0x80111ECC
MODEL, OWNER = STACK - 0xD8 + 0x28, PARENT + 0x6E0
TABLE, FALLBACK = 0x802E83F0, 0x8009FC64
NEIGHBOR = OBJECT + 0x118
D = DESCRIPTOR


def fixture(rom, scope, record):
    p = Probe(rom, scope)
    if scope != "global":
        r = next(r for r in layout()[0] if r.name == scope)
        end = next(int(row["end"], 16) for row in rows("config/files.tsv")
                   if int(row["start"], 16) == r.start)
        # The frame lists live in overlay data beyond its executable text.
        p.cpu.mem_write(phys(r.vma), rom[r.start:end])
    p.cpu.mem_write(phys(D), record)
    p.put(CURRENT, PARENT)
    p.put(PARENT + 0x6F4, D)
    p.put(OWNER, NEIGHBOR)
    p.put(ACTIVE, NEIGHBOR)
    p.put(NEIGHBOR + 0x5C, 1, 2)  # Keep one actor ahead of our lower layer.
    p.put(FREE_ACTOR, OBJECT)
    p.put(CURSOR, POOL - 8)
    p.put(0x8009A910, int(scope != "overlay_temple"))
    p.put(0x8009FBEC, 2)
    p.put(0x800EEB74, 1)
    frames = p.get(D + 0x10) or FALLBACK
    require(1 <= p.get(frames) <= 10, "image list")
    for i in range(p.get(frames)):
        texture = TABLE + p.get(frames + 4 + 4*i)*16
        p.put(texture, 0xA53B, 2)
        p.put(texture + 8, 0x1278, 2)
        p.put(texture + 10, 0x3456, 2)
    return p


def allocation(rom, scope, record, address, protect):
    p = fixture(rom, scope, record)
    p.put(FREE_ACTOR, address)
    if protect:
        p.cpu.mem_protect(0, 4096, UC_PROT_EXEC | UC_PROT_READ)
    p.put(D + 0x30, 0)
    stores, calls = [], []

    def instruction(cpu, pc, size, data):
        # Decode the actual SH/SW operands before the attempted access,
        # even if a protected-page exception prevents completion.
        word = p.get(pc)
        width = {0x29: 2, 0x2B: 4}.get(word >> 26)
        if width:
            base = p.reg(UC_MIPS_REG_0 + (word >> 21 & 31))
            value = p.reg(UC_MIPS_REG_0 + (word >> 16 & 31))
            offset = ((word & 65535) ^ 32768)-32768
            stores.append((pc, phys(base+offset), width, value & (2**(width*8)-1)))

    def visit(cpu, pc, size, data):
        calls.append((pc, p.reg(UC_MIPS_REG_A0)))

    p.cpu.hook_add(UC_HOOK_CODE, instruction, begin=0x80039874, end=0x800398B4)
    for site in (WAIT, 0x80024650, 0x80024B00):
        p.cpu.hook_add(UC_HOOK_CODE, visit, begin=site, end=site)
    expected = [
        (0x80039874, phys(STACK-0xD8+0x7C), 4, address),
        (0x80039880, phys(address+0x7C), 4, address+0x108),
        (0x80039888, phys(OWNER), 4, address),
        (0x8003988C, phys(address+0x98), 4, MODEL),
        (0x80039894, phys(address+0x8C), 2, 128),
        (0x800398A0, phys(MODEL+0x38), 2, 4),  # branch delay slot
        (0x800398A8, phys(MODEL+0x38), 2, 4),
    ]
    try:
        p.run(ENTRY, EXIT, stubs={WAIT: 0}, count=100000)
    except UcError as ex:
        require(protect and not address and ex.errno == UC_ERR_WRITE_PROT and
                p.reg(UC_MIPS_REG_PC) == 0x80039880, ("unexpected fault", ex))
        require(stores == expected[:2] and p.get(OWNER) == NEIGHBOR and
                p.get(0x7C) == 0 and calls == [(WAIT, 4)], ("fault order", stores, calls))
    else:
        require(address or not protect, "missing low-page fault")
        require(stores == expected and p.get(OWNER) == address, ("store order", stores))
        insert = [(0x80024650, address)] if address else []
        require(calls == [(WAIT, 4)] + insert + [(0x80024B00, address)], ("call order", calls))
        require(p.get(address + 0x7C) == address + 0x108 and p.get(address + 0x98) == MODEL and
                p.get(address + 0x8C, 2) == 128, "actor stores")
        require(p.get(D+0x30) == (0xFFFFFFFF if address else 0), "countdown branch")
    cap = p.get(D+0x48)
    require(p.get(ACTIVE) == NEIGHBOR and not p.get(NEIGHBOR) and p.get(FREE_ACTOR) == address,
            "actor lists after exit or fault")
    require(p.get(D) == POOL == p.get(0x802E7DE4) and p.get(CURSOR) == POOL + cap*96 and
            p.get(MODEL+4) == POOL+cap*44 and p.get(MODEL+8) == POOL+cap*80, "preceding setup")


def face(p, node, index):
    frame, tick = p.get(node+0x22, 2), p.get(node+0x20, 2)
    frames = p.get(D+0x10)
    require(frame < p.get(frames), "frame index")
    image = p.get(frames + 4 + 4*frame)
    require(p.get(TABLE+16*image, 2) == 0xA55B, "texture mask")
    base = p.get(MODEL+4) + index*36
    colors = p.get(MODEL+8) + index*16
    q = tick * (p.get(D+0x58, 2)-1) * 256 // p.get(D+0x34)
    key, frac = min((q >> 8) & 15, 2), q & 255

    def mix(first, step, size):
        a = p.get(first+step*key, size)
        b = p.get(first+step*(key+1), size)
        return ((256-frac)*a + frac*b) >> 8

    extent = mix(D+0x6A, 2, 2)
    rgb = [mix(D+0x5A+i, 4, 1) for i in range(3)]
    peak = max(rgb)
    rgb = bytes(c*2 if peak < 128 else c*((255 << 16)//peak) >> 16 for c in rgb)
    x, y, z = (((p.get(node+off, 2) ^ 0x8000)-0x8000) >> 3 for off in (8, 10, 12))
    corners = [(x, y, image), (x+extent, y, p.get(D+12)-128), (x+extent, y+extent, 0), (x, y+extent, 119)]
    for i, (cx, cy, tag) in enumerate(corners):
        actual = [p.get(base+i*8+j*2, 2) for j in range(4)]
        require(actual == [v & 0xFFFF for v in (cx, cy, z, tag)], ("corner", actual, corners, z))
        require(p.cpu.mem_read(phys(colors+i*4), 3) == rgb, "RGB interpolation and brightening")
    require(p.get(base+32) == 0x55775500, "packed UV limits")
    require(p.get(colors+3, 1) == (60 if p.get(D+20) == 0x5A5A5A5A else 62), "color tag")
    return key


def passes(rom, scope, record):
    p = fixture(rom, scope, record)
    # Override scheduling parameters only. Seed a cohort of three, then
    # prevent new births. Force a synchronized expiry after one full lifetime.
    lifetime = p.get(D+0x34)
    p.put(D+0x30, lifetime+4)
    p.put(D+0x38, 0)
    p.put(D+0x3C, 3)
    p.put(D+0x44, 10)
    count, seen, keys = [], [], set()

    def wait(cpu, pc, size, data):
        if not count:
            require(p.reg(UC_MIPS_REG_A0) == 4 and p.get(OWNER) == NEIGHBOR, "initial wait")
            count.append(-1)
            return
        require(p.reg(UC_MIPS_REG_A0) == 2 and p.get(OWNER) == OBJECT and p.get(NEIGHBOR) == OBJECT
                and p.get(OBJECT+0x98) == MODEL, "model publication")
        require(p.get(MODEL+0x38, 2) == (1 if scope == "overlay_temple" else 4), "layer")
        count.append(p.get(MODEL))
        node = p.reg(UC_MIPS_REG_S7)
        cohort = []
        for i in range(p.get(MODEL)):
            require(node in [POOL, POOL+STRIDE, POOL+2*STRIDE] and node not in cohort, "live chain")
            cohort.append(node)
            keys.add(face(p, node, i))
            node = p.get(node+0x28)
        require(node == 0, "live chain terminator")
        seen.append([p.get(n+0x20, 2) for n in cohort])
        if len(count) == 3:
            p.put(D+0x44, 0)

    p.cpu.hook_add(UC_HOOK_CODE, wait, begin=WAIT, end=WAIT)
    p.run(ENTRY, EXIT, stubs={WAIT: 0, 0x80015F28: 0}, count=500000)
    require(count == [-1, 0] + [3]*(lifetime+1) + [1, 0], (scope, count))
    require(seen[-3:] == [[lifetime+1]*3, [lifetime+1], []], ("skipped successor", seen[-3:]))
    require(not p.get(NEIGHBOR) and p.get(FREE_ACTOR) == OBJECT and p.get(D+0x30) == 0xFFFFFFFF
            and not p.get(0x800EEB74), "unlink, release and postdecrement")
    return keys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("ps_zip")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    data = list(records(rom, *load_ps(args.ps_zip)))
    require(len(data) == 20, "paired records")
    for actor in (0, OBJECT):
        for protected in (False, True):
            allocation(rom, *data[0], actor, protected)
    keys = set()
    for scope, record in data:
        keys.update(passes(rom, scope, record))
    require(keys == {0, 1, 2}, "all interpolation arms")
    print("20 paired emitter lifecycles and four allocation/page cases passed.")


if __name__ == "__main__":
    main()
