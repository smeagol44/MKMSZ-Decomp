"""Compare real N64 post-clone writes with one, zero and zero protected slots.

This is a bounded memory contract experiment. There is no scheduler or TLB
simulation. Only caller instructions following the allocation are observed.
"""
import argparse
from typing import NamedTuple

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_MEM_WRITE, UC_PROT_EXEC,
                     UC_PROT_READ, UcError)
from unicorn.mips_const import (UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_FP,
                                UC_MIPS_REG_PC, UC_MIPS_REG_S1, UC_MIPS_REG_S4,
                                UC_MIPS_REG_S5, UC_MIPS_REG_T0)

from engine_contracts import (CONTROLLER_COUNT, CURRENT, FREE_CONTROLLER,
                              OBJECT, PARENT, POOL, Probe, phys)
from layout import read_rom, require

WAIT = 0x80028794
PLAYER = 0x80302000


class Case(NamedTuple):
    scope: str
    site: int
    stop: int
    # Ordered (instruction VA, byte offset from result, value) triples.
    stores: tuple


CASES = (
    Case("global", 0x8002DC54, 0x8002DFB0, (
        (0x8002DC64, 0x680, 5), (0x8002DC6C, 0x684, OBJECT), (0x8002DC74, 0x688, 0xFFFFC400))),
    Case("global", 0x8002DF84, 0x8002DFA4, (
        (0x8002DF94, 0x680, 8), (0x8002DF9C, 0x684, OBJECT), (0x8002DFA0, 0x688, 0xFFFFC400))),
    Case("global", 0x80044D2C, WAIT, ((0x80044D44, 0x680, PARENT),)),
    Case("global", 0x80047F4C, WAIT, (
        (0x80047F64, 0x684, 0x55667788), (0x80047F68, 0x688, 0x11223344),
        (0x80047F70, 0x680, PARENT))),
    Case("overlay_fire", 0x802EF43C, WAIT, ((0x802EF454, 0x6E0, OBJECT),)),
    Case("overlay_bridge", 0x802EE3F0, WAIT, ((0x802EE408, 0x6E0, PLAYER),)),
    Case("overlay_bridge", 0x802EE5C0, WAIT, ((0x802EE5D4, 0x6E0, OBJECT),)),
    Case("overlay_bridge", 0x802EEA78, WAIT, ((0x802EEA90, 0x6E0, OBJECT),)),
)


def check(rom, case, head, protected=False, linked=None):
    p = Probe(rom, case.scope)
    if linked is not None:
        start, data = linked
        p.cpu.mem_write(phys(start), data)
    require(p.get(case.site) == 0x0C00A0C3, "expected JAL 8002830C")
    p.put(CURRENT, PARENT)
    p.put(FREE_CONTROLLER, head)
    p.put(CONTROLLER_COUNT, 1, 2)
    p.put(POOL, 0)
    p.put(PARENT, 0)
    p.put(PARENT + 0x6E0, OBJECT)
    p.put(0x802E73DC, OBJECT)
    p.put(0x802C1AC0, PLAYER)
    # Synthetic caller inputs at the JAL. The allocator copies the entry
    # argument but never executes it, and we stop before any child can run.
    for reg, value in ((UC_MIPS_REG_A1, WAIT), (UC_MIPS_REG_A2, PARENT),
                       (UC_MIPS_REG_T0, PARENT), (UC_MIPS_REG_S1, PARENT),
                       (UC_MIPS_REG_FP, OBJECT), (UC_MIPS_REG_S4, 0x11223344),
                       (UC_MIPS_REG_S5, 0x55667788)):
        p.reg(reg, value)
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_READ | UC_PROT_EXEC)
    seen = []

    def record(cpu, access, address, width, value, data):
        pc = p.reg(UC_MIPS_REG_PC)
        if case.site + 8 <= pc <= case.stores[-1][0]:
            seen.append((pc, address, width, value & 0xFFFFFFFF))

    p.cpu.hook_add(UC_HOOK_MEM_WRITE, record)
    try:
        p.run(case.site, case.stop)
    except UcError as exc:
        if not protected or exc.errno != UC_ERR_WRITE_PROT:
            raise
    else:
        require(not protected, "expected synthetic write protection")
    expected = [(pc, phys(head) + off, 4, word) for pc, off, word in case.stores]
    require(seen == (expected[:1] if protected else expected), (case, seen))
    require(p.get(FREE_CONTROLLER) == 0, "unexpected free head")
    require(p.get(PARENT) == head, "insertion after parent")
    require(p.get(CONTROLLER_COUNT, 2) == 1 + bool(head), "controller count")
    if not protected:
        for _, addr, _, value in expected:
            require(p.get(addr) == value, ("stored word", hex(addr)))


def compare_callers(rom):
    """Compile the four admitted units and rerun only their five sites."""
    from trial import compile_selected
    from workbench import goal

    units = ["paired_palette", "phased_contact", "bridge_zones", "bridge_frame_hazards"]
    sites = set()
    for row, code in compile_selected(rom, units):
        start, end = int(row["start"], 16), int(row["end"], 16)
        scope = row["scope"]
        require(int(row.get("linked_start", row["start"]), 16) == start and
                code == goal(rom, scope, start, end), ("caller mismatch", row["name"]))
        for case in CASES:
            if case.scope == scope and start <= case.site < end:
                require(case.stores[-1][0] < end, "store outside linked body")
                sites.add((scope, case.site))
                for head, protected in ((POOL, False), (0, False), (0, True)):
                    check(rom, case, head, protected, (start, code))
    require(sites == {("global", 0x80044D2C), ("global", 0x80047F4C),
                      ("overlay_bridge", 0x802EE3F0), ("overlay_bridge", 0x802EE5C0),
                      ("overlay_bridge", 0x802EEA78)}, "changed caller set")
    print("Four exact linked bodies, five clone sites, 15 linked memory cases passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("--compare", action="store_true", help="also compile and test admitted callers")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    for case in CASES:
        check(rom, case, POOL)
        check(rom, case, 0)
        check(rom, case, 0, protected=True)
        print(f"{case.scope} {case.site:08X} passed all three memory configurations")
    if args.compare:
        compare_callers(rom)
