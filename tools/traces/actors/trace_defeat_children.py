"""Check all unchecked child stores in the kind-12 defeat and alternating spawner.

Real controller allocator, synthetic pool. Only the two issuing controllers
are run. See docs/campaigns/omega/13/omega13-ice.md for the separate scheduler experiment.
"""
from argparse import ArgumentParser

from unicorn import (
    UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_PROT_EXEC, UC_PROT_READ, UcError,
)
from unicorn.mips_const import UC_MIPS_REG_PC

from engine_contracts import ARGS, CURRENT, FREE_CONTROLLER, OBJECT, PARENT, POOL, STRIDE, phys
from layout import read_rom, require
from traces.combat.trace_combat_stores import CLONE, MASK, WAIT, world

DEFEAT, ALTERNATE, EXIT = 0x80040D08, 0x80040BC8, 0x80028564
# (callback, stores as PC, offset, word). The first two clones receive
# no direct stores. The second takes its arguments through inheritance.
CHILDREN = (
    (0x80040C84, ()), (0x8003C070, ()),
    (0x80040FEC, ((0x80040EC4, 0x680, -0x5000),)),
    (0x80040FEC, ((0x80040EE0, 0x680, -0x2800),)),
    (0x80040FEC, ((0x80040EF4, 0x680, -0x7800),)),
    (ALTERNATE, ((0x80040F64, 0x6E0, OBJECT),)),
    (0x8003FDD0, ((0x80040F78, 0x680, 14), (0x80040F80, 0x688, -0xA00),
                  (0x80040F88, 0x684, PARENT))),
)
PAIRS = (
    (0x80040A4C, ((0x80040C0C, 0x680, -1), (0x80040C1C, 0x6E0, OBJECT))),
    (0x80040A4C, ((0x80040C38, 0x680, 1), (0x80040C4C, 0x6E0, OBJECT))),
) * 10
# Removal, audio, motion, animation, waits, shake, actor release and exit.
STUBS = dict.fromkeys((0x80028488, 0x80081148, 0x80080A88, 0x80032880, 0x80064FA4,
                       0x80064D08, 0x8002FE54, 0x80031070, 0x80064C18, 0x80064B98,
                       0x80064B00, WAIT, 0x800556A4, 0x80064D78, 0x80024B00, EXIT), 0)


def test(rom, start, slots, protected):
    p = world(rom, slots)
    p.put(OBJECT + 0x78, 12, 2)
    plan = CHILDREN if start == DEFEAT else PAIRS
    requests, stores, committed = [], [], {}
    fault = None
    for index, (entry, fields) in enumerate(plan):
        base = POOL + index * STRIDE if index < slots else 0
        requests.append((0x28 if entry == 0x8003FDD0 else 0x15, entry, base))
        for pc, offset, value in fields:
            address = base + offset
            stores.append((pc, phys(address), 4, value & MASK))
            if protected and not base:
                fault = address, p.get(address)
                break
            committed[address] = value & MASK
        if fault:
            break
    calls, writes = [], []

    def allocate(*_):
        calls.append((p.reg(ARGS[0]), p.reg(ARGS[1]), p.get(FREE_CONTROLLER)))

    def write(_, access, address, size, value, data):
        pc = p.reg(UC_MIPS_REG_PC)
        # The allocator itself also writes +6E0. Keep all caller writes
        # in both the pool and low page, including redundant actor copies.
        if start <= pc < (0x80040FEC if start == DEFEAT else 0x80040C84):
            writes.append((pc, phys(address), size, value & MASK))

    p.cpu.hook_add(UC_HOOK_CODE, allocate, begin=CLONE + 4, end=CLONE + 4)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=phys(POOL), end=phys(POOL) + 65 * STRIDE - 1)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write, begin=0, end=0xFFF)
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_READ | UC_PROT_EXEC)
    try:
        p.run(start, stubs=STUBS, count=50000)
        require(not protected, "missing fault")
    except UcError as error:
        require(fault and error.errno == UC_ERR_WRITE_PROT and p.get(fault[0]) == fault[1],
                ("unexpected fault", error))
    require(calls == requests and p.get(CURRENT) == PARENT, ("requests", calls, requests))
    require(writes == stores, ("writes", writes, stores))
    for address, value in committed.items():
        require(p.get(address) == value, ("final value", hex(address)))
    if start == DEFEAT and slots >= 2:
        args = [p.get(POOL + STRIDE + offset) for offset in (0x6F4, 0x6F8, 0x6FC, 0x700)]
        require(args == [1000, OBJECT, 0xFFFE0000, 0x20000], ("inherited arguments", args))


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for entry, count in ((DEFEAT, len(CHILDREN)), (ALTERNATE, len(PAIRS))):
        test(rom, entry, count, False)
        for slots in range(count):
            test(rom, entry, slots, False)
            test(rom, entry, slots, True)
        print(f"{entry:08X} checked {2 * count + 1} pool and low-page cases")


if __name__ == "__main__":
    main()
