"""Check 80002DC8 on its fifteen stock input tables with upload calls stubbed."""
import argparse
from struct import unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_S0, UC_MIPS_REG_SP

from engine_contracts import ARGS, Probe, STACK, phys
from layout import read_rom, require, rows
from packages import decode

# File 7E or 85 at 8000E9AC depends on the stage selector.
FILES = set("2B 34 39 40 47 4D 5D 5E 5F 64 6E 73 79 7E 85".split())
BASE = 0x80300000
MODE, PALETTE = 0x8009A5F0, 0x8009A5E0
SAVED = 3
ARITY = {0x8001C1FC: 7, 0x8001C058: 7, 0x8001C6D0: 4,
         0x8001C250: 6, 0x8001C0AC: 6, 0x80000A48: 1}


def expected(data, stage, selector):
    calls = []
    mode = 0 if stage == 5 else SAVED if stage == 2 else 2

    def record(pc, *args):
        calls.append((pc, mode, 1, tuple(x & 0xFFFFFFFF for x in args)))

    images, palettes = unpack_from(">ii", data)
    require(images > 0 and palettes >= 0, "incoming s0 or negative count")
    pos = 8
    last = 0
    for _ in range(images):
        flags, w, h, slot = unpack_from(">Ihhh", data, pos)
        pos += 12
        packed = flags >> 31
        if 0x200 <= slot < 0x2BC:
            last = slot
        record(0x8001C1FC if packed else 0x8001C058, BASE + pos, w, h, slot,
               flags & 1023, (flags >> 10) & 1023, (flags >> 20) & 255)
        size = (((w & 255) or 256) >> packed) * h
        require(size >= 0, "negative image length")
        pos += 2 * (size // 2 + bool(size & (1 if packed else 3)))
        pos = (pos + 3) & ~3
    for _ in range(palettes):
        count, slot = unpack_from(">hh", data, pos)
        require(count >= 0, "negative palette length")
        record(0x8001C6D0, BASE + pos + 4, count, slot, 0)
        pos += 4 + count * 2
    slots, = unpack_from(">i", data, pos)
    require(pos % 4 == 0 and slots >= 0 and pos + 4 + slots * 14 == len(data),
            "slot alignment or extent")
    mode = 0 if stage == 2 and selector == 6 else SAVED
    for i in range(slots):
        slot, w, h, a, b, c, flag = unpack_from(">7h", data, pos + 4 + i * 14)
        record(0x8001C250 if flag else 0x8001C0AC, w, h, slot, a, b, c)
    record(0x80000A48, 0)
    return calls, last


def verify(rom):
    p = Probe(rom)
    observed = []

    def capture(cpu, pc, *unused):
        count = ARITY[pc]
        args = [p.reg(r) for r in ARGS[:count]]
        args.extend(p.get(p.reg(UC_MIPS_REG_SP) + i * 4) for i in range(4, count))
        observed.append((pc, p.get(MODE), p.get(PALETTE), tuple(args)))

    for pc in ARITY:
        p.cpu.hook_add(UC_HOOK_CODE, capture, begin=pc, end=pc)
    pending = FILES.copy()
    total = 0
    for r in rows("config/files.tsv"):
        key = r["id"]
        if key not in pending:
            continue
        data = decode(rom[int(r["start"], 16):int(r["end"], 16)])[0]
        require(BASE + len(data) < STACK - 0x48, key)
        p.cpu.mem_write(phys(BASE), bytes(data))
        for stage, selector in ((5, 0), (2, 6), (2, 0), (1, 0)):
            want, last = expected(data, stage, selector)
            observed.clear()
            p.put(0x8009A910, stage)
            p.put(0x802C18F8, selector, 2)
            p.put(MODE, SAVED)
            p.put(0x801114A4, 0xFFFFFFFF)
            p.put(0x802E82A8, 0xFFFFFFFF)
            p.reg(UC_MIPS_REG_S0, 0xDEAD0000 | selector)
            p.run(0x80002DC8, args=(BASE,), stubs=dict.fromkeys(ARITY, 0), count=100000)
            require(observed == want, (key, stage, selector, "ordered calls"))
            require(p.get(0x801114A4) == last and not p.get(0x802E82A8), "state")
            require(p.get(MODE) == SAVED and not p.get(PALETTE), "mode restoration")
            require(p.reg(UC_MIPS_REG_SP) == STACK and
                    p.reg(UC_MIPS_REG_S0) == (0xDEAD0000 | selector), "saved state")
            total += len(want)
        pending.remove(key)
    require(not pending, pending)
    print(len(FILES), "tables, four stage/selector settings each,", total, "calls checked")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    verify(read_rom(parser.parse_args().rom))
