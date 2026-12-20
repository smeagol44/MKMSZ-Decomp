"""Test linked nonmatching functions individually. Calls still use original destinations."""

import argparse
import struct
from collections import Counter

from elftools.elf.elffile import ELFFile
from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (
    UC_MIPS_REG_A0,
    UC_MIPS_REG_PC,
    UC_MIPS_REG_RA,
    UC_MIPS_REG_SP,
    UC_MIPS_REG_V0,
)

from behavior import EMPTY, Machine, RETURN
from layout import OUT, read_rom, require
from native import records
from port_checks import width


def cases():
    for enabled in (0, 1):
        for frac in (0, 1, 0xAAAA, 0xAAAB, 0xFFFF):
            yield "wess_tick_service", (), (enabled, frac)
    for size in (1, 31, 32, 33, 96):
        for mode in ("pool", "stack", "exhausted", "floor"):
            yield "texture_acquire", (size, 32), mode
    for mode in ("pool", "stack", "other", "inactive"):
        yield "texture_release", (512,), mode
    for mode in ("cache", "new"):
        yield "palette_acquire", (0x80188000, 16, 0), mode
    for mode in ("empty", "lower", "upper", "equal"):
        yield "actor_list_insert", (0x80180000, 0x80111C98), mode
    for mode in ("empty", "available"):
        yield "actor_prepare", (0x80182000, 0, 1), mode
        yield "controller_clone_alloc", (0x15, 0x80062D60), mode
    for index in (0, 1):
        for value in (0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x10000):
            yield "actor_setup_" + str(index), (0x1234, value), "setup"
    for ch in range(256):
        yield "text_width", (0x80180000, 2), ch
    for mode in ((0, 0), (272, 232), (273, 230), (-272, -232), (-273, 0), (0, -233)):
        yield "actor_outside_padded_view", (0x80180000,), mode


def execute(machine, pc, name, args, mode):
    cpu = machine.cpu

    def put(addr, value, fmt="I"):
        cpu.mem_write(addr, struct.pack(">" + fmt, value))

    # Restore all test inputs. Scratch regions are separate from executable text.
    ranges = [
        (0xA8038, 16),
        (0x2EA3F0, 4096),
        (0xEE140, 1024),
        (0xBF2FC, 4),
        (0x1AE478, 4),
        (0xB75D0, 0x1680),
        (0x290600, 0x1200),
        (0x2E71E0, 0x900),
        (0x180000, 0x5000),
        (0x2D0E34, 4),
        (0x111C98, 4),
        (0x111DC8, 4),
        (0x2C1A86, 2),
        (0x2ECE20, 4),
    ]
    for start, size in ranges:
        cpu.mem_write(start, bytes(size))
    put(0xBF2FC, 0x803F0000)
    put(0x1AE478, 0x803F0000 if mode == "floor" else 0x80200000)
    put(0xEE140, 0x803F0000)
    if mode == "pool":
        put(0x2EA3F4, 0x00400020)
        put(0x2EA3FC, 1, "H")
    if mode == "exhausted":
        cpu.mem_write(0x2EA3F0, b"\1" * 4096)
    if name == "texture_release" and mode != "inactive":
        put(0x2EA3FE, 1, "H")
        if mode == "other":
            put(0x2EA40E, 1, "H")
            put(0xEE144, 0x803F1000)
    if mode == "cache":
        put(0xB75D0, 1, "H")
        put(0xB7A50, args[0])
        put(0xB7A54, 0x00020140)
    put(0x291002, -1, "h")
    put(0x2ECE20, 0x80181000)
    put(0x1816E0, 0x80180000)
    put(0x1816F4, 0x12345678)
    if mode == "available":
        put(0x111DC8, 0x80182000)
        put(0x2D0E34, 0x80180000)
    if name == "actor_list_insert" and mode != "empty":
        put(0x111C98, 0x80180200)
        put(0x18005C, {"lower": -1, "upper": 1, "equal": 0}[mode], "h")
    if name == "text_width":
        cpu.mem_write(0x180000, bytes((mode, 0)))
        for i in range(0x300, 0x410):
            put(0x2E83F4 + 16 * i, width(i) * 256 + 1, "H")
    put(0x2C1BB4, 1)
    put(0x9A8E8, 1)
    put(0x18002C, 0x12300)
    put(0x180030, 0x45600)
    if name == "wess_tick_service":
        machine.write(0xA8038, (EMPTY, 0x12345, *mode))
    hooks = {
        0x80084718: 0,
        0x80085C8C: 0,
        0x8002FE54: 2,
        0x800315FC: 2,
        0x8001D6EC: 4,
        0x8001D7F0: 1,
        0x80024754: 0,
    }
    events = []

    def stub(uc, at, size, _):
        regs = tuple(uc.reg_read(UC_MIPS_REG_A0 + i) for i in range(4))
        events.append((at, regs[: hooks[at]]))
        if at == 0x80024754:
            events.append((regs[0], machine.read(regs[1] & 0x3FFFFF, 3)))
            machine.write(regs[2] & 0x3FFFFF, [x & EMPTY for x in mode])
        uc.reg_write(UC_MIPS_REG_PC, uc.reg_read(UC_MIPS_REG_RA))

    callbacks = [cpu.hook_add(UC_HOOK_CODE, stub, begin=k, end=k) for k in hooks]
    for i, arg in enumerate(args):
        cpu.reg_write(UC_MIPS_REG_A0 + i, arg)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
    cpu.emu_start(pc, RETURN, count=50000)
    require(cpu.reg_read(UC_MIPS_REG_PC) == RETURN, (name, args, mode, "timeout"))
    for h in callbacks:
        cpu.hook_del(h)
    output = (
        None
        if name in ("actor_list_insert", "actor_setup_0", "actor_setup_1", "texture_release")
        else cpu.reg_read(UC_MIPS_REG_V0)
    )
    return events, output, [cpu.mem_read(a, n) for a, n in ranges]


def check(rom):
    catalog = {r["name"]: r for r in records()}
    counts = Counter()
    for name, args, mode in cases():
        row = catalog[name]
        pc = int(row["start"], 16)
        if not counts[name]:
            machines = [Machine(rom[0x1000:0xB4FC0], False) for _ in range(2)]
            with (OUT / "c" / (name + ".elf")).open("rb") as f:
                elf = ELFFile(f)
                section = elf.get_section_by_name(".text")
                (symbol,) = elf.get_section_by_name(".symtab").get_symbol_by_name(name)
                require(section["sh_addr"] == pc and symbol["st_value"] == pc, name)
                # Private instance per function. The longest overrun here is 8 bytes.
                machines[1].cpu.mem_write(pc & 0x3FFFFF, section.data()[: symbol["st_size"]])
        a, b = [execute(m, pc, name, args, mode) for m in machines]
        require(a == b, (name, mode, args, a[:2], b[:2]))
        counts[name] += 1
    print(sum(counts.values()), "N64 C comparisons passed", dict(counts))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    check(read_rom(parser.parse_args().rom))
