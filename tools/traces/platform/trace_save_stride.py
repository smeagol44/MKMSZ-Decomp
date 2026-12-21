"""Exercise two formerly withheld resident paths using private stock executables."""
import argparse
import struct
from itertools import product

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_S3, UC_MIPS_REG_SP, UC_MIPS_REG_V0)

from behavior import RETURN
from layout import read_rom, require
from ports import load_ps
from traces.actors.trace_resident_pairs import ACTOR, CTRL, K0, MASK, OTHER, call, machine


def stride(m):
    start, end, select, rate = ((0x80040A5C, 0x80040AE8, 0x80041D78, 0x80043958)
                                if m.ps else (0x8002EBE0, 0x8002EC78, 0x8002FE54, 0x80031724))
    actor_field = CTRL + (0x3E0 if m.ps else 0x6E0)
    events = []

    def intercept(cpu, pc, size, data):
        a = cpu.reg_read(UC_MIPS_REG_A0)
        if pc == select:
            events.append((pc, a, cpu.reg_read(UC_MIPS_REG_A0 + 1)))
        else:
            events.append((pc, a))
            # Distinguish the actor supplying kind from the actor receiving speed.
            m.write(actor_field, [K0 + OTHER])
        cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    hooks = [m.cpu.hook_add(UC_HOOK_CODE, intercept, begin=p, end=p) for p in (select, rate)]
    for kind, flags in product((0, 9, 10, 11, 65535), (0, 16, 0xFFEF, 0xFFFF)):
        events.clear()
        m.write(actor_field, [K0 + ACTOR])
        for addr, key, bits in ((ACTOR, kind, flags ^ 16), (OTHER, 10 if kind != 10 else 9, flags)):
            m.cpu.mem_write(addr + 0x78, struct.pack(m.fmt + 'H', key))
            m.cpu.mem_write(addr + 0x8C, struct.pack(m.fmt + 'H', bits))
            for offset in (0x14, 0x58):
                m.write(addr + offset, [0])
        call(m, start, end)
        require(events == [(select, 0, 16), (rate, 2)], "animation arguments")
        magnitude = 0xB0000 if kind == 10 else 0x90000
        v = (-magnitude if flags & 16 else magnitude) & MASK
        for offset in (0x14, 0x58):
            require(m.read(OTHER + offset, 1) == (v,) and m.read(ACTOR + offset, 1) == (0,),
                    "velocity or actor reload")
    for hook in hooks:
        m.cpu.hook_del(hook)


def save_list(m):
    base, frame = 0xB9BE0, 0x1C0000
    labels = {stage: 0x800AECB4 + i * 8 for i, stage in enumerate((1, 3, 4, 2, 5, 8, 9))}
    # (sequence, stage, stage counter, available). Include all vector holes,
    # out-of-range stages, an invalid first label and a strict-ceiling tie.
    cases = [
        [],
        [(i, list(labels)[i % 7], i + 96, 0) for i in range(14)],
        [(5, 1, 100, 0), (5, 8, 0, 0), (-1, 1, 0, 0), (6, 4, 0, 1),
         (10000000, 8, 0, 0), (9999999, 2, -199, 0)],
        [(8, 6, 1, 0), (7, 2, 2, 0), (6, 7, 3, 0), (5, 0, 4, 0), (4, 10, 5, 0)],
    ]
    observed = []

    def intercept(cpu, pc, size, data):
        a, b, c, d = (cpu.reg_read(UC_MIPS_REG_A0 + i) for i in range(4))
        if pc == 0x8008E880:
            require(b == 0x800AECEC, "format")
            observed.append((c, d))
        else:
            row = len(observed) - 1
            args = m.read(cpu.reg_read(UC_MIPS_REG_SP) - K0 + 16, 3)
            require((b, c, d) == (32 if row < 7 else 288, 55 + 19 * (row % 7), 1)
                    and args == (0x800B2724, 10, 0 if row < 7 else 2), "draw arguments")
            cpu.reg_write(UC_MIPS_REG_V0, 40 + row)
        cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    for p in (0x8008E880, 0x8001CA88):
        m.cpu.hook_add(UC_HOOK_CODE, intercept, begin=p, end=p)
    for (site, incoming), records in product(((0x800785CC, 1), (0x8007A294, 0x800B22DC)), cases):
        observed.clear()
        m.write(base + 4, [1] * 14)
        by_sequence = {}
        for i, (seq, stage, ordinal, free) in enumerate(records):
            m.write(base + 4 + 4 * i, [free])
            m.write(base + 0x5C + 124 * i, [seq & MASK, stage])
            m.write(base + 0xCC + 124 * i, [ordinal & MASK])
            if not free and 0 <= seq < 10000000:
                by_sequence.setdefault(seq, i)
        ids = [by_sequence[key] for key in sorted(by_sequence, reverse=True)]
        name = incoming
        expected = []
        for slot in ids:
            _, stage, ordinal, _ = records[slot]
            name = labels.get(stage, name)
            remainder = abs(ordinal) % 100
            expected.append((name, (-remainder if ordinal < 0 else remainder) & MASK))
        m.cpu.mem_write(frame + 32, bytes([0xAA]) * 128)
        m.cpu.reg_write(UC_MIPS_REG_S3, incoming)
        m.cpu.reg_write(UC_MIPS_REG_SP, K0 + frame)
        stop = site + 20
        m.cpu.emu_start(site, stop, count=10000)
        require(m.cpu.reg_read(UC_MIPS_REG_PC) == stop and m.cpu.reg_read(UC_MIPS_REG_S3) == incoming
                and m.cpu.reg_read(UC_MIPS_REG_SP) == K0 + frame, "caller state")
        require(observed == expected and m.cpu.reg_read(UC_MIPS_REG_V0) == len(ids), "save list")
        rows = range(len(ids))
        for i, values in enumerate(([40 + r for r in rows], [32 if r < 7 else 288 - 40 - r for r in rows],
                                    [55 + 19 * (r % 7) for r in rows], ids)):
            buf = struct.pack(">16H", *values, *([0xAAAA] * (16 - len(ids))))
            require(m.cpu.mem_read(frame + 32 * (i + 1), 32) == buf, "output vector or tail")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("ps1")
    args = parser.parse_args()
    rom, (exe, *_) = read_rom(args.rom), load_ps(args.ps1)
    for ps in (False, True):
        stride(machine(rom, exe, ps))
    save_list(machine(rom, exe, False))
    print("20 paired stride inputs, 8 N64 save-list calls passed")
