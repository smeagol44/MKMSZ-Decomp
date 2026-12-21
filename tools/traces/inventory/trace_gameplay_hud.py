"""Bounded USA HUD traces. Read the stock frame bank in memory and stub callees."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_FP, UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_V0

from engine_contracts import ARGS, CURRENT, OBJECT, PARENT, Probe, STACK, phys
from layout import digest, read_rom, require, rows

PLAYER, OPPONENT = 0x80302000, 0x80303000
FRAME_BANK, NODE, BUFFER = 0x80320000, 0x80310000, 0x80380000
DECODE, INIT, PALETTE = 0x8000322C, 0x8001BF70, 0x8001C6D0
PEEK, SUBMIT, SETUP, DIGIT, WAIT = 0x8002018C, 0x8001EAE4, 0x8001CA68, 0x8001D474, 0x80028794
ARITY = {DECODE: 1, INIT: 4, PALETTE: 4, PEEK: 0, SUBMIT: 1, SETUP: 3, DIGIT: 4, WAIT: 1}


def trace(rom, bank, incoming, opponent):
    p = Probe(rom)
    p.cpu.mem_write(phys(FRAME_BANK), bank)
    p.reg(UC_MIPS_REG_FP, incoming)
    p.put(0x80291C10, FRAME_BANK)
    p.put(0x80112014, BUFFER)
    p.put(CURRENT, PARENT)
    p.put(0x802C1AC0, PLAYER)
    p.put(0x801AE548, OPPONENT if opponent else 0)
    p.put(OPPONENT + 0x6E0, OBJECT)
    p.put(OBJECT + 0x78, 8, 2)
    p.put(OPPONENT + 0x654, 332, 2)
    p.put(PLAYER + 0x654, 166 if opponent else 0, 2)
    p.put(PLAYER + 0x656, 165 if opponent else 0, 2)
    p.put(0x8010BCFC, 13 if opponent else 4)
    p.put(0x800A5FA2, 0, 2)

    events, frames, widths, nodes, resets = [], [], [], [], []

    def intercept(cpu, pc, size, data):
        if pc not in ARITY and pc != 0x8005C4E4:
            return
        if pc == 0x8005C4E4:
            resets.append(len(frames))
            return
        args = tuple(p.reg(r) for r in ARGS[:ARITY[pc]])
        events.append((pc, *args))
        if pc == PEEK:
            p.reg(UC_MIPS_REG_V0, NODE)
        elif pc == SUBMIT:
            nodes.append(bytes(cpu.mem_read(phys(NODE), 0x58)))
            require(p.get(NODE + 0x48, 2) == (2 if args[0] == 2 else 1), "node kind")
            if args[0] == 0:
                widths.append((p.get(NODE + 0x18, 2) - p.get(NODE + 8, 2)) & 0xFFFF)
        elif pc == WAIT and args[0] == 2:
            frames.append((p.get(PLAYER + 0x656, 2), tuple(widths)))
            widths.clear()
            if len(frames) == 12:
                cpu.emu_stop()
                return
        p.reg(UC_MIPS_REG_PC, p.reg(UC_MIPS_REG_RA))

    p.cpu.hook_add(UC_HOOK_CODE, intercept)
    p.cpu.emu_start(0x8005BFB0, 0x803FFFFC, count=60000)
    require(len(frames) == 12 and p.get(PARENT + 0x6D8, 2) == 0x12, "HUD iteration limit")
    require(events[0] == (PALETTE, 0x800B163C, 256, 0x90, 0), "palette")
    dims = [(12, 8, 18), (12, 8, 19), (12, 8, 20), (12, 5, 17), (32, 15, 21), (52, 6, 22)]
    require([e[1:] for e in events if e[0] == INIT] == [(BUFFER, *d) for d in dims], "textures")
    require([e[1] for e in events if e[0] == WAIT] == [4] + [2] * 12, "wait schedule")
    require(resets == ([0] if incoming == 0xFFFFFFF8 else []), "previous Y equality path")
    require([e[1] for e in events if e[0] == DIGIT] == [9 if opponent else 4] * 12, "lives")
    require(all(p.get(0x800A5F54 + i * 2, 2) in range(1, 0x8000) for i in range(30)), "max HP")
    for i, (ice, bars) in enumerate(frames, 1):
        expected = min(166, 165 + i // 5) if opponent else i // 5
        require(ice == expected, "Ice recharge")
        require(bars == ((100, 100, 100, 100, 47 if i < 5 else 48) if opponent else ()), "bars")

    require(len(nodes) == (27 if opponent else 12) * 12, "draw count")
    # Include all RAM outside the private activation record. Do this after
    # execution because a Unicorn MIPS store hook on a JAL delay slot can
    # replay the entry hook for its callee.
    state = (digest(p.cpu.mem_read(0, phys(STACK) - 0xB0)),
             digest(p.cpu.mem_read(phys(STACK), 0x400000 - phys(STACK))))

    # At exactly minus the height, the draw block branches to sleep
    # without a single call. This separate slice forces the equality case.
    before = len(events)
    p.put(STACK - 0xB0 + 0x4C, (-8 * 256) & 0xFFFFFFFF)
    p.run(0x8005C584, end=0x8005D9A8, count=20)
    require(len(events) == before, "visibility threshold")
    return events, nodes, state


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    row, = [r for r in rows("config/files.tsv") if r["id"] == "87"]
    require(row["flag"] == "0", "frame bank format")
    bank = rom[int(row["start"], 16):int(row["end"], 16)]
    for opponent in (False, True):
        reference = trace(rom, bank, 0, opponent)
        for fp in (0xFFFFFFF8, 0xFFFFFFF9, 0x7FFFFFFF, 0x80000000):
            require(trace(rom, bank, fp, opponent) == reference, "HUD outputs changed with fp")
    print("HUD passed 10 bounded traces of 12 frames and the hidden threshold check")


if __name__ == "__main__":
    main()
