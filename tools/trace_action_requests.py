"""Bound the direct producers of the unguarded player dispatch. Run after make census."""
import argparse
import struct
from collections import Counter, defaultdict, deque

from behavior import Machine
from pickup_timing import PS1
from ports import load_ps
from midway_archive import inputs, load, words
from census import signed, transfer, unpack
from divergence import effects
from engine_contracts import CURRENT, Probe, STACK
from layout import DELTA, OUT, layout, read_rom, require, rows
from trace_input_history import (ACTORS, BUTTONS, DISPATCH, HISTORY_PROCESS, REMOVE,
                                 SIDES, wrapper_arguments)
from unicorn.mips_const import UC_MIPS_REG_GP, UC_MIPS_REG_PC, UC_MIPS_REG_SP

SELECT = 0x8002B05C
ACTION = 0x80028F3C
VECTOR = 0x8009FA18
MAPS = tuple(range(0x8009F988, VECTOR, 24))
UNKNOWN = frozenset({None})


def update(state, word):
    """Track sets of immediate constants. Kill rather than guess unsupported results."""
    rs, rt, op = word >> 21 & 31, word >> 16 & 31, word >> 26
    result = state.copy()
    for reg in effects(word)[1]:
        result.pop(reg, None)
    if rt and op == 15:
        result[rt] = frozenset({(word << 16) & 0xFFFFFFFF})
    if rt and op == 9 and rs in state:
        result[rt] = frozenset((v + signed(word)) & 0xFFFFFFFF for v in state[rs])
    return result


def propagate(code, entry, cases):
    """Use one state per instruction before execution, including both branch outcomes.

    Execute a delay slot on the relevant edge, independently of any jumps
    directly to that instruction. A missing key means an unknown value.
    """
    before, todo = {entry: {0: frozenset({0})}}, deque([entry])
    maps, stores = {}, {}

    def send(pc, state):
        if pc not in code:
            return
        if pc in before:
            prior = before[pc]
            state = {r: prior[r] | state[r] for r in prior.keys() & state.keys()
                     if len(prior[r] | state[r]) <= 8}
            if state == prior:
                return
        before[pc] = state
        todo.append(pc)

    def step(pc, state):
        w = code[pc]
        if w >> 26 == 41 and signed(w) == 0x6DC:
            stores[pc] = stores.get(pc, frozenset()) | state.get(w >> 16 & 31, UNKNOWN)
        return update(state, w)

    while todo:
        pc = todo.popleft()
        state = step(pc, before[pc])
        flow = transfer(pc, code[pc])
        if not flow:
            send(pc + 4, state)
            continue
        kind, target, delay, cont = flow
        if delay == "none":
            continue
        require(not transfer(pc + 4, code[pc + 4]), "nested delay slot")
        taken = step(pc + 4, state)
        if kind in ("branch", "jump"):
            send(target, taken)
        elif kind == "jr":
            for dest in cases.get(pc, ()):
                send(dest, taken)
        elif kind in ("call", "jalr", "bal"):
            if target == SELECT:
                maps[pc] = taken.get(5, UNKNOWN)
            # Returning o32 callees preserve s0-s7 and fp. Drop all other nonzero GPRs.
            send(pc + 8, {k: v for k, v in taken.items() if not k or 16 <= k <= 23 or k == 30})
            continue
        if cont:
            send(pc + 8, taken if delay == "always" else state)
    return maps, stores


def direct(rom):
    """Require complete coverage of the selected immediate-offset sites in all banks."""
    intervals = list(rows(OUT / "entries.tsv"))
    cases = defaultdict(list)
    for edge in rows(OUT / "flow.tsv"):
        if edge["kind"] == "case":
            cases[edge["scope"], int(edge["site"], 16)].append(int(edge["target"], 16))
    maps, stores, dispatch = {}, {}, set()
    for region in layout()[0]:
        if region.role != "cpu":
            continue
        scope = region.name
        code = unpack(rom, region.start, region.end, region.vma)
        wanted = set()
        for pc, w in code.items():
            op = w >> 26
            if op == 3 and transfer(pc, w)[1] in (SELECT, DISPATCH):
                if transfer(pc, w)[1] == DISPATCH:
                    dispatch.add((scope, pc))
                else:
                    wanted.add(pc)
            if op == 41 and signed(w) == 0x6DC:
                wanted.add(pc)
            if op in (40, 42, 43, 44, 45, 46, 56, 57, 60, 61, 63):
                require(signed(w) not in (0x6DC, 0x6DD), "other direct request store")
                if op in (44, 45, 60, 61, 63):
                    require(signed(w) != 0x6D8, "wide store across request")
        for row in intervals:
            if row["scope"] != scope:
                continue
            spans = [tuple(int(x, 16) for x in span.split("-")) for span in row["ranges"].split(",")]
            if not any(a <= pc < b for a, b in spans for pc in wanted):
                continue
            body = {p: code[p] for a, b in spans for p in range(a, b, 4)}
            require(not int(row["shared_bytes"]), row)
            require(int(row["open_edges"]) == sum(1 for w in body.values()
                    if w >> 26 == 0 and w & 63 == 9 and w >> 11 & 31), "open edge other than JALR")
            selected, requests = propagate(body, int(row["entry"], 16),
                                           {p: cases[scope, p] for p in body if (scope, p) in cases})
            for results, found in ((maps, selected), (stores, requests)):
                for site, values in found.items():
                    require((scope, site) not in results, "duplicate site")
                    results[scope, site] = values
        require(wanted == {pc for bank, pc in maps.keys() | stores.keys() if bank == scope}, scope)
    return maps, stores, dispatch


def compare_ps1(p, path):
    # Use the same isolated synthetic GP convention as the timed pickup probe.
    guest = Machine(load_ps(path)[0], True)
    cpu = guest.cpu
    cpu.reg_write(UC_MIPS_REG_GP, 0x801A0000)
    guest.write(PS1.current - 0x80000000, [0x80180000])
    maps = struct.unpack("<72H", cpu.mem_read(0xACB80, 144))
    require(maps == tuple(p.get(MAPS[0] + 2 * i, 2) for i in range(72)), "PS1 request maps")
    vector = guest.read(0xACC10, 25)
    require(len(set(vector)) == 25 and all(0x8003A6E4 <= t < 0x8003CBD0 for t in vector),
            "PS1 case boundaries")
    require(sorted(range(25), key=vector.__getitem__) ==
            sorted(range(25), key=lambda i: p.get(VECTOR + 4 * i)), "case order")
    for i, dest in enumerate(vector):
        cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
        cpu.mem_write(0x1803DC, struct.pack("<H", i))
        cpu.emu_start(PS1.dispatch, dest, count=45)
        require(cpu.reg_read(UC_MIPS_REG_PC) == dest and cpu.mem_read(0x1803DC, 2) == bytes(2),
                "PS1 request consumption")
    print("PS1 agrees on 72 map values, case order and 25 dispatch probes")


def compare_trilogy(rom, trilogy):
    """Check an analogous routine with a different bound. The peer is a hypothesis."""
    procedures, _ = load(inputs(trilogy))
    peer = procedures[0x8003C2AC]
    require(peer.obj == "MKJOY.O" and peer.size == 3880, "unexpected procedure")
    # Unsigned load, clear, unsigned comparison, branch, indexed jump.
    load_req, clear, test, guard, shift, _, _, _, jump = peer.code[28:37]
    require(load_req >> 26 == 37 and clear >> 26 == 41 and not (clear >> 16 & 31)
            and signed(load_req) == signed(clear) == 0x410
            and test >> 26 == 11 and signed(test) == 22
            and guard >> 26 == 4 and shift & 63 == 0 and (shift >> 6 & 31) == 2
            and transfer(peer.pc + 36 * 4, jump)[0] == "jr", "guarded dispatch")

    def calls(code):
        return Counter(0x80000000 | ((w & 0x3FFFFFF) << 2) for w in code if w >> 26 == 3)

    archive = calls(peer.code)
    stock = calls(words(rom[ACTION - DELTA:SELECT - DELTA]))
    for a, b in ((0x8003D88C, SELECT), (0x80059EB0, 0x80028794),
                 (0x8000E174, 0x8003174C), (0x8000D3F8, 0x800304C0),
                 (0x8000E12C, 0x80031724)):
        require(a in procedures and archive[a] and stock[b], "missing role")
        print(f"Trilogy {a:08X} calls {archive[a]}, MKMSZ {b:08X} calls {stock[b]}")


def verify(rom, ps1=None, trilogy=None):
    maps, stores, dispatch = direct(rom)
    require(len(maps) == 97 and all(len(v) == 1 for v in maps.values()), "map sites")
    counts = Counter(next(iter(v)) for v in maps.values())
    require(set(counts) == set(MAPS), "unexpected map")
    require(len(stores) == 37 and stores.pop(("global", 0x80015754)) == UNKNOWN, "request source")
    fixed = set().union(*stores.values())
    require(fixed == {0, 1, 16, 17, 18, 20, 21, 22}, "fixed requests")
    print("map installations", {f"{a:08X}": counts[a] for a in MAPS})
    print("36 constant stores or joins", sorted(fixed))

    p = Probe(rom)
    p.put(0x802ECE18, 2, 2)
    wrappers = wrapper_arguments(p)
    owners = {(row["scope"], int(row["site"], 16)): int(row["entry"], 16)
              for row in rows(OUT / "flow.tsv")
              if row["kind"] == "call" and int(row["target"], 16) == DISPATCH}
    require(dispatch == owners.keys() and len(set(owners.values())) == len(wrappers)
            and all(s == "global" for s, _ in dispatch), "history sites")
    for addr, value in zip((0x802C1AC0, 0x802ECD90, 0x802E73DC, 0x802E83DC), SIDES + ACTORS):
        p.put(addr, value)
    p.put(0x802C100A, 1, 2)
    p.put(0x801AF410, 1, 2)
    mapped = set()
    total = 0
    for (event, side, mode), buf in wrappers.items():
        if mode != 1:
            continue
        controller = SIDES[side]
        for table in MAPS:
            p.reg(UC_MIPS_REG_SP, STACK)
            p.put(CURRENT, HISTORY_PROCESS)
            p.fill(HISTORY_PROCESS, 0x720, 0)
            p.fill(controller, 0x720, 0)
            p.put(controller + 0x638, BUTTONS[side])
            p.put(buf, 22)
            p.run(SELECT, args=(ACTORS[side], table))
            require(p.get((0x802E7DFC, 0x80291C08)[side]) == table, "map side")
            p.run(DISPATCH, REMOVE, args=(event, buf, side, mode))
            value = p.get(table + 2 * event, 2)
            require(p.get(controller + 0x6DC, 2) == value, "request forwarding")
            require(p.get(controller + 8) == (ACTION if value else 0), "entry installation")
            mapped.add(value)
            total += 1
    require(total == 132 and mapped == set(range(2, 16)) | {0, 23, 24}, "map domain")
    print("132 event/map pairings", sorted(mapped))

    # Stop at the case boundary before any case-specific effect or later callback.
    targets = {p.get(VECTOR + 4 * i) for i in range(25)}
    require(len(targets) == 25 and all(0x80028FAC <= t < SELECT for t in targets), "case boundaries")
    p.put(CURRENT, SIDES[0])
    p.fill(SIDES[0], 0x720, 0)
    for i in range(25):
        p.reg(UC_MIPS_REG_SP, STACK)
        p.put(SIDES[0] + 0x6DC, i, 2)
        p.run(ACTION, p.get(VECTOR + i * 4), count=40)
        require(not p.get(SIDES[0] + 0x6DC, 2), "consumption")
    print("25 distinct destinations, no direct producer found for", sorted(set(range(25)) - fixed - mapped))
    if ps1:
        compare_ps1(p, ps1)
    if trilogy:
        compare_trilogy(rom, trilogy)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("--ps1")
    parser.add_argument("--trilogy")
    args = parser.parse_args()
    verify(read_rom(args.rom), args.ps1, args.trilogy)
