"""Operation Sigma: shared random source and the resident enemy decision engine.

Read-only checks against private media. Nothing is written to the image.

* ``rng``: run the six N64 random routines and their six PS1 counterparts from
  the same seeds and compare every result with a pure model (``RandomModel``).
* ``tables``: decode the kind-indexed action lists, level tables, chance
  restarts, reaction pairs and the reaction matrix used by the decision
  engine. Every code pointer must be the exact start of a maintained global
  function.
* ``engine``: execute the decision primitives on synthetic controllers.
  Scheduler restarts (8007CB84) and the action exit (800328FC) are stop
  points, so nothing past the selected target runs.
* ``xref``: recognize direct lui/offset reads and writes of the gameplay
  suspension flags in every CPU region. Computed or aliased accesses are not
  recognized, so the census is a lower bound.

* ``strikes``: classify direct calls of the strike wrapper 8002BA04 by a1
  (1 = query, 0 = contact).

Usage: python3 tools/sigma_engine.py ROM PS1_ZIP [--part rng|tables|engine|xref|strikes|all]
"""

import argparse
import csv
import struct
from collections import Counter, defaultdict

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_GP,
                                UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP,
                                UC_MIPS_REG_V0)

from behavior import Machine, RETURN
from layout import DELTA, layout, read_rom, require
from ports import load_ps

K0 = 0x80000000
MASK = 0xFFFFFFFF
CTRL, ACTOR, PLAYER, PACTOR, DATA = 0x180000, 0x181000, 0x182000, 0x183000, 0x184000
KINDS = 30  # actor kinds 0..0x1D index every per-kind table below

# N64 globals (config/symbols.ld)
CURRENT, PLAYER_PTR, DIFFICULTY, PLAYBACK = 0x802ECE20, 0x802C1AC0, 0x802E7DC8, 0x8009AFF6
SCRIPT_LOCK, REACT_LOCK, SAVED_COUNT = 0x800BF2E4, 0x802E82B0, 0x802E7DF4

# Six routines in the same order on both machines: seed, 16-bit step,
# product, uniform 1..n, signed range, per-mille gate.
RNG_N64 = (0x80015E44, 0x80015EA4, 0x80015F28, 0x80015F80, 0x80015FD8, 0x80016008)
RNG_PS1 = (0x80032B78, 0x80032BBC, 0x80032C24, 0x80032C74, 0x80032CC4, 0x80032CF4)
RNG_STATE_N64 = (0x802E823A, 0x800B7574, 0x800B7576, 0x800C11A4)
RNG_STATE_PS1 = (0x800D80DC, 0x800D7B54, 0x800D7B58, 0x800D81A0)
PS1_GP = 0x800D75AC

RESTART, ACTION_EXIT = 0x8007CB84, 0x800328FC
YES, NO = 0x8000, 0x4000


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def s32(v):
    v &= MASK
    return v - (1 << 32) if v & K0 else v


class RandomModel:
    """Pure model of the shared generator. x, b and c are the three halfwords."""

    def __init__(self, a, b):
        self.x, self.b = a & 0xFFFF, b & 0xFFFF
        self.c = int(s16(a) * s16(b) / 3) & 0xFFFF  # truncating signed division
        self.product = 0

    def step(self):
        c, b, x = self.c, self.b, self.x
        r = (c ^ ((x ^ ((b * 32 + c * 8 - 1) & 0xFFFF)) - b)) & 0xFFFF
        self.c = (c + 2 if s16(c + 1) > s16(b) else c + 1) & 0xFFFF
        self.x, self.b = b, r
        return s16(r)

    def word(self):
        first = self.step()
        self.product = s32(first * self.step())
        return self.product

    def uniform(self, n):
        return 0 if n == 0 else (self.word() & MASK) % n + 1

    def spread(self, limit):
        return s32(self.uniform((limit * 2) & MASK) - limit)

    def permille(self, n):
        return YES if ((self.word() & MASK) >> 7) % 1000 < (n & 0xFFFF) else NO


# ---------------------------------------------------------------------------
# Execution helpers


def machine(rom, exe, ps):
    m = Machine(exe if ps else rom[0x1000:0xB4FC0], ps)
    if ps:
        m.cpu.reg_write(UC_MIPS_REG_GP, PS1_GP)
    return m


def half(m, addr, value):
    m.cpu.mem_write(addr & 0x3FFFFF, struct.pack(m.fmt + "H", value & 0xFFFF))


def read_half(m, addr):
    return struct.unpack(m.fmt + "H", m.cpu.mem_read(addr & 0x3FFFFF, 2))[0]


def byte(m, addr, value):
    m.cpu.mem_write(addr & 0x3FFFFF, bytes((value & 0xFF,)))


def word(m, addr, value=None):
    if value is None:
        return m.read(addr & 0x3FFFFF, 1)[0]
    m.write(addr & 0x3FFFFF, [value & MASK])


def run(m, start, *args, stubs=None, limit=20000):
    """Call start. stubs maps an address to a function (cpu, log) -> value or
    to the string 'stop'. A stub returns to ra with v0 set."""
    log, hooks = [], []
    cpu = m.cpu
    for addr, fn in (stubs or {}).items():
        def hook(uc, pc, size, data, fn=fn, addr=addr):
            regs = [uc.reg_read(UC_MIPS_REG_A0 + i) for i in range(4)]
            log.append((addr, regs))
            if fn == "stop":
                uc.emu_stop()
                return
            value = fn(uc, regs)
            if value is not None:
                uc.reg_write(UC_MIPS_REG_V0, value & MASK)
            uc.reg_write(UC_MIPS_REG_PC, uc.reg_read(UC_MIPS_REG_RA))
        hooks.append(cpu.hook_add(UC_HOOK_CODE, hook, begin=addr, end=addr))
    cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
    for i, arg in enumerate(args):
        cpu.reg_write(UC_MIPS_REG_A0 + i, arg & MASK)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    cpu.emu_start(start, RETURN, count=limit)
    for h in hooks:
        cpu.hook_del(h)
    pc = cpu.reg_read(UC_MIPS_REG_PC)
    return cpu.reg_read(UC_MIPS_REG_V0), log, pc


def rng(rom, exe):
    """Execute both images' generators against the model."""
    checked = 0
    seeds = [(0, 0), (1, 1), (0x1234, 0x0567), (-1, 3), (0x7FFF, -0x8000), (-300, 77)]
    for ps in (False, True):
        m = machine(rom, exe, ps)
        seed, step, prod, uni, spread, mille = RNG_PS1 if ps else RNG_N64
        x_addr, b_addr, c_addr, p_addr = RNG_STATE_PS1 if ps else RNG_STATE_N64
        for a, b in seeds:
            run(m, seed, a, b)
            model = RandomModel(a, b)
            require((read_half(m, x_addr), read_half(m, b_addr), read_half(m, c_addr)) ==
                    (model.x, model.b, model.c), ("seed", ps, a, b))
            for i in range(600):
                kind = i % 5
                if kind == 0:
                    got, want = s16(run(m, step)[0]), model.step()
                elif kind == 1:
                    got, want = s32(run(m, prod)[0]), model.word()
                    require(s32(word(m, p_addr)) == want, "published product")
                elif kind == 2:
                    n = (0, 1, 2, 7, 64, 600, 1000, 0xFFFFFFFF)[i % 8]
                    got, want = run(m, uni, n)[0], model.uniform(n)
                    require(n == 0 or 1 <= got <= n, ("uniform range", n, got))
                elif kind == 3:
                    n = (1, 2, 100, 0x7FFF)[i % 4]
                    got, want = s32(run(m, spread, n)[0]), model.spread(n)
                    require(1 - n <= got <= n, ("spread range", n, got))
                else:
                    n = (0, 1, 200, 500, 999, 1000, 0x10064)[i % 7]
                    got, want = run(m, mille, n)[0], model.permille(n)
                require(got == want, ("rng", ps, a, b, i, got, want))
                require((read_half(m, x_addr), read_half(m, b_addr), read_half(m, c_addr)) ==
                        (model.x, model.b, model.c), ("state", ps, i))
                checked += 1
    return checked


# ---------------------------------------------------------------------------
# Static tables


def manifest():
    with open("config/functions.tsv", encoding="utf-8") as f:
        return {int(r["start"], 16): r for r in csv.DictReader(f, delimiter="\t")
                if r["scope"] == "global"}


def rom_word(rom, addr):
    return struct.unpack_from(">I", rom, addr - DELTA)[0]


def rom_half(rom, addr):
    return struct.unpack_from(">H", rom, addr - DELTA)[0]


# Kind-indexed action lists consumed by 80007914 (count word, then entries).
ACTION_LISTS = {
    0x800A32B4: "far band (80004190, distance >= 300)",
    0x800A34C8: "mid band (80004288, 140..299)",
    0x800A370C: "near band (80004390, 120..139)",
    0x800A3948: "close band (800045A8, < 120)",
    0x800A3AF4: "after closing in (80004784)",
    0x800A3CDC: "pursuit fallback (80005104)",
    0x800A3E98: "high-level pursuit (8000534C)",
    0x800A405C: "read by 80006A84 before its exit, never dispatched",
}
# Ten halfwords indexed by clamped level, passed to the per-mille gate.
LEVEL_TABLES = (0x8009A6E4, 0x8009A728, 0x8009A810, 0x8009A850, 0x8009A864)
LEVEL_COUNT = 0x8009A878     # ten halfword history-count thresholds (8000B630)
DECISIONS = (0x8009A6F8, 0x8009A700, 0x8009A708, 0x8009A710, 0x8009A718, 0x8009A720)
REACTION_PAIRS = (0x8009A7B4, 0x8009A7BC, 0x8009A7C4, 0x8009A7D8, 0x8009A7E0, 0x8009A7E8,
                  0x8009A7F0, 0x8009A808, 0x8009A824, 0x8009A82C, 0x8009A834)
FIXED_LISTS = (0x8009A7CC, 0x8009A88C)
REACTIONS = 0x800A4364       # [kind] -> [action high byte] -> [action low byte]
KIND_ENTRY = 0x8009A73C      # [kind] optional process (80008EC4)
KIND_FLAGS = 0x8009A644      # [kind] word ORed into halfword +6BC (80008B00)


def read_list(rom, addr, starts, region):
    count = rom_word(rom, addr)
    require(1 <= count <= 16, ("list count", hex(addr), count))
    entries = [rom_word(rom, addr + 4 * (i + 1)) for i in range(count)]
    for e in entries:
        require(e in starts, ("list entry is not a maintained start", hex(addr), hex(e)))
        region.add(e)
    return entries


def tables(rom):
    starts = manifest()
    report = {}
    targets = set()
    for base, label in ACTION_LISTS.items():
        lists = [rom_word(rom, base + 4 * k) for k in range(KINDS)]
        nxt = rom_word(rom, base + 4 * KINDS)
        # The pointer array ends exactly where the next data begins: the next
        # word is not a pointer to a list below the array.
        require(not (base - 0x400 <= nxt < base), ("array length", hex(base)))
        kinds = {}
        for k, p in enumerate(lists):
            if p:
                require(p < base, ("list precedes its array", hex(base), k))
                kinds[k] = read_list(rom, p, starts, targets)
        report[label] = kinds
    for addr in FIXED_LISTS:
        read_list(rom, addr, starts, targets)
    levels = {}
    for t in LEVEL_TABLES + (LEVEL_COUNT,):
        levels[t] = [rom_half(rom, t + 2 * i) for i in range(10)]
    decisions = []
    for d in DECISIONS:
        chance, pad, entry = rom_half(rom, d), rom_half(rom, d + 2), rom_word(rom, d + 4)
        require(pad == 0 and entry in starts, ("decision", hex(d)))
        decisions.append((chance, entry))
        targets.add(entry)
    pairs = []
    for p in REACTION_PAIRS:
        a, b = rom_word(rom, p), rom_word(rom, p + 4)
        require(a in starts and b in starts, ("reaction pair", hex(p)))
        pairs.append((a, b))
        targets.update((a, b))
    reactions = defaultdict(dict)
    for k in range(KINDS):
        rows = rom_word(rom, REACTIONS + 4 * k)
        if not rows:
            continue
        for high in range(8):
            row = rom_word(rom, rows + 4 * high)
            if not row:
                continue
            require(0x80090000 <= row < REACTIONS, ("reaction row", k, high, hex(row)))
            for low in range(0x40):
                e = rom_word(rom, row + 4 * low)
                if e in starts:
                    reactions[k][(high << 8) | low] = e
                    targets.add(e)
                elif e and not (0x80090000 <= e < 0x800B0000):
                    break
    entries = [rom_word(rom, KIND_ENTRY + 4 * k) for k in range(KINDS)]
    for e in entries:
        require(e == 0 or e in starts, ("kind entry", hex(e)))
    flags = [rom_word(rom, KIND_FLAGS + 4 * k) for k in range(KINDS)]
    return dict(lists=report, levels=levels, decisions=decisions, pairs=pairs,
                reactions=reactions, entries=entries, flags=flags, targets=targets,
                starts=starts)


# ---------------------------------------------------------------------------
# Decision primitives on synthetic controllers


def setup(m):
    m.cpu.mem_write(CTRL, b"\0" * 0x720)
    m.cpu.mem_write(PLAYER, b"\0" * 0x720)
    m.cpu.mem_write(ACTOR, b"\0" * 0x118)
    m.cpu.mem_write(PACTOR, b"\0" * 0x118)
    word(m, CURRENT, K0 + CTRL)
    word(m, PLAYER_PTR, K0 + PLAYER)
    word(m, CTRL + 0x6E0, K0 + ACTOR)
    word(m, PLAYER + 0x6E0, K0 + PACTOR)
    half(m, PLAYBACK, 0)
    byte(m, SCRIPT_LOCK, 0)   # byte flag
    half(m, REACT_LOCK, 0)    # halfword
    half(m, DIFFICULTY, 0)


def level_tables(rom, exe):
    """8000789C clamps difficulty + controller +6D0 into a ten-entry row."""
    m = machine(rom, exe, False)
    setup(m)
    table = 0x8009A6E4
    row = [read_half(m, table + 2 * i) for i in range(10)]
    cases = 0
    for diff in range(0, 8):
        for bias in (-0x8000, -12, -1, 0, 1, 2, 5, 9, 0x7FFF):
            half(m, DIFFICULTY, diff)
            half(m, CTRL + 0x6D0, bias)
            v, log, _ = run(m, 0x8000789C, K0 + table,
                            stubs={0x80016008: lambda uc, r: 0x8000})
            level = s16(diff + bias)
            want = row[9] if level >= 10 else row[max(level, 0)]
            require(log[-1][1][0] == want, ("level index", diff, bias, log[-1][1][0], want))
            cases += 1
    return cases


def action_lists(rom, exe, info):
    """80007914 calls entry k of the list when the uniform draw returns k,
    then leaves through the action exit with the current actor."""
    m = machine(rom, exe, False)
    setup(m)
    cases = 0
    seen = set()
    for kinds in info["lists"].values():
        for entries in kinds.values():
            key = tuple(entries)
            if key in seen:
                continue
            seen.add(key)
            addr = [a for a in range(0x80090000, 0x800A5000, 4)
                    if rom_word(rom, a) == len(entries) and
                    all(rom_word(rom, a + 4 * (i + 1)) == e for i, e in enumerate(entries))][0]
            for k in range(1, len(entries) + 1):
                stops = {e: "stop" for e in entries}
                stubs = {0x80015F80: (lambda uc, r, k=k: k), ACTION_EXIT: "stop", **stops}
                _, log, pc = run(m, 0x80007914, K0 + addr, stubs=stubs)
                require(log[0] == (0x80015F80, log[0][1]) and log[0][1][0] == len(entries),
                        "draw bound")
                require(log[1][0] == entries[k - 1], ("selected entry", k))
                cases += 1
            # If an entry returns, the action exit receives the current actor.
            stubs = {0x80015F80: lambda uc, r: 1, entries[0]: lambda uc, r: 0,
                     ACTION_EXIT: "stop"}
            _, log, _ = run(m, 0x80007914, K0 + addr, stubs=stubs)
            require(log[-1] == (ACTION_EXIT, log[-1][1]) and log[-1][1][0] == K0 + ACTOR,
                    "exit after return")
    return cases


def chance_restarts(rom, exe, info):
    """800061E0 picks one chance row by state and level, 80007970 restarts
    into its entry only when the per-mille gate succeeds."""
    m = machine(rom, exe, False)
    setup(m)
    cases = 0
    rows = dict(zip(DECISIONS, info["decisions"]))
    for lock in ("none", "6AC", "playback", "script"):
        for level in (-3, -1, 0, 1, 2, 3, 4, 5, 6, 7, 9):
            for gate in (YES, NO):
                setup(m)
                half(m, CTRL + 0x6D0, level)
                if lock == "6AC":
                    half(m, CTRL + 0x6AC, 1)
                elif lock == "playback":
                    half(m, PLAYBACK, 1)
                elif lock == "script":
                    byte(m, SCRIPT_LOCK, 1)
                _, log, _ = run(m, 0x800061E0, stubs={0x80016008: lambda uc, r, g=gate: g,
                                                     RESTART: "stop"})
                if lock != "none":
                    want = 0x8009A720
                elif level < 0:
                    want = 0x8009A718
                elif level < 2:
                    want = 0x8009A710
                elif level < 4:
                    want = 0x8009A708
                elif level < 6:
                    want = 0x8009A700
                elif level < 7:
                    want = 0x8009A6F8
                else:
                    want = None
                gates = [r for a, r in log if a == 0x80016008]
                if want is None:
                    require(not log, ("no chance row at level 7+", level))
                else:
                    chance, entry = rows[want]
                    require(gates and gates[0][0] == chance, ("chance", lock, level))
                    restarted = [r for a, r in log if a == RESTART]
                    require(bool(restarted) == (gate == YES), "restart on success only")
                    if restarted:
                        require(word(m, CTRL + 8) == entry and word(m, CTRL + 0x6F0) == entry and
                                word(m, CTRL + 0xC) == K0 + CTRL + 0x620, "restart target")
                cases += 1
    return cases


def bands(rom, exe):
    """80003E68: idle on unseen or dead player, different room or vertical gap
    over 0x6E00; otherwise restart by horizontal pixel distance."""
    m = machine(rom, exe, False)
    cases = 0
    for dx in (0, 1, 119, 120, 139, 140, 299, 300, 5000):
        for sign in (1, -1):
            for case in ("normal", "eye", "dead", "room", "high", "edge"):
                setup(m)
                half(m, PLAYER + 0x654, 0 if case == "dead" else 100)
                half(m, PLAYER + 0x6BC, 0x1000 if case == "eye" else 0)
                if case == "room":
                    half(m, CTRL + 0x6BC, 0x400)
                    half(m, CTRL + 0x6D2, 1)
                dy = {"high": 0x6E01, "edge": 0x6E00}.get(case, 0)
                word(m, ACTOR + 0x30, 0x100000 + dy)
                word(m, PACTOR + 0x30, 0x100000)
                word(m, ACTOR + 0x2C, (0x400000 + sign * dx * 256) & MASK)
                word(m, PACTOR + 0x2C, 0x400000)
                _, log, _ = run(m, 0x80003E68, stubs={0x80005D74: "stop", 0x80007C70: lambda uc, r: 0,
                                                     RESTART: "stop"})
                if case in ("eye", "dead", "room", "high"):
                    require(log[-1][0] == 0x80005D74, ("idle", case, dx))
                else:
                    target = log[-1][1][1]
                    want = (0x800045A8 if dx < 120 else 0x80004390 if dx < 140 else
                            0x80004288 if dx < 300 else 0x80004190)
                    require(log[-1][0] == RESTART and target == want, ("band", dx, hex(target)))
                    require(word(m, CTRL + 0x700) == dx, "distance kept in args[1]")
                cases += 1
    return cases


def reaction_hook(rom, exe, info):
    """80008B48 dispatches the reaction matrix once per new opponent action."""
    m = machine(rom, exe, False)
    cases = 0
    kind, action = next((k, a) for k, row in info["reactions"].items() for a in row)
    entry = info["reactions"][kind][action]
    for case in ("react", "same", "zero", "playback", "script", "dead", "eye", "lock", "room",
                 "room-same"):
        setup(m)
        half(m, ACTOR + 0x78, kind)
        half(m, CTRL + 0x654, 0 if case == "dead" else 50)
        half(m, PLAYER + 0x6AA, 0 if case == "zero" else action)
        half(m, CTRL + 0x6A4, action if case == "same" else 0)
        half(m, PLAYBACK, 1 if case == "playback" else 0)
        byte(m, SCRIPT_LOCK, 1 if case == "script" else 0)
        half(m, PLAYER + 0x6BC, 0x1000 if case == "eye" else 0)
        half(m, REACT_LOCK, 1 if case == "lock" else 0)
        if case.startswith("room"):
            half(m, CTRL + 0x6BC, 0x400)
            half(m, CTRL + 0x6D2, 3)
            half(m, PLAYER + 0x6D2, 3 if case == "room-same" else 4)
        word(m, CTRL + 0x6F0, 0x11110000)
        word(m, CTRL + 0x714, 0x66)
        word(m, CTRL + 0x718, 0x77)
        seen = {}

        def capture(uc, r):
            seen["saved"] = word(m, CTRL + 0x6F0)
            seen["698"], seen["694"] = word(m, CTRL + 0x698), word(m, CTRL + 0x694)
            return 0
        _, log, _ = run(m, 0x80008B48, stubs={entry: capture})
        reacted = any(a == entry for a, _ in log)
        want = case in ("react", "room-same")
        require(reacted == want, ("reaction gate", case))
        marker = word(m, CTRL + 0x6F0)
        if want:
            require(seen["saved"] == entry and (seen["698"], seen["694"]) == (0x66, 0x77),
                    "handler sees its entry and saved args")
            require(marker == 0xABCDEF and read_half(m, CTRL + 0x6A4) == action,
                    "return marker and last action")
        elif case in ("same", "zero"):
            require(marker == 0x51110000, ("bit 30 marker", case, hex(marker)))
        cases += 1
    return cases


def repeat_counter(rom, exe, info):
    """8000B630: count matches of the opponent action among six history
    halfwords, then choose entries[1] at the level threshold, otherwise roll."""
    m = machine(rom, exe, False)
    starts = info["pairs"][0]
    threshold = info["levels"][LEVEL_COUNT]
    hist = 0x802C198A
    cases = 0
    for level in (0, 3, 9):
        for matches in range(7):
            for chance in (YES, NO):
                for second in (YES, NO):
                    setup(m)
                    half(m, CTRL + 0x6D0, level)
                    for i in range(6):
                        half(m, hist + 2 * i, 0x123 if i < matches else 0x321)
                    word(m, CTRL + 0x714, 0x66)
                    word(m, CTRL + 0x718, 0x77)
                    word(m, CTRL + 0x698, 0x16)
                    word(m, CTRL + 0x694, 0x17)
                    rolls = [chance, second]
                    stubs = {0x80016008: lambda uc, r: rolls.pop(0),
                             starts[0]: "stop", starts[1]: "stop"}
                    _, log, _ = run(m, 0x8000B630, 0x123, K0 + 0x8009A7B4, stubs=stubs)
                    require(word(m, CTRL + 0x700) == matches, "match count in args[1]")
                    called = [a for a, _ in log if a in starts]
                    if matches >= threshold[level]:
                        want = starts[1]
                    elif chance == NO:
                        want = None
                    else:
                        want = starts[1] if second == YES else starts[0]
                    require((called[0] if called else None) == want,
                            ("repeat choice", level, matches, chance, second))
                    if want is None:
                        require((word(m, CTRL + 0x714), word(m, CTRL + 0x718)) == (0x16, 0x17),
                                "declined reaction restores args 6 and 7")
                    cases += 1
    return cases


def wait_loops(rom, exe):
    """Return conventions of the bounded polling loops."""
    m = machine(rom, exe, False)
    cases = 0
    for start, kind in ((0x80005F1C, "until-yes"), (0x80005FB8, "until-no"),
                        (0x8000609C, "until-yes-bare")):
        for count in (1, 2, 5):
            for hit in (None, 1, count):
                setup(m)
                calls = {"n": 0}

                def test(uc, r):
                    calls["n"] += 1
                    match = hit is not None and calls["n"] == hit
                    if kind == "until-no":
                        return NO if match else YES
                    return YES if match else NO
                pred = 0x80008740  # any start; replaced by the stub
                stubs = {pred: test, 0x80028794: lambda uc, r: 0, 0x80008430: lambda uc, r: 0,
                         0x80031724: lambda uc, r: 0, 0x8003174C: lambda uc, r: 0,
                         0x80008B48: lambda uc, r: 0}
                v, log, pc = run(m, start, count, pred, stubs=stubs)
                waits = sum(1 for a, _ in log if a == 0x80028794)
                if hit is None or hit > count:
                    require(v == NO and calls["n"] == count, (kind, count, hit, v))
                else:
                    require(v == YES and calls["n"] == hit, (kind, count, hit, v))
                if kind == "until-no":
                    require(waits == calls["n"] - (v == YES), "wait after each failed test")
                else:
                    require(waits == calls["n"], "wait before each test")
                cases += 1
    return cases


def engine(rom, exe, info):
    counts = dict(levels=level_tables(rom, exe), lists=action_lists(rom, exe, info),
                  chance=chance_restarts(rom, exe, info), bands=bands(rom, exe),
                  hook=reaction_hook(rom, exe, info), repeat=repeat_counter(rom, exe, info),
                  waits=wait_loops(rom, exe))
    return counts


# ---------------------------------------------------------------------------
# Direct reference census

FLAGS = {
    0x8009AFF6: "input playback mode",
    0x800BF2E4: "scripted-sequence lock",
    0x800EEC1C: "player hold request",
    0x802E82B0: "reaction gate (no direct writer)",
    0x802E7DE8: "pursuit abort flag",
    0x802E823A: "random state x",
}
LOADS = {0x20: 1, 0x24: 1, 0x21: 2, 0x25: 2, 0x23: 4}
STORES = {0x28: 1, 0x29: 2, 0x2B: 4}


def xref(rom, targets=FLAGS, regions=None):
    regions = regions if regions is not None else layout()[0]
    hits = defaultdict(list)
    for r in regions:
        if r.role != "cpu":
            continue
        hi = {}
        for off in range(r.start, r.end, 4):
            w = struct.unpack_from(">I", rom, off)[0]
            op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
            imm = w & 0xFFFF
            simm = imm - 0x10000 if imm & 0x8000 else imm
            pc = r.vma + off - r.start
            if op == 0x0F:
                hi[rt] = imm << 16
                continue
            if rs in hi and (op in LOADS or op in STORES or op == 0x09):
                addr = (hi[rs] + simm) & MASK
                if addr in targets and op != 0x09:
                    kind = "write" if op in STORES else "read"
                    hits[addr].append((r.name, pc, kind))
            # Any other write to rt invalidates a tracked high half.
            if op in LOADS or op in (0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E):
                hi.pop(rt, None)
            elif op == 0:
                hi.pop((w >> 11) & 31, None)
    return hits


def strike_sites(rom, callee=0x8002BA04, regions=None):
    """Census of direct calls to the strike wrapper. a1 = 1 is a query
    (effects can precede the mode test), 0 a contact request. Only immediates set in the delay
    slot or the four preceding instructions are recognized."""
    regions = regions if regions is not None else layout()[0]
    jal = 0x0C000000 | ((callee >> 2) & 0x3FFFFFF)
    sites = []
    for r in regions:
        if r.role != "cpu":
            continue
        for off in range(r.start, r.end, 4):
            if struct.unpack_from(">I", rom, off)[0] != jal:
                continue
            pc = r.vma + off - r.start
            mode = None
            for d in (4, -4, -8, -12, -16):
                w = struct.unpack_from(">I", rom, off + d)[0]
                if (w >> 26) == 0x09 and (w >> 21) & 31 == 0 and (w >> 16) & 31 == 5:
                    mode = w & 0xFFFF
                    break
                if (w >> 26) == 0 and w & 0x3F == 0x21 and (w >> 11) & 31 == 5 and \
                        (w >> 21) & 31 == 0 and (w >> 16) & 31 == 0:
                    mode = 0
                    break
            sites.append((r.name, pc, mode))
    return sites


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("ps_zip")
    parser.add_argument("--part", choices=("rng", "tables", "engine", "xref", "strikes", "all"),
                        default="all")
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    exe, _ = load_ps(args.ps_zip)
    if args.part in ("rng", "all"):
        print(f"PASS rng: {rng(rom, exe)} N64 and PS1 results agree with the model")
    info = tables(rom)
    if args.part in ("tables", "all"):
        lists = info["lists"]
        per = {label: len(k) for label, k in lists.items()}
        n_entries = sum(len(e) for k in lists.values() for e in k.values())
        print(f"PASS tables: {len(lists)} kind arrays, {per}")
        print(f"  {n_entries} list slots, {len(info['targets'])} distinct maintained targets, "
              f"{sum(len(v) for v in info['reactions'].values())} reaction slots over "
              f"{len(info['reactions'])} kinds, {len(info['decisions'])} chance rows, "
              f"{len(info['pairs'])} reaction pairs")
        if args.verbose:
            for t, row in info["levels"].items():
                print(f"  level {t:08X}: {row}")
            for k, row in sorted(info["reactions"].items()):
                print(f"  kind {k:2d}: " + " ".join(f"{a:03X}>{e:08X}" for a, e in sorted(row.items())))
            for label, kinds in lists.items():
                print(f"  {label}: " + "; ".join(f"{k:X}:{','.join(f'{e:08X}' for e in v)}"
                                                 for k, v in kinds.items()))
    if args.part in ("engine", "all"):
        print(f"PASS engine: {engine(rom, exe, info)}")
    if args.part in ("xref", "all"):
        hits = xref(rom)
        for addr, label in FLAGS.items():
            c = Counter(k for _, _, k in hits[addr])
            print(f"  {addr:08X} {label}: {dict(c)} "
                  + " ".join(f"{s.replace('overlay_', '')}:{pc:08X}{k[0]}" for s, pc, k in hits[addr]
                             if k == "write"))
    if args.part in ("strikes", "all"):
        sites = strike_sites(rom)
        modes = Counter(m for _, _, m in sites)
        ai = [s for s in sites if s[0] == "global" and 0x80003B54 <= s[1] < 0x8000D080]
        print(f"  8002BA04 direct calls: {len(sites)} {dict(modes)}; decision engine "
              f"{len(ai)} {dict(Counter(m for _, _, m in ai))}")


if __name__ == "__main__":
    main()
