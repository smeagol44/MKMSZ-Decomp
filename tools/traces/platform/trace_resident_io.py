"""Check the stock diagnostic ABI and MMIO order using private Unicorn memory."""
import argparse
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_MEM_READ
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2

from engine_contracts import Probe, STACK, phys
from layout import DELTA, read_rom, require, rows
from workpkg import tail_references

SP, SI, PI = 0x04040000, 0x04800000, 0x04600000
PIF, CART, DEVICE = 0x1FC007C0, 0x10000000, 0x15000000
BUFFER, OUT, HANDLE = 0x80300000, 0x80300100, 0x80300200
FLUSH, INVALIDATE = 0x8008EBF0, 0x8008E980
DIAGNOSTIC = 0x8008FB70


def check_contract(rom):
    entries = {DIAGNOSTIC, 0x8008A500, 0x80092F20, 0x80093140, 0x800931D0, 0x80093240, 0x80095100, 0x80095290}
    entries.update((0x80093130, 0x80093300, 0x80093354, 0x800933C0, 0x80095330))
    entries.update((0x800895D0, 0x8008A850, 0x8008B220, 0x8008B36C, 0x8008B600, 0x8008B6B4))
    entries.update((0x8008B430, 0x8008CFD0, 0x8008D160, 0x8008D2F0))
    entries.update((0x800936D4, 0x80093AA0))
    entries.update((0x8008CB60, 0x8008CED0))
    entries.add(0x8008C260)
    sdk = [(int(r["start"], 16), int(r["size"])) for file in Path("config").glob("sdk*.tsv")
           for r in rows(file)]
    for r in rows("config/functions.tsv"):
        lo, hi = int(r["start"], 16), int(r["end"], 16)
        if r["scope"] == "global" and lo in entries:
            require(all(hi <= start or start + size <= lo for start, size in sdk), "SDK overlap")
            entries.remove(lo)
    require(not entries, "missing local entry")

    hits = tail_references(rom, "global", DIAGNOSTIC, DIAGNOSTIC + 8)
    expected = {0x80089464, 0x80091064, 0x80091088, 0x80091660, 0x8009219C, 0x80092D6C,
                0x80092F60, 0x80092F84, 0x80092FA8, 0x80093170, 0x80093190, 0x80093200,
                0x80093270, 0x8009512C, 0x800952C4}
    require(len(hits) == len(expected) and all(h.endswith("transfer to 8008FB70") for h in hits)
            and {int(h.split()[1], 16) for h in hits} == expected,
            "unexpected diagnostic reference")
    for hit in hits:
        pc = int(hit.split()[1], 16)
        hi0, lo0, hi1, lo1, call, line = struct.unpack_from(">6I", rom, pc - DELTA - 16)
        require(hi0 == 0x3C04800B and hi1 == 0x3C05800B and lo0 >> 16 == 0x2484 and
                lo1 >> 16 == 0x24A5 and call == 0x0C023EDC and line >> 16 == 0x2406 and
                0 < line & 65535 < 0x8000, "diagnostic arguments")
        start = 0x800B0000 + (lo0 & 65535) - DELTA
        require((lo1 & 65535) == (lo0 & 65535) + 4 and rom[start + 2] == 0 and
                rom[start + 4:start + 36].split(b"\0")[0].endswith(b".c"), "diagnostic strings")


def check_queue(p):
    # Only the queue initializer runs here. Stub the OS send and receive
    # operations to check how this caller uses the single access token.
    send, receive = 0x8008F320, 0x8008F1A0
    queue, slot, ready = 0x802ECE00, 0x800BF270, 0x800A9330
    calls = []

    def record(uc, pc, *_):
        if pc in (send, receive):
            calls.append((pc, p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A1), p.reg(UC_MIPS_REG_A2)))

    hook = p.cpu.hook_add(UC_HOOK_CODE, record)
    try:
        for pc in (0x80093300, 0x80093354, 0x80093354, 0x800933C0):
            if pc == 0x80093354 and len(calls) == 1:
                p.put(ready, 0)
            p.run(pc, stubs={send: 0, receive: 0})
            require(p.get(ready) == 1 and p.get(queue + 16) == 1 and p.get(queue + 20) == slot,
                    "SI queue initialization")
    finally:
        p.cpu.hook_del(hook)
    release = (send, queue, 0, 0)
    acquire = (receive, queue, STACK - 16, 1)
    require(calls == [release, release, acquire, acquire, release], "SI queue calls")
    require(p.run(0x80093130)[0] == p.get(0x800A9320) == 0x800A92C0, "VI context")


def check_audio(p):
    # AI registers are RAM. A full FIFO must still update the carry byte.
    ai, flag = 0x04500000, 0x800A8220
    p.cpu.mem_map(ai, 4096)
    events = []

    def access(cpu, kind, addr, size, value, _):
        if kind == UC_MEM_READ:
            events.append(("read", addr, size))
        else:
            events.append(("write", addr, size, value))

    p.cpu.hook_add(UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, access, begin=ai, end=ai + 15)
    # A write hook on the carry store in the jump delay slot at
    # 8008A544 disrupts the next JAL in Unicorn. Sample at busy entry.
    p.cpu.hook_add(UC_HOOK_CODE, lambda *_: events.append(("carry", p.get(flag, 1))),
                   begin=0x80092E90, end=0x80092E90)
    p.cpu.hook_add(UC_HOOK_CODE, lambda *_: events.append(("translate", p.reg(UC_MIPS_REG_A0))),
                   begin=0x8008FAC0, end=0x8008FAC0)
    require(p.get(flag, 1) == 0, "initial AI carry")
    # Each group leaves the flag clear for the next one. The first sample
    # address and length end on the boundary. The last one just misses it.
    for full in (0, 1):
        for address, size, old, new in ((BUFFER, 8192, 0, 1), (BUFFER + 0x4000, 8192, 1, 1),
                                        (BUFFER, 8184, 1, 0), (BUFFER, 8200, 0, 0)):
            events.clear()
            p.put(ai + 12, (full << 31) | 0x40000000)
            result = p.run(0x8008A500, args=(address, size))[0]
            expected = [("carry", new), ("read", ai + 12, 4)]
            if not full:
                adjusted = address - old * 8192
                expected.extend([("translate", adjusted), ("write", ai, 4, phys(adjusted)),
                                 ("write", ai + 4, 4, size)])
            require(events == expected and result == full * 0xFFFFFFFF and p.get(flag, 1) == new,
                    ("AI transfer", full, address, size, events))


def check_io(p):
    # RAM substitutes for device registers. No external devices or OS run.
    for address in (SP, SI, PI, PIF & ~4095, CART, DEVICE):
        p.cpu.mem_map(address, 4096)
    events = []

    def accesses(uc, kind, address, size, value, _):
        require(size == 4, "word access")
        if kind == UC_MEM_READ:
            events.append(("read", address))
            if address == PI + 16 and len(events) == 3:
                p.put(address, 0)
        else:
            events.append(("write", address, value))

    def cache(uc, address, *_):
        if address == 0x8008FAC0:
            events.append(("translate", p.reg(UC_MIPS_REG_A0), p.get(SP)))
        if address in (FLUSH, INVALIDATE):
            events.append(("cache", address, p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A1)))

    # Hooking the SP base store in a JAL delay slot replays the callee
    # prologue on Unicorn. Check that one at the address conversion instead.
    p.cpu.hook_add(UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, accesses, begin=SP + 4, end=0x1FFFFFFF)
    p.cpu.hook_add(UC_HOOK_CODE, cache)

    def run(pc, args, expected, result=0):
        events.clear()
        code = p.run(pc, args=args, stubs={FLUSH: 0, INVALIDATE: 0})[0]
        require(code == result and events == expected, (hex(pc), code, events))

    for direction in (0, 1):
        sp_args = (direction, 0x04000FC0, BUFFER, 64)
        p.put(SP, 0)
        p.put(SP + 16, 4)
        run(0x80092F20, sp_args, [("read", SP + 16)], 0xFFFFFFFF)
        require(p.get(SP) == 0, "busy SP")
        p.put(SP + 16, 0)
        run(0x80092F20, sp_args, [("read", SP + 16), ("translate", BUFFER, sp_args[1]),
                                  ("write", SP + 4, phys(BUFFER)),
                                  ("write", SP + (8 if direction else 12), 63)])
        p.put(SI + 24, 1)
        for pc, args in ((0x80093240, (direction, BUFFER)), (0x80093140, (PIF, OUT)),
                         (0x800931D0, (PIF, 0xFFFF))):
            run(pc, args, [("read", SI + 24)], 0xFFFFFFFF)
        p.put(SI + 24, 0)
        transfers = [("translate", BUFFER, sp_args[1]), ("write", SI, phys(BUFFER)),
                     ("write", SI + (16 if direction else 4), PIF)]
        transfers.insert(0 if direction else 3, ("cache", FLUSH if direction else INVALIDATE, BUFFER, 64))
        run(0x80093240, (direction, BUFFER), [("read", SI + 24), *transfers])

    run(0x800931D0, (PIF, 42), [("read", SI + 24), ("write", PIF, 42)])
    run(0x80093140, (PIF, OUT), [("read", SI + 24), ("read", PIF)])
    require(p.get(OUT) == 42, "SI read-back")
    for pc, base, args in ((0x80095100, CART, (4, OUT)), (0x80095290, DEVICE, (HANDLE, 4, OUT))):
        p.put(0x80000308, CART)
        p.put(HANDLE + 12, DEVICE)
        p.put(base + 4, pc)
        p.put(PI + 16, 3)
        run(pc, args, [("read", PI + 16)] * 3 + [("read", base + 4)])
        require(p.get(OUT) == pc, "PI read-back")
    p.put(PI + 16, 3)
    run(0x80095330, (HANDLE, 8, 42), [("read", PI + 16)] * 3 + [("write", DEVICE + 8, 42)])
    require(p.get(DEVICE + 8) == 42, "PI device write")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    check_contract(rom)
    check_queue(Probe(rom))
    check_audio(Probe(rom))
    check_io(Probe(rom))
    print("Stock diagnostic references, busy exits, cache calls and volatile I/O order passed")
