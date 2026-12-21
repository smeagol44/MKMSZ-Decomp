"""Bounded differential execution of the pickup loop. All modifications are in Unicorn RAM."""

import argparse
import struct

from elftools.elf.elffile import ELFFile
from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (
    UC_MIPS_REG_A0,
    UC_MIPS_REG_GP,
    UC_MIPS_REG_PC,
    UC_MIPS_REG_RA,
    UC_MIPS_REG_SP,
    UC_MIPS_REG_V0,
)

from behavior import EMPTY, Machine, RETURN
from layout import BASE, OUT, layout, read_rom, require
from native import records
from pickups import audit
from ports import load_ps

CTRL, PLAYER, ACTOR, HERO = 0x80130000, 0x80131000, 0x80132000, 0x80133000
INPUT, RECORD, BANK, GP = 0x80134000, 0x80135000, 0x80140000, 0x80160000
AWARD, CHILD = 0x80170000, 0x80190000
# Argument counts include only the observed inputs compared at that boundary.
HOOKS = [
    ("error", 0x80003138, 0x80020E48, 0),
    ("texture", 0x8001C2B4, 0x800287E8, 2),
    ("palette", 0x8001C528, 0x80028C80, 3),
    ("advance", 0x800304C0, 0x8004253C, 1),
    ("gate", 0x80035260, 0x80047D9C, 1),
    ("animate", 0x8003174C, 0x80043980, 0),
    ("wait", 0x80028794, 0x800389B8, 1),
    ("free_texture", 0x8001C424, 0x80028B2C, 1),
    ("free_palette", 0x8001C64C, 0x80028DD4, 1),
    ("full", 0x8007EF30, 0x800AB8D8, 1),
    ("bind", 0x8001BDA0, None, 2),
    ("clone", 0x8002830C, None, 2),
    ("pan", 0x80065200, None, 1),
    ("sound", 0x80064C18, None, 3),
    ("construct", None, 0x800380A0, 4),
    ("insert", None, 0x80034034, 1),
    ("remove", None, 0x8003478C, 1),
]


def load_c():
    # Read actual relocated code after make mixed. Do not put these bytes in a ROM.
    bodies = {}
    for row in records():
        if row["status"] != "nonmatch" or row["name"] not in (
            "pickup_manager",
            "actor_prepare",
            "actor_list_insert",
        ):
            continue
        with (OUT / "c" / (row["name"] + ".elf")).open("rb") as f:
            elf = ELFFile(f)
            text = elf.get_section_by_name(".text")
            pc = int(row["start"], 16)
            (sym,) = elf.get_section_by_name(".symtab").get_symbol_by_name(row["name"])
            require(
                row["scope"] == "global"
                and text["sh_addr"] == pc
                and sym["st_size"] <= int(row["end"], 16) - pc,
                "unsafe trace placement",
            )
            bodies[pc] = text.data()[: sym["st_size"]]
    return bodies


def run(
    image,
    item,
    slots,
    *,
    compiled=None,
    ps=False,
    dx=0,
    dy=0,
    facing=0,
    reveal=True,
    fail=False,
    disabled=False,
    cancel=False,
    held=0,
    selector=0,
    batch=None,
    stacked=False,
    resources=False,
):
    machine = Machine(image if ps else image[0x1000:0xB4FC0], ps)
    cpu, fmt = machine.cpu, machine.fmt

    def put(addr, value, t="I"):
        cpu.mem_write(addr & 0x3FFFFF, struct.pack(fmt + t, value))

    def get(addr, t="I"):
        return struct.unpack(
            fmt + t, cpu.mem_read(addr & 0x3FFFFF, struct.calcsize(fmt + t))
        )[0]

    def set_half(addr, value):
        put(addr, value, "H")

    def copy(addr, data):
        cpu.mem_write(addr & 0x3FFFFF, data)

    if not ps:
        region = next(r for r in layout()[0] if r.name == item["scope"])
        end = next(r.end for r in layout()[0] if r.start == region.end)
        copy(BASE, image[region.start : end])
        for pc, body in (compiled or {}).items():
            copy(pc, body)
    cpu.reg_write(UC_MIPS_REG_GP, GP)
    cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    delta = 0x300 if ps else 0
    action = PLAYER + 0x6AA - delta
    state = 0x800D7FA8 if ps else 0x800C2558
    put(0x800D8118 if ps else 0x802ECE20, CTRL)
    put(0x800D7F88 if ps else 0x802C1AC0, PLAYER)
    put(0x800D7E04 if ps else 0x802E73DC, HERO)
    put(0x800D82F4 if ps else 0x802E82B8, BANK)
    put(0x800D76A8 if ps else 0x8009A910, item["stage"])
    set_half(0x800D8074 if ps else 0x802C18F8, selector)
    put(GP + 0xA0C if ps else 0x80111FC8, 0xFFFFA000)
    put(GP + 0xA14 if ps else 0x802C1004, 0x6000)
    group = batch or [item]
    pool = [ACTOR] + [0x80136000 + 0x118 * i for i in range(len(group) - 1)]
    put(CTRL + 0x6F4 - delta, len(group))
    put(CTRL + 0x6F8 - delta, RECORD)
    put(PLAYER + 0x6E0 - delta, HERO)
    put(PLAYER + 0x638 - delta, INPUT)
    put(HERO + 0x7C, HERO + 0x108)
    set_half(HERO + 0x10C, 200)
    set_half(HERO + 0x114, 100)
    set_half(HERO + 0x8C, facing)
    set_half(INPUT, 2)
    set_half(action, 0x303)
    if not ps:
        put(HERO + 0x98, BANK)
        if resources:
            put(0x800BF2FC, 0x80400000)
            put(0x801AE478, 0x80300000)
            for slot in range(0x140, 0x240):
                set_half(0x80290602 + slot * 8, 0xFFFF)
        put(0x802D0E34, ACTOR)
        for a, b in zip(pool, pool[1:]):
            put(a, b)
        put(0x80111DC8, CHILD)
    machine.write(machine.live, [7] * slots + [EMPTY] * (10 - slots))
    # Translate the same test vector into both ABIs. The PS1 callback is a spy.
    for i, row in enumerate(group):
        fields = list(row["words"])
        if ps:
            fields[6] = AWARD
        if reveal:
            fields[5] &= ~0x8000
        if stacked:
            fields[:2] = item["words"][:2]
        fields[11] = int(disabled)
        machine.write((RECORD & 0x3FFFFF) + i * 48, fields)
        relative = row["descriptor"] - row["bank"]
        put(BANK + 4 * fields[9], relative)
        if not ps:
            # The bind path dereferences the frame header, including its dimensions.
            require(relative + 12 <= GP - BANK, ("bank fixture", relative))
            copy(BANK + relative, image[row["descriptor"] : row["descriptor"] + 12])
    put(HERO + 0x2C, (item["words"][0] - dx) & EMPTY)
    put(HERO + 0x30, (item["words"][1] - dy) & EMPTY)
    allocated = iter(pool)
    events = []
    waits = 0
    done = False
    hook = {
        p if ps else n: (name, argc) for name, n, p, argc in HOOKS if (p if ps else n)
    }
    for row in group:
        hook[AWARD if ps else row["callback"]] = ("award", 2)

    # Enter the actual N64 player process via the installed function pointer.
    # Resume the suspended manager after the player's first animation yield.
    context = None
    player_context = cpu.context_save()
    if not ps:
        for addr in (0x8002B05C, 0x8002B74C, 0x8002B1C0, 0x8002FE54):
            hook[addr] = ("player_setup", 0)
        if resources:
            hook[0x8001D7F0] = ("upload", 1)
        hook[0x80029D0C] = ("case_22", 0)

    def intercept(uc, pc, size, _):
        nonlocal waits, done, context
        name, argc = hook[pc]
        if name == "award" and not ps and compiled is None:
            require(uc.reg_read(UC_MIPS_REG_RA) == 0x800393D4, "pickup callback site")
        args = tuple(uc.reg_read(UC_MIPS_REG_A0 + i) for i in range(argc))
        events.append((name, *args))
        result = 0
        if resources and name in ("palette", "texture", "free_texture", "free_palette"):
            return
        if name in ("award", "clone", "case_22", "bind", "player_setup") and not ps:
            return  # run the stock or matching N64 callback and inventory code
        if name == "construct":
            put(CTRL + 0x3E0, next(allocated))
        if name == "texture":
            result = EMPTY if fail else 0x205
        if name == "palette":
            result = 0x89
        if name == "wait":
            if context is not None:
                require(
                    args == (6,) and get(action, "H") == 0x30C, ("player wait", args)
                )
                uc.context_restore(context)
                context = None
                put(0x802ECE20, CTRL)
                uc.reg_write(UC_MIPS_REG_PC, uc.reg_read(UC_MIPS_REG_RA))
                return
            require(args == (2,), args)
            waits += 1
            # PS1 yields once per actor during construction.
            initial = len(group) if ps and not disabled else 0
            if waits == initial + 1 and get(state, "H") == 0x30C:
                if cancel:
                    set_half(state, 0)
                if ps or cancel:
                    if ps and not cancel:
                        set_half(PLAYER + 0x3DC, 0)
                    set_half(action, 0x30C)
                else:
                    context = uc.context_save()
                    uc.context_restore(player_context)
                    put(0x802ECE20, PLAYER)
                    uc.reg_write(UC_MIPS_REG_SP, PLAYER + 0x620)
                    uc.reg_write(UC_MIPS_REG_PC, get(PLAYER + 8))
                    return
            elif waits > initial:
                if held and waits <= initial + held + 1 and get(state, "H") == 0:
                    pass
                else:
                    done = True
                    uc.emu_stop()
                    return
        uc.reg_write(UC_MIPS_REG_V0, result)
        uc.reg_write(UC_MIPS_REG_PC, uc.reg_read(UC_MIPS_REG_RA))

    for pc in hook:
        cpu.hook_add(UC_HOOK_CODE, intercept, begin=pc, end=pc)
    cpu.emu_start(0x8005499C if ps else 0x80038ACC, RETURN, count=100000)
    require(
        done or fail and cpu.reg_read(UC_MIPS_REG_PC) == RETURN,
        ("trace timeout", events[-6:]),
    )
    common = (
        get(RECORD + 44),
        get(ACTOR + 0x2C),
        get(ACTOR + 0x30),
        get(ACTOR + 0x34),
        get(ACTOR + 0x5C, "H"),
        get(ACTOR + 0x8C, "H"),
        get(ACTOR + 0x9C, "H"),
        get(ACTOR + 0x9E, "H"),
        get(CTRL + 0x6E4 - delta),
        get(state, "H"),
        get(PLAYER + 0x6DC - delta, "H"),
        get(ACTOR + 0x18),
    )
    extra = ()
    if not ps:
        extra = (
            machine.read(machine.live, 10),
            get(0x8010BCFC),
            get(PLAYER + 0x656, "H"),
            get(0x802C18F8, "H"),
            get(0x802C0D54),
            get(0x80111C98),
            get(0x802D0E34),
            bytes(cpu.mem_read(ACTOR & 0x3FFFFF, 0x118)),
            bytes(cpu.mem_read(CTRL & 0x3FFFFF, 0x700)),
            bytes(cpu.mem_read(PLAYER & 0x3FFFFF, 0x700)),
            bytes(cpu.mem_read(BASE & 0x3FFFFF, 0xA000)),
            get(CHILD + 8),
            get(CHILD + 0x6F4),
            get(CHILD + 0x6E0),
        )
    if resources:
        extra += tuple(
            bytes(cpu.mem_read(addr, size))
            for addr, size in (
                (0x2EA3F0, 0x1000),
                (0x290600, 0x1200),
                (0xB75D0, 0x1680),
                (0xBF2FC, 4),
                (0x1AE478, 4),
            )
        )
    if batch:
        collected = tuple(get(RECORD + i * 48 + 44) for i in range(len(group)))
        common += (collected,)
        if not ps:
            # Walk the live linked list separately from the C vs original comparison.
            active, head = [], get(0x80111C98)
            while head:
                require(
                    head in pool and head not in active, ("corrupt actor chain", head)
                )
                active.append(head)
                head = get(head)
            live = [addr for addr, gone in zip(pool, collected) if not gone]
            require(
                set(active) == set(live),
                "active list does not reflect collected records",
            )
            freed = [addr for addr in pool if addr not in live]
            require(
                freed == ([get(0x802D0E34)] if get(0x802D0E34) else []), "free list"
            )
            extra += (tuple(bytes(cpu.mem_read(a & 0x3FFFFF, 0x118)) for a in pool),)
    return events, common, extra


def effects(trace):
    return [
        e if e[0] != "full" else ("full",)
        for e in trace[0]
        if e[0]
        in (
            "texture",
            "palette",
            "gate",
            "award",
            "full",
            "free_texture",
            "free_palette",
        )
    ]


def check(rom, exe):
    compiled = load_c()
    items = audit(rom)
    for r in items:
        r["words"] = struct.unpack_from(">12I", rom, r["offset"])
    cases = [(r, n, {}) for r in items for n in (0, 9, 10)]
    sample = items[0]
    for facing in (0, 16):
        for x in (-0x7E01, -0x7E00, -0x2C01, -0x2C00, 0x2C00, 0x2C01, 0x7E00, 0x7E01):
            cases.append((sample, 0, dict(dx=x, facing=facing)))
    for y in (-0x6000, -0x5FFF, 0x5FFF, 0x6000):
        cases.append((sample, 0, dict(dy=y)))
    for opts in [dict(fail=True), dict(disabled=True), dict(cancel=True)]:
        cases.append((sample, 0, opts))
    cases.extend((r, 0, dict(reveal=False)) for r in items if r["parameter"] & 0x8000)
    cases.append((items[-1], 10, dict(selector=8)))
    cases.append((next(r for r in items if r["kind"] == 4), 10, dict(held=32)))
    for r, n, opts in cases:
        native = run(rom, r, n, **opts)
        rebuilt = run(rom, r, n, compiled=compiled, **opts)
        other = run(exe, r, n, ps=True, **opts)
        require(
            native == rebuilt, ("C divergence", r, n, opts, native[:2], rebuilt[:2])
        )

        require(
            native[1] == other[1] and effects(native) == effects(other),
            ("port divergence", r, n, opts, native[:2], other[:2]),
        )
        if not opts:
            kind = r["kind"]
            award = n < 10 or kind in (2, 3, 4)
            collected = award and kind != 4
            calls = [x[0] for x in native[0]]
            require(
                calls.count("award") == award
                and calls.count("full") == (not award)
                and native[1][0] == collected
                and calls.count("free_texture") == collected
                and calls.count("free_palette") == collected,
                (r, n, calls),
            )
            require("case_22" in calls, r)
            if award and kind == 4:
                want = (0x802EED24, 0x802EEDD8, 0x802EEEB8)[r["parameter"]]
                require(
                    native[2][-3:] == (want, r["parameter"], ACTOR), ("Fire child", r)
                )
            if award:
                require(("award", kind, r["parameter"] & ~0x8000) in native[0], r)
            require(native[1][8] == BANK + r["descriptor"] - r["bank"], r)
            require(native[2][5:7] == ((0, ACTOR) if collected else (ACTOR, 0)), r)
    print(len(cases), "three-way manager traces passed,", len(items), "stock inputs")
    count = 0
    for scope in sorted({r["scope"] for r in items}):
        maximum = [r for r in items if r["scope"] == scope]
        normal = [r for r in maximum if r["category"] != "conditional"]
        for group in [normal] + ([maximum] if maximum != normal else []):
            for target, stacked in [(r, False) for r in group] + [(group[0], True)]:
                for n in (9, 10):
                    opts = dict(batch=group, stacked=stacked)
                    native = run(rom, target, n, **opts)
                    rebuilt = run(rom, target, n, compiled=compiled, **opts)
                    other = run(exe, target, n, ps=True, **opts)
                    key = scope, len(group), target["index"], stacked, n
                    require(native == rebuilt, ("batch C", key))
                    require(
                        native[1] == other[1] and effects(native) == effects(other),
                        ("batch port", key, native[1], other[1]),
                    )
                    require(sum(native[1][-1]) <= 1, ("multiple awards", key))
                    if stacked and n == 9:
                        require(native[1][-1][0] == 1, ("first record priority", key))
                    count += 1
    print(count, "three-way stage batch traces passed")
    for r in items:
        for n in (9, 10):
            native = run(rom, r, n, resources=True)
            require(
                native == run(rom, r, n, compiled=compiled, resources=True),
                ("resource divergence", r, n),
            )
            used = (n < 10 and r["kind"] != 4) or r["kind"] in (2, 3)
            require(
                native[1][0] == used
                and native[2][-5][14:16] == bytes([0, int(not used)]),
                ("texture lifetime", r, n),
            )
    print(
        2 * len(items),
        "N64 manager comparisons with native texture and palette calls passed",
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("archive")
    args = parser.parse_args()
    check(read_rom(args.rom), load_ps(args.archive)[0])
