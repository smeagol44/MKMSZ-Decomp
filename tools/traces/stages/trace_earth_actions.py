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
from layout import BASE, read_rom, require
from traces.stages.trace_prison_intro import payload

WAIT = 0x80028794
CLONE = 0x8002830C
CONTINUE = 0x80035578
CRUSH, DROP, PLATFORM = 0x802F1BF4, 0x802F4478, 0x802F2F94
SITES = {CRUSH: (0x802F1CB4, 0x802F1CD4), DROP: (0x802F4968, 0x802F4978),
         PLATFORM: (0x802F3574, 0x802F3598)}


def fixture(rom, spare, player):
    p = Probe(rom, "overlay_earth")
    p.cpu.mem_write(phys(BASE), bytes(payload(rom, "9C")))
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
    p.put(0x80111FF8, 0x80380000)
    p.put(0x801114F4, 0x803A0000)
    p.put(POOL + 0x638, 0x803B0000)
    return p


def platform_records(p):
    records = (0x802F59CC, 0x802F5A0C, 0x802F5A4C, 0x802F5A84,
               0x802F5AC4, 0x802F5AFC, 0x802F5B3C, 0x802F5B7C,
               0x802F5BBC, 0x802F5BF4)
    launches = [r for r in records if not p.get(r)]
    require(launches == [0x802F5A4C, 0x802F5AC4, 0x802F5BBC, 0x802F5BF4],
            "player launch records")
    require([r for r in launches if p.get(r + 44)] == [0x802F5A4C],
            "burst-capable record")
    return launches


def landing(rom):
    for record in platform_records(fixture(rom, 1, OBJECT)):
        p = fixture(rom, 3, OBJECT)
        p.put(POOL + 0x714, record)
        p.put(POOL + 0x6B4, 0)
        p.put(0x80380000 + 72 * p.get(record + 12) + 44, 0x280)
        p.put(0x802F5E40, 0)
        p.put(0x803B0000, 0x8000, 2)
        p.put(OBJECT + 0x14, (-0x60000) & 0xFFFFFFFF)
        speeds = []

        def sample(cpu, pc, *_):
            if pc == 0x8003174C:
                speeds.append(p.get(OBJECT + 0x14))

        p.cpu.hook_add(UC_HOOK_CODE, sample)
        p.run(PLATFORM, 0x800328FC, stubs={WAIT: 0, 0x800304C0: 0, 0x8003174C: 0,
                                          0x800320A4: 0})
        require(speeds == [0xFFFA0000], "negative velocity clamp")
        require(not p.get(POOL + 0x6B2, 2) and not p.get(OBJECT + 0x30), "landing")
        if record == 0x802F5BF4:
            require(p.get(0x802C18F8, 2) == 8 and p.get(p.get(POOL) + 8) == 0x80062D60,
                    "selector and pickup launch")


def action(rom, entry, success, protected, variant):
    site, store = SITES[entry]
    player = OBJECT + 0x200 * variant
    # Enabling the pulse controller can consume the *last* available slot
    # in the action itself, even after a predecessor has freed a controller.
    pulses = int(entry == CRUSH and variant)
    p = fixture(rom, int(success) + pulses + (entry == PLATFORM), player)
    if entry == PLATFORM:
        record = platform_records(p)[0]
        p.put(POOL + 0x714, record)
        p.put(0x802F5E40, variant)
        p.put(0x80380000 + 72 * p.get(record + 12) + 44, 0x280 - 51 + variant)
        p.put(0x801AE580 + 4, 1, 1)
        require(p.get(store - 4) == 0x0C00CB35, "install_action delay slot")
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
        p.run(entry, 0x80032CE8 if entry == PLATFORM else CONTINUE, stubs=stubs)
        if entry == PLATFORM:
            # Finish installation with a synthetic return address.
            p.run(0x80032CE8)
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
        require(p.get(POOL) == (POOL + 64 * STRIDE if pulses or entry == PLATFORM else 0),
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
    if entry == PLATFORM:
        require(waits == [1] and p.get(POOL + 0x654, 2) == 0 and
                p.get(0x801AE584, 1) == 0, "floor disabled before publication")
        require(p.get(POOL + 8) == (WAIT if protected else 0x802F1ED8),
                "store precedes reset")
        monk = p.get(base) if success else p.get(POOL)
        require(p.get(monk + 8) == 0x802F029C, "single encounter launch")
    if not protected:
        require(p.get(base + 0x6E0) == player, "actor publication")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    landing(rom)
    print("Earth 802F2F94: four platform landing paths passed")
    for entry in SITES:
        for variant in (0, 1):
            for success, protected in ((True, False), (False, False), (False, True)):
                action(rom, entry, success, protected, variant)
        print(f"Earth {entry:08X}: six controller pressure cases passed")
