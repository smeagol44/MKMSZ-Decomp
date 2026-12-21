"""Bounded original controller-accessory calls with synthetic SDK results."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_S0, UC_MIPS_REG_SP

from engine_contracts import ARGS, CURRENT, PARENT, Probe
from layout import read_rom, require

PROBE, PAK, PULSE = 0x8003C5CC, 0x8008CB60, 0x8008D2F0
CURSOR, ARENA_END = 0x80111ECC, 0x80290990
SAVE_READY, PULSE_READY = 0x800A0314, 0x800A0318
STACK_TOP = PARENT + 0x628


def check(rom, results, pulse_result, expected, cursor):
    p = Probe(rom)
    p.put(CURRENT, PARENT)
    p.reg(UC_MIPS_REG_SP, STACK_TOP)
    p.reg(UC_MIPS_REG_S0, 0x51234567)
    p.put(CURSOR, cursor)
    p.put(SAVE_READY, 1)
    p.put(PULSE_READY, 1)
    borrowed = cursor + 0x2000
    p.fill(borrowed - 0x18, 0x28, 0xCD)

    # Capture the arguments after the real wrapper's 0x18-byte frame.
    # Leave the service bodies unexecuted. A 2 must retry after restoring SP.
    seen = []
    stubs = {PAK: 0, PULSE: pulse_result}
    checks = iter(results)

    def service(cpu, pc, size, user):
        if pc not in stubs:
            return
        if pc == PAK:
            stubs[PAK] = next(checks, 1)
        seen.append((pc, tuple(p.reg(r) for r in ARGS[:3]), p.reg(UC_MIPS_REG_SP),
                     p.get(borrowed + 8), p.get(SAVE_READY), p.get(PULSE_READY)))

    p.cpu.hook_add(UC_HOOK_CODE, service)
    value, _, writes = p.run(PROBE, stubs=stubs, watch=(borrowed - 0x18, borrowed + 0x10))
    wanted = [(PAK, (0x802E72A8, 0x801AE688, 0), borrowed - 0x18,
               STACK_TOP - 0x20 * depth, 0, 0) for depth in range(1, len(results) + 1)]
    if results[-1] == 10:
        wanted.append((PULSE, (0x802E72A8, 0x802C1888, 0), borrowed - 0x18,
                       STACK_TOP - 0x20 * len(results), 0, 0))
    require(seen == wanted, ("wrappers", results, seen))
    require((value, p.get(SAVE_READY), p.get(PULSE_READY)) == expected,
            ("accessory result and flags", results, pulse_result))
    require(p.reg(UC_MIPS_REG_SP) == STACK_TOP and p.reg(UC_MIPS_REG_S0) == 0x51234567,
            "caller context not restored")
    require(p.get(CURRENT) == PARENT and p.get(CURSOR) == cursor, "owner or cursor changed")
    require(writes == [0x10, 0x11, 0x12, 0x13, 0x20, 0x21, 0x22, 0x23],
            ("wrapper return slot and parked SP", writes))
    if borrowed == ARENA_END:
        require(p.get(ARENA_END + 8) == STACK_TOP - 0x20, "synthetic overrun")


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("rom")
    rom = read_rom(args.parse_args().rom)
    cases = [([0], 0, (0, 1, 0)), ([3], 0, (6, 0, 0)), ([4], 0, (6, 0, 0)),
             ([10], 0, (1, 0, 1)), ([10], 3, (2, 0, 0)), ([2, 2, 0], 0, (0, 1, 0)),
             ([2, 10], 0, (1, 0, 1))]
    for status in (1, 5, 6, 7, 8, 9, 11, 0xFFFFFFFF):
        cases.append(([status], 0, (1, 0, 0)))
    for params in cases:
        check(rom, *params, cursor=0x801B0000)
    # Synthetic truncation only. No claim that stock play reaches this cursor.
    check(rom, [0], 0, (0, 1, 0), cursor=ARENA_END - 0x2000)
    print(f"Verified {len(cases)} accessory paths and one synthetic arena overrun")


if __name__ == "__main__":
    main()
