"""Stock book dispatcher and panel texture lifetimes, without rendering.

Run python3 tools/run_trace.py panel_resources ROM from the repository root.
All writes go to the emulated machine. No media is exported.
"""
import sys
from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (
    UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2,
    UC_MIPS_REG_A3, UC_MIPS_REG_S3, UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0,
)

from engine_contracts import Probe, phys
from layout import read_rom, require
from packages import decode

BOOKS = 0x8009E94C
FLOOR, TOP, LIMIT = 0x801AE478, 0x800BF2FC, 0x80400000
SLOTS = 0x802E83F0 + 16 * 512
INPUT = 0x800BF2EE


# Initial and final horizontal offsets on book 10's two-strip panels.
OFFSETS = {3: (0, 117), 4: (117, 117), 5: (117, 60), 6: (60, 0), 7: (0, 145)}


def run(rom, mode, rewind, timeout=False):
    p = Probe(rom)
    book = p.get(BOOKS + 4 * mode)
    if not book:
        p.run(0x80023A98, args=[mode])
        return
    count = p.get(book + 4)
    times = [p.get(p.get(book + 8) + 32*i + 24) for i in range(count)]
    cases = {2**32 - t for t in times if t >= 2**31}
    require(cases <= set(range(1, 12)), 'unknown book case')
    strips = {i: 2**32-t for i, t in enumerate(times) if 2**32-t in (5, 6)}
    require(strips == ({3: 5, 4: 5, 5: 5, 6: 5, 7: 6} if mode == 10 else {}),
            (mode, strips))
    p.run(0x800663E0)  # stock hard reset of the separate file arena
    p.fill(SLOTS, 256 * 16, 0xFF)
    p.fill(0x80290600 + 8*0x140, 256 * 8, 0xA5)
    p.put(0x80112014, 0x80310000)  # scratch used by the file-size query
    pages, allocations, sources = [], [], set()
    peak = slots = 0
    revisited = set()
    live = set()
    returning = None
    base = None
    draws = 0

    def hook(uc, pc, *_):
        nonlocal returning, peak, slots, base, draws
        if pc == returning:
            slot = p.reg(UC_MIPS_REG_V0)
            require(512 <= slot < 768 and slot not in live, (mode, pages, slot))
            live.add(slot)
            slots = max(slots, len(live))
            allocations.append(slot)
            returning = None
            peak = max(peak, LIMIT - p.get(TOP))
        a, b, c = p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A1), p.reg(UC_MIPS_REG_A2)
        if pc == 0x80001530:  # direct DMA
            uc.mem_write(phys(b), rom[a:a+c])
        elif pc == 0x8007C5D0:  # compressed file
            uc.mem_write(phys(c), bytes(decode(rom[a:a+b])[0]))
        elif pc == 0x80023B54:  # file 5E installed
            base = p.get(FLOOR)
            require(base == 0x803AB570 and p.get(TOP) == LIMIT, 'package extent')
            require(all(p.get(SLOTS + i*16 + 12) == 0 for i in range(256)), 'occupied')
            require(all(p.get(0x80290600 + i*8 + 2, 2) == 0xFFFF
                        for i in range(0x140, 0x240)), 'palette handles occupied')
        elif pc == 0x80023CDC:
            pages.append(p.reg(UC_MIPS_REG_S3))
            draws = 0
            require(p.get(0x80111ECC) <= 0x80290990, 'file arena overflow')
        elif pc == 0x80024008:
            if timeout and pages[-1] in strips:
                require(draws == 1200, (pages[-1], draws))
            require(not live and p.get(TOP) == LIMIT, (mode, len(pages), 'leak'))
        elif pc == 0x8001C2B4:
            returning = p.reg(UC_MIPS_REG_RA)
        elif pc == 0x8001C424:
            live.remove(a)
        elif pc == 0x8001C528:
            sources.add(a)
        elif pc == 0x8001CA88:
            # Model only the palette request of the glyph routine.
            p.reg(UC_MIPS_REG_A0, p.get(p.reg(UC_MIPS_REG_SP) + 16) + 4)
            p.reg(UC_MIPS_REG_A1, 256)
            p.reg(UC_MIPS_REG_A2, 0)
            p.reg(UC_MIPS_REG_PC, 0x8001C528)
        elif pc == 0x80020384 and pages[-1] in strips:
            page = pages[-1]
            frame, side = divmod(draws, 2)
            start, stop = OFFSETS[page]
            offset = min(start + frame, stop) if start <= stop else max(start - frame, stop)
            x = 68 + 256 * side - offset
            require(len(live) == 2 and a == allocations[-2 + side] and a in live,
                    (page, draws, a))
            require(c == x % 2**32 and p.reg(UC_MIPS_REG_A3) == 25, (page, draws, c))
            if side:
                width = p.get(SLOTS + 16*(a - 512) + 8, 2)
                require(width == (44 if strips[page] == 5 else 72), (page, width))
            draws += 1
        elif pc == 0x80028794:  # advance by a fresh press after drawing
            page = pages[-1]
            if timeout and page in strips:
                p.put(INPUT, 0, 2)
            elif rewind and page not in revisited and 0 < times[page] < 2**31:
                revisited.add(page)
                p.put(INPUT, 1, 2)
            else:
                p.put(INPUT, (p.get(INPUT, 2) ^ 2) & 2, 2)

    for pc in (0x80001530, 0x8007C5D0, 0x80023B54, 0x80023CDC, 0x80024008,
               0x8001C2B4, 0x8001C424, 0x8001C528, 0x8001CA88, 0x80020384, 0x80028794):
        p.cpu.hook_add(UC_HOOK_CODE, hook, begin=pc, end=pc)
    # Capture only the instructions immediately after the texture calls.
    jal_acquire = (3 << 26) | ((0x8001C2B4 >> 2) & 0x03FFFFFF)
    for off in range(0x80020410, 0x80023E40, 4):
        if p.get(off) == jal_acquire:
            p.cpu.hook_add(UC_HOOK_CODE, hook, begin=off+8, end=off+8)
    p.run(0x80023A98, end=0x8002401C, args=[mode], stubs={
        0x80001530: 0, 0x8007C5D0: 0, 0x80000A48: 0, 0x8000322C: 0,
        0x8001D6EC: 0, 0x8001D7F0: 0, 0x8002018C: 0x80320000,
        0x80020384: 0, 0x8001EBB8: 0, 0x80028794: 0,
        0x8000D080: 0, 0x8001B928: 0, 0x800615D8: 0, 0x80080A88: 0,
    }, count=60000000 if timeout else 2000000)
    expected = []
    for i, time in enumerate(times):
        expected.append(i)
        if rewind and 0 < time < 2**31:
            if i:
                expected.append(i-1)
            expected.append(i)
    require(pages == expected and len(pages) <= len(allocations), (mode, pages, expected))
    # Even allocating every dynamic palette buffer once leaves room.
    require(0 < slots <= 3 and len(sources) <= 256 and not live, 'slot bound')
    require(base <= p.get(FLOOR) <= base + 256*512 < LIMIT - peak, 'byte bound')
    print(mode, len(pages), len(allocations), slots, len(sources), peak)
    return cases


if __name__ == '__main__':
    original = read_rom(sys.argv[1])
    for back in (False, True):
        seen = set()
        print('rewind', back)
        print('mode visits allocations slots palette_sources peak_bytes')
        for mode in range(27):
            seen.update(run(original, mode, back) or ())
        require(seen == set(range(1, 12)), 'incomplete switch coverage')
    print('book 10 with two-strip panels held to timeout')
    run(original, 10, False, timeout=True)
