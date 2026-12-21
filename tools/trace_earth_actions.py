"""Stock Earth action tests with real controller allocation under pressure.

The test sets synthetic player, bounds and geometry inputs. It intercepts
waits (no other controllers execute), sound, palette acquire and animation
advancement. Writable and protected low memory are separate fixtures.
"""
import argparse

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_CODE, UC_HOOK_MEM_WRITE,
                     UC_PROT_EXEC, UC_PROT_READ, UcError)
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_V0

from engine_contracts import (CONTROLLER_COUNT, CURRENT, FREE_CONTROLLER, OBJECT,
                              POOL, Probe, SENTINEL, STRIDE, phys)
from layout import read_rom, require

WAIT = 0x80028794
CLONE = 0x8002830C
CONTINUE = 0x80035578
CRUSH, DROP = 0x802F1BF4, 0x802F4478
SITES = {CRUSH: (0x802F1CB4, 0x802F1CD4), DROP: (0x802F4968, 0x802F4978)}


def fixture(rom, spare, player):
    p = Probe(rom, "overlay_earth")
    p.run(0x80028280, 0x800282F4)  # stop before the scheduler context save
    for i in range(65 - spare):
        node = p.run(CLONE, args=(1 if i == 0 else 0x15, WAIT))[0]
        require(node == POOL + i * STRIDE, "unexpected allocation order")
    require(p.get(SENTINEL) == node, "active head")
    p.put(CURRENT, POOL)
    p.put(0x802C1AC0, POOL)
    p.put(0x802E73DC, player)
    p.put(POOL + 0x6E0, player)
    p.put(POOL + 0x654, 100, 2)
    p.put(POOL + 0x700, 0x120000)
    p.put(POOL + 0x6B4, 0x100000)
    p.put(player + 0x2C, 0x28000)
    p.put(player + 0x30, 0x18000)
    p.put(player + 0x34, 19)
    p.put(player + 0x7C, player + 0x108)
    p.put(player + 0x10C, 48, 2)
    p.put(player + 0x10E, 85, 2)
    p.put(player + 0x114, 8, 2)
    p.put(player + 0x116, 21, 2)
    p.put(player + 0x98, 0x80340000)
    p.put(0x800C2568, 0x80350000)
    p.put(0x802E82B8, 0x80360000)
    return p


def action(rom, entry, success, protected, variant):
    site, store = SITES[entry]
    player = OBJECT + 0x200 * variant
    # Enabling the pulse controller can consume the *last* available slot
    # in the action itself, even after a predecessor has freed a controller.
    pulses = int(entry == CRUSH and variant)
    p = fixture(rom, int(success) + pulses, player)
    p.put(0x800A0318, pulses)
    p.put(player + 0x8C, 0x10 * variant, 2)
    p.put(0x802F5E34, 0)
    p.put(0x802F5E30, 0x28001)
    p.put(player + 0x14, 0x10000)
    require(p.get(site) == 0x0C00A0C3, "clone JAL")
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC | UC_PROT_READ)
    writes, waits, bases, counts = [], [], [], []

    def observe(cpu, pc, *_):
        if pc == site:
            bases.append(p.get(FREE_CONTROLLER))
        elif pc == store:
            counts.append((p.reg(UC_MIPS_REG_V0), p.get(CONTROLLER_COUNT, 2)))
        elif pc == WAIT:
            waits.append(p.reg(UC_MIPS_REG_A0))
            if entry == DROP:
                # Supply travel at the two waits, then let the nested
                # 4 x 8 tick loop run with no simulated motion.
                if len(waits) == 1:
                    require(p.get(player + 0x2C) == 0x28001 and
                            p.get(player + 0x14) == 0, "crossing clamp")
                    p.put(player + 0x30, 100000)
                elif len(waits) == 2:
                    p.put(player + 0x30, (-40000) & 0xFFFFFFFF)

    def write(cpu, access, addr, size, value, _):
        pc = p.reg(UC_MIPS_REG_PC)
        if site + 8 <= pc <= store or phys(addr) < 0x1000:
            writes.append((pc, phys(addr), size, value & 0xFFFFFFFF))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    p.cpu.hook_add(UC_HOOK_MEM_WRITE, write)
    stubs = {WAIT: 0, 0x80064FA4: 0x31, 0x80064C18: 0, 0x8003174C: 0,
             0x800304C0: 0, 0x8001C528: 0x141 if variant else 0}
    try:
        p.run(entry, CONTINUE, stubs=stubs)
    except UcError as exc:
        if not protected or exc.errno != UC_ERR_WRITE_PROT:
            raise
    else:
        require(not protected, "expected synthetic write protection")
    base = POOL + 64 * STRIDE if success else 0
    require(bases == [base] and counts == [(base, 65)], (bases, counts))
    require(writes == [(store, phys(base) + 0x6E0, 4, player)], writes)
    require(p.get(FREE_CONTROLLER) == 0, "unexpected remaining slot")
    if success:
        require(p.get(POOL) == base and p.get(base + 8) == 0x800604CC and
                p.get(base + 0x708) == (25 if entry == CRUSH else 18),
                "inserted burst controller")
    else:
        require(p.get(POOL) == (POOL + 64 * STRIDE if pulses else 0),
                "unexpected successor")
    if entry == CRUSH:
        require(waits == ([] if protected else [60]), waits)
        require(p.get(POOL + 0x654, 2) == (100 if protected else 0), "health order")
        if not protected:
            require(p.get(0x800C11A0) == 0x100000, "floor fallback")
    if entry == DROP:
        require(waits == [1] * (2 if protected else 34), waits)
        require(p.get(POOL + 0x654, 2) == 0 and p.get(POOL + 0x6AA, 2) == 0x502,
                "drop action state")
        require(p.get(player + 0x9E, 2) == (0xC1 if variant else 0), "palette route")
    if not protected:
        require(p.get(base + 0x6E0) == player, "actor publication")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    for entry in SITES:
        for variant in (0, 1):
            for success, protected in ((True, False), (False, False), (False, True)):
                action(rom, entry, success, protected, variant)
        print(f"Earth {entry:08X}: six controller pressure cases passed")
