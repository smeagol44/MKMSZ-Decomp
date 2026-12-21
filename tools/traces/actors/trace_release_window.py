"""Conditional callback order at the last queue pop. No timer or CPU latency model."""
from collections import Counter

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.mips_const import UC_MIPS_REG_A1

from engine_contracts import Probe, STACK, phys
from layout import require
from traces.inventory.trace_inventory_isolation import (
    CURSOR, DISPATCH, MODE, PRESS_Z, QUEUE, SAVED_NEXT, SCHEDULER, STUBS, UP, chain,
)

LAST_POP = 0x80013140
CHECK_CURSOR = 0x80013198
CHECK_START = 0x80014FE8
GATE = 0x80014FC0
RELEASE = 0x80015428
SAVED_HEAD = 0x80111FC0


def callback(rom, p):
    # Isolate the callback registers and scratch stack. Mirror final shared
    # writes only. No execution of the display thread in the live emulator.
    tick = Probe(rom)
    tick.cpu.mem_write(0, bytes(p.cpu.mem_read(0, 0x400000)))
    shared = set()

    def written(cpu, access, address, size, value, user):
        start = phys(address)
        if not phys(STACK) - 0x1000 <= start < phys(STACK):
            shared.add((start, size))

    tick.cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    tick.run(0x80015950)
    for start, size in shared:
        p.cpu.mem_write(start, bytes(tick.cpu.mem_read(start, size)))


def trial(rom, sample, depth, cut):
    p = Probe(rom)
    p.cpu.mem_write(0, sample)
    p.put(0x802C1950, PRESS_Z | (UP | 0x100 if depth == 8 else 0), 2)
    p.run(0x800019F0, stubs=STUBS)
    pops = 0
    trace, handlers = [], []

    def observe(cpu, pc, *_):
        nonlocal pops
        if pc == LAST_POP:
            pops += 1
        if pops >= depth and pc == 0x8002830C:
            handlers.append(p.reg(UC_MIPS_REG_A1))
        if pops == depth:
            if len(trace) == cut:
                callback(rom, p)
            trace.append(pc)

    hook = p.cpu.hook_add(UC_HOOK_CODE, observe)
    try:
        p.run(0x800130F8, end=0x800131AC, stubs=STUBS, count=100000)
    finally:
        p.cpu.hook_del(hook)
    require(cut is None or len(trace) > cut, "did not observe requested instruction")
    saved = chain(p, SAVED_NEXT) if p.get(SAVED_HEAD) else []
    cursor = p.get(CURSOR)
    require(cursor in (QUEUE, QUEUE + 2), "unexpected queue length")
    pending = p.get(QUEUE, 2) if cursor != QUEUE else None
    state = (p.get(MODE, 2), p.get(SCHEDULER, 2), pending, len(saved))
    return trace, state, [h for h in handlers if h in (GATE, RELEASE)]


def measure(rom, sample, depth):
    require(depth in (1, 8), "unexpected overlap population")
    parked = 47 if depth == 1 else 31
    # Index the path with no intervening release before the gate load.
    trace, _, _ = trial(rom, sample, depth, None)
    lo = trace.index(CHECK_CURSOR) + 1
    hi = trace.index(CHECK_START)
    require(trace[:6] == list(range(LAST_POP, 0x80013158, 4)) and
            trace[lo] == 0x8001319C and trace[hi + 1] == 0x80014FEC and
            DISPATCH in trace[lo:hi], "unexpected drain or gate")
    totals = Counter()
    for cut in range(hi + 2):
        path, result, handlers = trial(rom, sample, depth, cut)
        require(path[:cut + 1] == trace[:cut + 1], "different path before release")
        if cut == 0:
            outcome, state, calls = "saved", (22, 1, None, parked + 1), [RELEASE, GATE]
        elif cut < 4:
            outcome, state, calls = "cursor replaced", (22, 1, None, parked), [GATE]
        elif cut == 4:
            outcome, state, calls = "slot replaced", (2, 0, None, 0), [RELEASE, RELEASE]
        elif cut < lo:
            outcome, state, calls = "release first", (22, 0, None, parked), [GATE, RELEASE]
        elif cut <= hi:
            outcome, state, calls = "pending", (22, 1, 11, parked), [GATE]
        else:
            outcome, state, calls = "gate closed", (2, 1, 11, 0), [GATE]
        require((result, handlers) == (state, calls),
                (cut, hex(trace[cut]), outcome, result, handlers))
        totals[outcome] += 1
    require(totals["pending"] == 266, "recheck the dispatch window")
    print("  Conditional instruction cuts", sum(totals.values()), dict(totals))
