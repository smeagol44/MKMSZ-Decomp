"""Recover the particle callback neighborhood in the two private retail images."""
import argparse
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_FP,
                                UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_S7, UC_MIPS_REG_T5, UC_MIPS_REG_V0)

from behavior import RETURN
from engine_contracts import CURRENT, DESCRIPTOR, FREE_ACTOR, OBJECT, PARENT, STACK, Probe, phys
from layout import layout, read_rom, require, rows
from ports import JR, load_ps
from traces.actors.trace_resident_pairs import ACTOR, K0, machine

PREDICATE, PEER = 0x8003A2E4, 0x800561C8
STRIDE = 0x2C
POOL = 0x80320000


def neighborhood(rom, exe):
    n64, ps = (machine(rom, exe, flag) for flag in (False, True))
    # The two caller frames and instruction spacing differ.
    for m, start, sites, frame in (
        (n64, PREDICATE, (0x80039A50, 0x80039A78, 0x80039AD4), 0xD8),
        (ps, PEER, (0x80055998, 0x800559D0, 0x80055A2C), 0xC8)
    ):
        for site, field in zip(sites, (0x7C, 0x74, 0x78), strict=True):
            # lw v0,field(s1) feeds the nearby jalr v0
            first, second, jump = m.read(site - K0 - 8, 3)
            require(0x8E220000 + field in (first, second) and jump == 0x0040F809, hex(site))
        require(m.read(start-K0-12, 3) == (0x27BD0000+frame, JR, 0), "preceding frame")
        require(m.read(start-K0+4, 1) == (JR,), "leaf return")
        cpu = m.cpu
        cpu.reg_write(UC_MIPS_REG_A0, K0 + ACTOR)
        cpu.reg_write(UC_MIPS_REG_RA, RETURN)
        for y in range(-32768, 32768):
            cpu.mem_write(ACTOR + 10, struct.pack(m.fmt+"h", y))
            cpu.emu_start(start, RETURN, count=4)
            require(cpu.reg_read(UC_MIPS_REG_PC) == RETURN and
                    cpu.reg_read(UC_MIPS_REG_V0) == int(y < -0x730), ("signed cutoff", y))
    block = n64.read(PREDICATE-K0, 35)
    require(block == ps.read(PEER-K0, 35), "three neighboring leaves")
    # One occurrence of the complete three-entry neighborhood per image.
    for blob, order in ((rom, ">"), (exe, "<")):
        require(blob.count(struct.pack(order + "35I", *block)) == 1, "unique neighborhood")


def slots(data, order, leaf):
    require(struct.pack(order + "I", leaf) not in data, "unexpected cutoff reference")
    member = struct.pack(order + "I", leaf + 12)
    return [pos - 0x74 for pos in range(0x74, len(data) - 11, 4) if data[pos:pos+4] == member]


def records(rom, exe, overlays):
    files = {int(r["start"], 16): int(r["end"], 16) for r in rows("config/files.tsv")}
    for region in layout()[0]:
        if region.role != "cpu":
            continue
        if region.name == "global":
            first_overlay = min(r.start for r in layout()[0] if r.name.startswith("overlay_"))
            original, other = rom[:first_overlay], exe
        else:
            original = rom[region.start:files[region.start]]
            other = overlays["OVERLAYS/" + region.name[8:].upper() + ".OVR"]
        for n, p in zip(slots(original, ">", PREDICATE), slots(other, "<", PEER), strict=True):
            fields = struct.unpack_from(">6I", original, n+0x34)
            require(fields == struct.unpack_from("<6I", other, p+0x34), region.name)
            require(fields[0] > 0 and fields[5] > 0, "lifetime and capacity")
            yield region.name, original[n:n+0x80]


def dispatch(rom, scope, record):
    p = Probe(rom, scope)
    p.put(CURRENT, PARENT)
    p.put(PARENT + 0x6F4, DESCRIPTOR)
    p.cpu.mem_write(phys(DESCRIPTOR), record)
    cap = p.get(DESCRIPTOR+0x48)
    # Stub the four-tick yield, bump allocation and random word only.
    stubs = {0x80028794: 0, 0x8006643C: POOL, 0x80015F28: 0}
    p.run(0x80039564, 0x80039694, stubs=stubs)
    require([p.get(DESCRIPTOR + i) for i in (0, 4, 8)] ==
            [POOL, POOL + cap*44, POOL + cap*80], "parallel pool offsets")
    require([p.get(POOL + STRIDE*i + 0x28) for i in range(cap)] ==
            [POOL + STRIDE*i for i in range(1, cap)] + [0], "free chain")

    # Resume at the emission test with a single forced attempt and one slot.
    # The callback addresses, limits and lifetime are the stock record's.
    frame = STACK - 0xD8
    p.put(POOL + 0x28, 0)
    p.put(DESCRIPTOR + 0x3C, 1)
    p.put(DESCRIPTOR + 0x44, 10)
    p.reg(UC_MIPS_REG_FP, 0xFFFFFFFF)
    p.reg(UC_MIPS_REG_S7, 0)
    targets = [p.get(DESCRIPTOR + offset) for offset in (0x74, 0x78, 0x7C)]
    visits = []

    def capture(cpu, pc, size, user):
        if pc in targets:
            visits.append((targets.index(pc), p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A1)))

    p.cpu.hook_add(UC_HOOK_CODE, capture)
    p.run(0x8003998C, 0x80039AFC, stubs=stubs)
    require(visits == [(i, POOL, DESCRIPTOR) for i in (2, 0, 1)], ("create and step", scope, visits))
    require(p.get(POOL + 0x20, 2) == 1 and p.reg(UC_MIPS_REG_S7) == POOL
            and p.get(frame + 0x84) == 0, "new live particle")
    lifetime = p.get(DESCRIPTOR + 0x34)
    p.put(POOL + 0x20, lifetime, 2)
    visits.clear()
    p.run(0x80039A64, 0x80039AFC, stubs=stubs)
    require(visits == [(i, POOL, DESCRIPTOR) for i in (0, 1)] and
            p.get(POOL + 0x20, 2) == lifetime+1, "equality still steps")
    visits.clear()
    p.run(0x80039A64, 0x80039AFC, stubs=stubs)
    require(visits == [(0, POOL, DESCRIPTOR)] and p.reg(UC_MIPS_REG_S7) == 0
            and p.get(frame + 0x84) == POOL, "expired node recycled")
    return targets


def allocation(rom):
    # Empty actor head reaches the first write before the explicit null test.
    for actor in (0, OBJECT):
        p = Probe(rom)
        p.put(CURRENT, PARENT)
        p.put(FREE_ACTOR, actor)
        p.run(0x8003985C, 0x80039880)
        require(p.reg(UC_MIPS_REG_T5) == actor and p.reg(UC_MIPS_REG_V0) == actor + 0x108,
                "actor store operands")


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("rom")
    args.add_argument("ps_zip")
    inputs = args.parse_args()
    rom = read_rom(inputs.rom)
    exe, overlays = load_ps(inputs.ps_zip)
    neighborhood(rom, exe)
    allocation(rom)
    count, scoped = 0, set()
    for scope, record in records(rom, exe, overlays):
        count += 1
        for target in dispatch(rom, scope, record):
            scoped.add(("global" if target < 0x802ECE30 else scope, f"{target:08X}"))
    matches = {(r["scope"], r["start"]) for r in rows("config/functions.tsv") if r["status"] == "match"}
    require(count == 20 and len(scoped) == 13 and scoped <= matches, (count, scoped - matches))
    print(f"Verified both signed cutoffs, {count} emitter pairs, {len(scoped)} scoped N64 callbacks and actor hold")


if __name__ == "__main__":
    main()
