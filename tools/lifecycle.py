"""Execute native scheduler and scoped stage resets in bounded synthetic RAM."""

import struct
import argparse
from unicorn import UC_HOOK_MEM_WRITE
from unicorn.mips_const import (
    UC_MIPS_REG_PC,
    UC_MIPS_REG_SP,
    UC_MIPS_REG_GP,
    UC_MIPS_REG_FP,
    UC_MIPS_REG_RA,
    UC_MIPS_REG_S0,
    UC_MIPS_REG_A0,
    UC_MIPS_REG_V0,
)
import native
from checkpoint import inspect
from layout import read_rom, OUT, BASE, digest, layout, require, rows
from ports import load_ps, OVR
from behavior import Machine, RETURN


def call(m, pc, *args):
    cpu = m.cpu
    for i, value in enumerate(args):
        cpu.reg_write(UC_MIPS_REG_A0 + i, value)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    cpu.emu_start(pc, RETURN, count=50000)
    require(cpu.reg_read(UC_MIPS_REG_PC) == RETURN, ("did not return", hex(pc)))
    return cpu.reg_read(UC_MIPS_REG_V0)


def trial_pool():
    """Relocate oversized C trials to free fixture RAM, away from live code."""
    native.OUT = OUT / "lifecycle"
    native.OUT.mkdir(exist_ok=True)
    records = native.records()
    functions = dict(native.compile_unit("controller", "-O2"))
    trials = []
    for i, name in enumerate(("controller_pool_init", "controller_clone_alloc")):
        row = next(r for r in records if r["name"] == name)
        pc = 0x80190000 + i * 0x1000
        data = native.link(
            name, functions[name], pc, native.symbols_for(row, records), "-O2"
        )
        require(len(data) <= 0x1000, name)
        trials.append((pc, data))
    return trials


def scheduler(rom, trials=None):
    # Child uses controller_wait(2), resumes once, then unlinks itself via 80028564.
    # Only this test caller is synthetic. No hooks stand in for the scheduler.
    child = 0x80180000
    pool = 0x800EED80
    for mode, kind, extra, expected in [
        (0, 21, 0, True),
        (2, 21, 1, True),
        (3, 21, 0, False),
        (3, 0x403, 1, True),
    ]:
        m = Machine(rom[0x1000:0xB4FC0], False)
        cpu = m.cpu

        init, clone = 0x80028280, 0x8002830C
        if trials:
            for addr, data in trials:
                cpu.mem_write(addr & 0x3FFFFF, data)
            init, clone = (pc for pc, _ in trials)

        def half(a, x):
            cpu.mem_write(a, struct.pack(">H", x))

        def word(a):
            return m.read(a, 1)[0]

        m.write(child & 0x3FFFFF, (0x0C00A1E5, 0x24040002, 0x0800A159, 0))
        regs = [UC_MIPS_REG_SP, UC_MIPS_REG_FP, UC_MIPS_REG_GP] + [
            UC_MIPS_REG_S0 + i for i in range(8)
        ]
        original = [0x801C0000] + [0x801B0000 + i * 16 for i in range(10)]
        for reg, val in zip(regs, original):
            cpu.reg_write(reg, val)
        call(m, init)
        require(word(0x111DC8) == pool and word(0x10B580) == 0, "pool ends")
        for i in range(64):
            require(word(0xEED80 + i * 0x720) == pool + (i + 1) * 0x720, "pool link")
        require(call(m, clone, kind, child) == pool, "clone")
        require(
            word(0x111DC8) == pool + 0x720 and word(0x2C1A84) & 65535 == 1,
            "clone ownership",
        )
        require(word(0xEED80 + 0x6D8) == kind << 16 | 1, "type and wait")
        half(0x2ECE2C, mode)
        half(0x2ECD44, extra)
        call(m, 0x80028610)
        require(word(0x2ECE20) == word(0x2ECD44) >> 16 == 0, "scheduler cleanup")
        require(
            word(0xEED88) == (0x800287B8 if expected else child), "saved continuation"
        )
        require(word(0x111EAC) == pool, "child retained")
        require(word(0xEED80 + 0x6D8) & 65535 == (2 if expected else 1), "wait state")
        require([cpu.reg_read(reg) for reg in regs] == original, "scheduler registers")
        if expected:
            call(m, 0x80028610)
            require(word(0x111EAC) == pool, "premature exit")
            call(m, 0x80028610)
            require(word(0x2C1A84) & 65535 == 0, "live count")
            require(
                word(0x111EAC) == 0 and word(0x111DC8) == pool,
                "exit did not recycle child",
            )
            require([cpu.reg_read(reg) for reg in regs] == original, "resume registers")
    print(
        "4 scheduler scenarios passed",
        "with trial C init/clone" if trials else "with original code",
    )


# Additional store locations and sizes for each platform, apart from the records.
EXTRA = {
    "temple": [(0x802F1A82, 0x80135A4C, 2, 0)],
    "wind": [(0x802F69BC, 0x8013C568, 4, 0)],
    "earth": [(0x802F5E22, 0x8013A264, 2, 0)],
    "prison": [(0x801AE47C, 0x800D82AA, 2, 0)],
    "fortress": [(0x802E6E54, 0x800D8290, 2, 0), (0x8009A8A0, 0x80135D96, 2, 1)],
}
HIDDEN = {"prison": [2], "fortress": [0, 1, 2]}


def reset(m, r, ps, seed):
    stage = r["scope"][8:]
    prefix = "ps_" if ps else ""
    pc, base = (int(r[prefix + k], 16) for k in ("entry", "base"))
    count = int(r["count"])
    expected = {}

    def expect(addr, size, value):
        expected[addr & 0x3FFFFF, size] = value

    for i in range(count):
        a = base + i * 48
        m.write((a + 20) & 0x3FFFFF, (i | seed,))
        m.write((a + 44) & 0x3FFFFF, (seed + i + 1,))
        expect(a + 44, 4, 0)
        if i in HIDDEN.get(stage, []):
            expect(a + 20, 4, i | seed | 0x8000)
    for n, p, size, value in EXTRA.get(stage, []):
        expect(p if ps else n, size, value)
    if stage in ("earth", "prison", "fortress"):
        expect(0x800D7EE4 if ps else 0x802C0D54, 4, 0)
    writes = []

    def record(cpu, access, addr, size, value, user):
        writes.append(((addr & 0x3FFFFF, size), value))

    handle = m.cpu.hook_add(UC_HOOK_MEM_WRITE, record)
    try:
        call(m, pc)
    finally:
        m.cpu.hook_del(handle)
    require(
        len(writes) == len(expected) and dict(writes) == expected,
        (stage, ps, writes, expected),
    )
    require(
        [a for (a, _), _ in writes[:count]]
        == [(base + 48 * i + 44) & 0x3FFFFF for i in reversed(range(count))],
        stage,
    )


def stages(rom, archive):
    regions = layout()[0]
    exe, ov = load_ps(archive)
    for r in rows("config/resets.tsv"):
        reg = next(t for t in regions if t.name == r["scope"])
        end = next(t.end for t in regions if t.start == reg.end)
        for seed in (0, 0x8000, 0x40400000, 0x40408000):
            n = Machine(rom[0x1000:0xB4FC0], False)
            n.cpu.mem_write(BASE & 0x3FFFFF, rom[reg.start : end])
            raw = ov["OVERLAYS/" + reg.name[8:].upper() + ".OVR"]
            require(digest(raw) == r["ps_sha256"], reg.name)
            p = Machine(exe, True)
            p.cpu.mem_write(OVR & 0x3FFFFF, raw)
            reset(n, r, False, seed)
            if seed == 0:
                # Exercise the external capture reader on a synthetic image.
                ram = bytearray(n.cpu.mem_read(0, 4 << 20))
                snap = inspect(ram, reg.name[8:])
                require(
                    all(v["collected"] == 0 for v in snap["records"]), "reset snapshot"
                )
            if r["ps_entry"] != "-":
                reset(p, r, True, seed)
    print("32 N64 and 28 PS1 scoped reset checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("ps1", nargs="?")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    scheduler(rom)
    scheduler(read_rom(OUT / "mixed.z64"), trial_pool())
    if args.ps1:
        stages(rom, args.ps1)
