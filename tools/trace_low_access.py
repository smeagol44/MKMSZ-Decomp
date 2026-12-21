"""Bound the stock handling of a low-address memory attempt on N64.

Audits all mapped CPU words and the startup sequence. The exception probes
supply CP0 results. They exercise the resident decision and queue paths,
without assuming which (if any) virtual addresses actually translate.
"""
import argparse
import struct

from unicorn.mips_const import UC_MIPS_REG_K0, UC_MIPS_REG_T0, UC_MIPS_REG_T2

from engine_contracts import Probe
from layout import layout, read_rom, require


EVENT_CALLS = {
    # osSetEventMesg call: (immediate a0 producer, event)
    0x8000072C: (0x80000724, 14), 0x8000073C: (0x80000734, 4),
    0x8000074C: (0x80000744, 9), 0x800018F0: (0x800018E8, 5),
    0x8008A928: (0x8008A8E4, 7), 0x8008A938: (0x8008A930, 3),
    0x8008D798: (0x8008D78C, 8),
}


def init(rom):
    p = Probe(rom)
    tlb, events = [], []
    for r in layout()[0]:
        if r.role not in ("cpu", "asm") and r.name != "ipl3":
            continue
        for i, (w,) in enumerate(struct.iter_unpack(">I", rom[r.start:r.end])):
            if w & 0xFFE0003F in (0x42000002, 0x42000006):  # TLBWI or TLBWR
                tlb.append((r.name, r.vma + 4*i))
            if w in (0x0C023D14, 0x08023D14):  # JAL/J 8008F450
                events.append((r.name, r.vma + 4*i))
    require(tlb == [("global", 0x80096858)], tlb)
    require(events == [("global", addr) for addr in EVENT_CALLS], events)
    for pc, (producer, event) in EVENT_CALLS.items():
        require(p.get(producer) == 0x24040000 + event, hex(pc))
    # Check entry -> osInitialize -> TLB writer, the index, virtual page,
    # page mask and indexed write. No claim about the other 31 slots.
    for pc, word in ((0x80000458, 0x0C023B94), (0x8008EF74, 0x0C025A08),
                     (0x80096824, 0x2409001F), (0x80096828, 0x40890000),
                     (0x8009682C, 0x40802800), (0x80096834, 0x3C09C000),
                     (0x80096838, 0x40895000), (0x80096858, 0x42000002)):
        require(p.get(pc) == word, ("TLB", hex(pc), hex(p.get(pc))))
    # Execute the vector copies, excluding cache operations and CP0 writes.
    p.run(0x8008EEB8, 0x8008EF5C)
    for address in (0, 0x80, 0x100, 0x180):
        require(p.get(address, 16) == p.get(0x80095DD0, 16), hex(address))
        p.run(0x80000000 + address, 0x80095DE0)
        require(p.reg(UC_MIPS_REG_K0) == 0x80095DE0, "vector target")
    print("Startup and mapped CPU scan: one indexed TLB write, four vectors,"
          " seven direct event calls, none for event 12")


def exception(rom, code, delay):
    p = Probe(rom)
    thread, ready = 0x80301000, 0x80302000
    fault = 0x800A8FF4
    cause = (code << 2) | (0x80000000 if delay else 0)
    # Use an example Earth store or a delay-slot store. The EPC word for
    # a delay slot identifies the branch, not the memory instruction.
    epc = 0x802F3594 if delay else 0x802F1CD4
    bad_vaddr = 0x6E0
    p.put(0x800A8FF0, thread)
    p.put(0x800A8FE8, ready)
    p.put(thread + 0x10, 4, 2)
    p.put(0x802E7D80, 0)  # empty fault-event queue slot
    p.reg(UC_MIPS_REG_K0, thread)
    # Split around mfc0 EPC, Cause and BadVaddr. No machine exception
    # delivery is modeled. No FPU state is present in this fixture.
    for pc, word in ((0x80095F50, 0x40087000), (0x80095FB0, 0x40086800),
                     (0x8009632C, 0x400A4000)):
        require(p.get(pc) == word, ("CP0", hex(pc)))
    p.reg(UC_MIPS_REG_T0, epc)
    p.run(0x80095F54, 0x80095FB0)
    p.reg(UC_MIPS_REG_T0, cause)
    p.run(0x80095FB4, 0x8009632C)
    p.reg(UC_MIPS_REG_T2, bad_vaddr)
    p.run(0x80096330, 0x800965B4)
    require(p.get(fault) == thread and p.get(thread + 0x10, 2) == 1 and
            p.get(thread + 0x12, 2) == 2, "fault state")
    require([p.get(thread + off) for off in (0x11C, 0x120, 0x124)] ==
            [epc, cause, bad_vaddr], "saved exception")
    require(p.get(0x800A8FF0) == ready and p.get(ready + 0x10, 2) == 4 and
            p.get(0x800A8FE8) == 0, "ready thread dispatched")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    init(rom)
    for code in (1, 2, 3):  # modification, load miss, store miss
        for delay in (False, True):
            exception(rom, code, delay)
    print("Six supplied CP0 cases: fault state recorded and next thread selected")
