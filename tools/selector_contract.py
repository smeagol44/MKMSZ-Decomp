"""Check direct selector producers and replay stock dispatcher transitions.

Run after make asm or make, with the local verified ROM. No files written.
The finite control-flow check follows direct edges only. See docs/campaigns/omega/12/omega12-selector.md
for the storage and calling assumptions and the complementary live traces.
"""
import argparse
from collections import Counter, defaultdict
from itertools import groupby, product

from unicorn.mips_const import (
    UC_MIPS_REG_SP, UC_MIPS_REG_S1, UC_MIPS_REG_S4, UC_MIPS_REG_A0,
    UC_MIPS_REG_V0, UC_MIPS_REG_AT,
)

from dispatch_alias import WIDTH, code_words, rz
from dispatch_contract import COUNT, ENTRY, MAP_LEN, MAPS, SET_MAP, VECTOR
from engine_contracts import CURRENT, FREE_CONTROLLER, POOL, STACK, STRIDE, Probe, SENTINEL
from layout import read_rom, require

PLAYER, OTHER = 0x802C1AC0, 0x802ECD90
MAP_A, MAP_B = 0x802E7DFC, 0x80291C08
PLAYER_ACTOR, OTHER_ACTOR = 0x802E73DC, 0x802E83DC
HISTORY, MAP_LOAD, MAP_POST = 0x800155C0, 0x80015728, 0x80015754
REQUEST, GATE = 0x6DC, 0x800EEC1C


def direct(rom):
    """Backward slices of SH source and JAL arguments across direct branches.

    A taken branch reaches the target through its delay instruction. The
    not-taken path of a likely branch skips it. Do not invent a predecessor
    for an indirect jump or let a volatile register survive a call.
    """
    writers, maps, history, count = {}, Counter(), Counter(), 0
    # Raw pointer literals would be another source of aliases. Search the
    # verified image at every byte alignment, separately from code pairs.
    for addr in (ENTRY, SET_MAP, HISTORY, VECTOR, MAP_A, MAP_B, *MAPS):
        require(addr.to_bytes(4, "big") not in rom, ("literal", hex(addr)))
    table_writes, input_bases = {}, set()
    watched = ((MAPS[0] - 0x800A0000, VECTOR + 4*COUNT - 0x800A0000),
               (0x7DFC, 0x7E00), (0x1C08, 0x1C0C))
    for scope, rows in groupby(code_words(rom), key=lambda row: row[0]):
        code = {pc: w for _, pc, w, _ in rows}
        count += len(code)
        targets = defaultdict(list)
        skip = set()
        calls = {}
        stores, bases = {}, {}
        for pc, w in code.items():
            ins = rz.Instruction(w, vram=pc)
            if ins.isBranch() or ins.isJumpWithAddress():
                dest = ins.getBranchVramGeneric()
                if dest in (SET_MAP, HISTORY):
                    require(ins.isFunctionCall(), (scope, hex(pc), "non-call"))
                    calls[pc] = dest
                if not ins.isFunctionCall():
                    targets[dest].append(pc + 4)
                    if ins.isBranchLikely():
                        targets[pc + 8].append(pc)
            if ins.hasDelaySlot() and not ins.isFunctionCall() and (
                    not ins.isBranch() or ins.isUnconditionalBranch() or ins.isBranchLikely()):
                skip.add(pc + 8)
            op = ins.getOpcodeName()
            if op == "addiu" and ins.getProcessedImmediate() == 0x638:
                input_bases.add((scope, pc))
            if op in WIDTH:
                off = ins.getProcessedImmediate()
                low, high = WIDTH[op]
                if off + low < REQUEST + 2 and off + high > REQUEST:
                    require(op == "sh" and off == REQUEST, (scope, hex(pc), "writer width"))
                    stores[pc] = (w >> 16) & 31
                if any(off + low < b and off + high > a for a, b in watched):
                    bases[pc] = ((w >> 21) & 31, off)

        def values(pc, reg, path=()):
            """Value after one instruction. Fail if the small supported slice ends."""
            if not reg:
                return {0}
            # A loop with no intervening definition adds no values. Break
            # only such cycles. An arithmetic recurrence must fail closed.
            if pc in path:
                return set()
            require(pc in code and len(path) < 128, (scope, hex(pc), reg, "slice limit"))
            w = code[pc]
            ins = rz.Instruction(w, vram=pc)
            dest = ins.getDestinationGpr()
            if dest is not None and dest.value == reg:
                src = (w >> 21) & 31
                if ins.getOpcodeName() == "lui":
                    return {(w & 65535) << 16}
                if ins.getOpcodeName() == "addiu":
                    return {(v + ins.getProcessedImmediate()) & 0xFFFFFFFF
                            for v in before(pc, src)}
                if ins.getOpcodeName() == "addu" and not (w >> 16 & 31):
                    return before(pc, src)
                if scope == "overlay_wind" and pc == 0x802F1BD8:
                    require(ins.getOpcodeName() == "lw" and ins.getProcessedImmediate() == 0x2568
                            and before(pc, src) == {0x800C0000}, "Wind floor base")
                    return {"floors"}
                if pc == MAP_LOAD and ins.getOpcodeName() == "lhu":
                    return {"map"}
                raise ValueError((scope, hex(pc), reg, ins.disassemble()))
            return before(pc, reg, path + (pc,))

        def before(pc, reg, path=()):
            if not reg:
                return {0}
            prev = list(targets.get(pc, ()))
            if pc not in skip:
                if pc - 8 in code and rz.Instruction(code[pc-8]).isFunctionCall():
                    require(16 <= reg <= 23, (scope, hex(pc), reg, "volatile across call"))
                prev.append(pc - 4)
            require(prev, (scope, hex(pc), reg, "no predecessor"))
            return set().union(*(values(p, reg, path) for p in prev))

        for pc, (reg, off) in bases.items():
            table_writes[scope, pc] = before(pc, reg), off
        for pc, reg in stores.items():
            source = before(pc, reg)
            require(source and (source == {"map"} if pc == MAP_POST else source <= set(range(COUNT))),
                    (scope, hex(pc), source))
            writers[scope, pc] = source
        for pc, dest in calls.items():
            if dest == SET_MAP:
                addresses = values(pc + 4, 5)
                require(len(addresses) == 1 and addresses <= set(MAPS), (scope, hex(pc), addresses))
                maps.update(addresses)
            else:
                ids = values(pc + 4, 4)
                require(len(ids) == 1 and ids <= set(range(MAP_LEN)), (scope, hex(pc), ids))
                history.update(ids)
    require((count, len(writers), sum(maps.values()), sum(history.values())) ==
            (202871, 37, 97, 34), "check stock census")
    require(table_writes == {
        ("global", 0x8002B070): ({0x802E0000}, 0x7DFC),
        ("global", 0x8002B080): ({0x80290000}, 0x1C08),
        ("overlay_wind", 0x802F1C48): ({"floors"}, 0x1C08),
    }, table_writes)
    require(input_bases == {("global", addr) for _, _, addr in FILLS}, input_bases)
    print("direct", count, len(writers), "map callers", {hex(a): maps[a] for a in MAPS},
          "history IDs", dict(history))
    return writers


def allocation(rom):
    p = Probe(rom)
    children = [POOL + STRIDE*i for i in range(65)]
    for c in children:
        p.put(c + REQUEST, 0xFFFF, 2)
    p.run(0x80028280, 0x800282F4)  # Before context_save.
    p.put(p.get(CURRENT) + REQUEST, 23, 2)
    for phase in ("allocate", "reuse"):
        for c in children:
            if phase == "reuse":
                p.run(0x80028408, args=(c,))
            require(p.get(FREE_CONTROLLER) == c and p.get(c + REQUEST, 2) == 0xFFFF,
                    (phase, "pool links and stale request"))
            child = p.run(0x8002830C, args=(1, 0x80028EAC))[0]
            require(child == c and p.get(c + REQUEST, 2) == 0, (phase, "clone clear"))
            p.put(c + REQUEST, 0xFFFF, 2)
    # Use the normal player actor's +78 value. Exercise the saved-entry
    # branch separately with synthetic class 2 and 3 contexts.
    p.put(CURRENT, POOL)
    p.put(POOL + 0x6E0, 0x80300000)
    p.put(0x80300078, 4, 2)
    for kind in (1, 2, 3):
        p.put(POOL + 0x6D8, kind, 2)
        p.put(POOL + REQUEST, 0xFFFF, 2)
        p.put(0x802E7DF4, 0)
        p.reg(UC_MIPS_REG_SP, POOL + 0x628)
        p.run(0x80028EAC, ENTRY)
        require(p.get(POOL + REQUEST, 2) == 0 and p.reg(UC_MIPS_REG_SP) == POOL + 0x620
                and p.get(0x802E7DF4) == int(kind != 1), "startup restart")
    print("65 stale slots allocated and recycled, startup cleared for classes 1 to 3")


# Slice through the return from fill_bytes_signed_count and the address
# calculation site. These are all ADDIU +0x638 in the CPU census.
FILLS = (
    (0x8002ED5C, 0x8002ED84, 0x8002ED70), (0x8002EEA0, 0x8002EECC, 0x8002EEAC),
    (0x8002F058, 0x8002F070, 0x8002F06C), (0x8002F294, 0x8002F2BC, 0x8002F2B8),
    (0x80071B6C, 0x80071BA0, 0x80071B9C),
)


def fills(rom):
    p = Probe(rom)
    p.put(CURRENT, POOL)
    p.put(PLAYER, POOL)
    p.put(PLAYER_ACTOR, 0x80300000)
    p.put(OTHER_ACTOR, 0x80300118)
    for start, end, _ in FILLS:
        p.fill(POOL + 0x638, 0xA8, 0xA5)
        p.reg(UC_MIPS_REG_V0, POOL)
        _, _, writes = p.run(start, end, watch=(POOL + 0x638, POOL + 0x6E0))
        require(writes == list(range(0xA0)) and p.get(POOL + REQUEST, 2) == 0xA5A5,
                ("input fill extent", hex(start)))
    print("5 controller fills stop before +0x6D8")


def mapped(rom):
    p = Probe(rom)
    p.put(CURRENT, POOL)
    actions = ("normal", "busy", "input", "gate", "mode")
    posts = Counter()
    for side, addr, key, block in product(range(2), MAPS, range(MAP_LEN), actions):
        target = POOL + (side+1)*STRIDE
        actor = 0x80300000 + side*0x118
        value = p.get(addr + key*2, 2)
        require(value < COUNT, ("map range", hex(addr), key))
        p.put(PLAYER_ACTOR, 0x80300000)
        p.put(OTHER_ACTOR, 0x80300118)
        p.put(PLAYER, POOL + STRIDE)
        p.put(OTHER, POOL + 2*STRIDE)
        for ptr in (MAP_A, MAP_B):
            p.put(ptr, 0)
        p.reg(UC_MIPS_REG_SP, STACK)
        p.run(SET_MAP, args=(actor, addr))
        require((p.get(MAP_A), p.get(MAP_B)) == ((0, addr) if side else (addr, 0)), "side")
        p.put(target + 8, 0)
        p.put(target + REQUEST, 21, 2)
        p.put(target + 0x6AA, 0x502 if block == "busy" else 0, 2)
        p.put(target + 0x638, 0x800BF2EE)
        p.put(0x800BF2EE, 2 if block == "input" else 0, 2)
        p.put(GATE, int(block == "gate"))
        end = {"gate": 0x8001586C, "mode": 0x800157E0}.get(block, 0x8001576C)
        # Isolate the posting decision, before timestamps or handlers.
        _, _, writes = p.run(HISTORY, end, (key, 0, side, int(block != "mode")),
                             stubs={0x800158DC: 0, 0x80015898: 0},
                             watch=(target + REQUEST, target + REQUEST + 2))
        posted = block == "normal" and value != 0
        require((p.get(target + REQUEST, 2), p.get(target + 8), writes) ==
                ((value, ENTRY, [0, 1]) if posted else (21, 0, [])), (side, hex(addr), key, block))
        if posted:
            posts[value] += 1
    print("720 map decisions, observed posts", sorted(posts))


def dispatch(p, c, pending, gate=0, held=0):
    p.put(CURRENT, c)
    p.put(GATE, gate)
    p.put(c + 0x6B0, held, 2)
    p.reg(UC_MIPS_REG_SP, c + 0x620)
    bypass = gate or held
    dest = 0x80028FAC if gate else 0x8002A6A0 if held else p.get(VECTOR + pending*4)
    _, reads, _ = p.run(ENTRY, dest, watch=(VECTOR, VECTOR + 4*COUNT))
    require(reads == ([] if bypass else list(range(4*pending, 4*pending + 4))), "vector access")
    require(p.get(c + REQUEST, 2) == (pending if bypass else 0), "consumption")


def stage_exit(rom):
    # Fire subtype 2 normally cannot reach its installation tail. Put the
    # retiring player second in the active chain, then watch that slot become
    # the class 0x15 stage loader. Only display/palette work is stubbed.
    p = Probe(rom, "overlay_fire")
    p.run(0x80028280, 0x800282F4)
    player = p.run(0x8002830C, args=(1, ENTRY))[0]
    trigger = p.run(0x8002830C, args=(0x15, 0))[0]
    p.put(CURRENT, trigger)
    p.put(PLAYER, player)
    p.put(player + REQUEST, 23, 2)
    p.put(0x8009A910, 5)
    p.put(0x8009AFF6, 0, 2)
    p.put(0x802E71F8, 0x800286E4)  # Return PC after the normal context switch.
    p.put(0x802E71FC, STACK)
    p.reg(UC_MIPS_REG_SP, trigger + 0x600)
    p.run(0x802EE744, 0x800286E4, stubs={0x80017F78: 0, 0x8001C4E8: 0, 0x8001C6D0: 0})
    require(p.get(PLAYER) == player, "retired player pointer remains published at this cut")
    require((p.get(CURRENT), p.get(FREE_CONTROLLER), p.get(SENTINEL), p.get(player + 8),
             p.get(player + 0x6D8, 2), p.get(player + REQUEST, 2)) ==
            (SENTINEL, trigger, player, 0x800108FC, 0x15, 0),
            "Fire subtype 2 exits to scheduler")


def inherited(rom):
    # Include the fatal subtraction for the six +6B2 forks. Test the
    # normally unreachable Fire suffix separately as a counterfactual.
    tails = {
        "global": [0x8006F0B0],
        "overlay_bridge": [0x802F118C],
        "overlay_fire": [0x802EE784, 0x802EE8E4, 0x802EFD68, 0x802EFF60, 0x802F00D4, 0x802F0248],
        "overlay_wind": [0x802EDC2C],
    }
    for scope, starts in tails.items():
        p = Probe(rom, scope)
        self_restart = scope == "overlay_wind"
        for start in starts:
            fork = not self_restart and start not in (0x802EE784, 0x802EE8E4)
            end = {0x802EE784: 0x802EE79C, 0x802EE8E4: 0x802EE928,
                   0x802EDC2C: ENTRY}.get(start, start + 0x2C)
            for pending, alt in product(range(COUNT), range(2 if fork else 1)):
                c = POOL + STRIDE
                p.put(PLAYER, c)
                p.put(CURRENT, c if self_restart else POOL)
                p.put(c + REQUEST, pending, 2)
                p.put(c + 0x654, 1, 2)
                p.put(c + 0x6B2, alt, 2)
                p.put(c + 8, 0)
                p.reg(UC_MIPS_REG_SP, STACK)
                begin = start
                if fork:
                    # Seed the nonzero health, damage word and comparison
                    # operands at the caller's JAL, before its delay slot.
                    begin -= 0x18 if scope == "overlay_bridge" else 0x14
                    p.put(c + 0x6E0, 0x80300000)
                    p.put(STACK + (p.get(begin + 4) & 0xFFFF), 3, 2)
                    p.reg(UC_MIPS_REG_A0, c)
                    p.reg(UC_MIPS_REG_S1, 0x8000)
                    p.reg(UC_MIPS_REG_S4, 0x8000)
                elif self_restart:
                    begin = 0x802EDBE0
                    p.put(c + 0x6D8, 1, 2)
                _, _, writes = p.run(begin, end, watch=(c + REQUEST, c + REQUEST + 2))
                if fork or start == 0x802EE8E4:
                    require(p.get(c + 0x654, 2) == 0, "fatal transition")
                require(not writes and p.get(c + REQUEST, 2) == pending and
                        p.get(c + 8) == (0x80053410 if alt else ENTRY), (scope, hex(start), pending))
                if not alt:
                    # Deliberately schedule immediately, without intervening writes.
                    dispatch(p, c, pending)
    print("9 inherited tails x 25 requests, 6 alternate branches x 25 requests")


def branches(rom):
    p = Probe(rom)
    for pending, gate, held in product(range(COUNT), range(2), range(2)):
        p.put(POOL + REQUEST, pending, 2)
        dispatch(p, POOL, pending, gate, held)
        if gate or held:
            dispatch(p, POOL, pending)
    # Negative controls. Stop at the LW, before any out-of-range access.
    p.put(GATE, 0)
    p.put(POOL + 0x6B0, 0, 2)
    for invalid in (COUNT, 0xFFFF):
        p.put(POOL + REQUEST, invalid, 2)
        p.reg(UC_MIPS_REG_SP, POOL + 0x620)
        p.run(ENTRY, 0x80028FA0)
        address = p.reg(UC_MIPS_REG_AT) - 0x5E8
        require(address == VECTOR + 4*invalid and p.get(POOL + REQUEST, 2) == 0,
                "stock index has no implicit clamp")
    print("100 entry combinations, 75 deferred consumptions, 2 negative controls")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    direct(rom)
    allocation(rom)
    fills(rom)
    mapped(rom)
    stage_exit(rom)
    inherited(rom)
    branches(rom)


if __name__ == "__main__":
    main()
