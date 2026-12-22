"""Operation Sigma II: character tables, reaction catalog and combat probes.

Read-only checks against the private N64 image. Nothing is written to it.

* ``tables``: decode the button maps, per-kind button handlers, special-move
  records, transfer tables, ordinary move table, combo records, strike records,
  reaction tables, throw table and kind-indexed resource tables. Every code
  pointer must start a known function.
* ``catalog``: execute every reaction, block, ordinary move and throw entry
  with all callees replaced by recorders. Reports the preamble arguments,
  launch or push values, animation slots and damage each one requests.
* ``probe``: execute the shared primitives (input matching, conditions, combo
  selection, preamble, wall and side tests, action start, get-up, button event)
  on synthetic controllers.

A recorder returns immediately, so the catalog describes the requests made by
one entry. It does not observe a running fight.

Usage: python3 tools/sigma2_characters.py ROM [--part tables|catalog|probe|all] [--markdown]
"""

import argparse
import csv
import struct
from collections import defaultdict
from pathlib import Path

from unicorn import UC_HOOK_CODE, UcError
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_SP, UC_MIPS_REG_V0)

from behavior import RETURN
from layout import DELTA, read_rom, require
from sigma_engine import (ACTOR, CTRL, CURRENT, K0, KINDS, MASK, NO, PACTOR, PLAYER,
                          PLAYER_PTR, YES, byte, half, machine, read_half, run, s16, s32,
                          setup, word)

CODE_START, CODE_END = 0x80000400, 0x800946B0
RESTART = 0x8007CB84           # scheduler restart: a0 = &controller->entry
WAIT, FLIP = 0x80028794, 0x8003188C
PLAYER_STATE = 0x80028F3C
ENEMY_ROOT = 0x80003B54

# Actor and controller offsets used below (src/n64/include/actors.h)
KIND, RENDER, FLAGS = 0x78, 0x8C, 0x64

# Data tables
EVENT_PRESS, EVENT_RELEASE = 0x800A09C4, 0x800A0CC4
EVENTS = ("HP", "LP", "Block", "HK", "LK", "Run", "6", "7", "8", "9", "10", "Turn")
INPUT_MAPS = {"empty": 0x8009F988, "somersault": 0x8009F9A0, "attached": 0x8009F9B8,
              "crouch": 0x8009F9D0, "standing": 0x8009F9E8, "vertical jump": 0x8009FA00}
RECORDS = {"HP": 0x800B1028, "LP": 0x800B0F0C, "LK": 0x800B0F68, "HK": 0x800B0F98,
           "unused right": 0x800B0FC8, "unused left": 0x800B0FF8}
TRANSFER, SPECIALS, MOVES = 0x800A1050, 0x800A14E0, 0x8009FB08
COMBO_HP, COMBO_KICK, COMBO_TEST, COMBO_STRIKE = 0x800A1060, 0x800A10D8, 0x800A1170, 0x800B0D48
STRIKES, STRIKE_LOW, STRIKE_HIGH = 0x800AF340, 0x800AF3F0, 0x800B0E90
REACTIONS, BLOCKS, SUBTYPES = 0x800A1190, 0x800A1290, 0x800A1300
BLOCK_HOOKS, HIT_HOOKS, THROWS = 0x800A132C, 0x800A13A4, 0x800A1540
KIND_TABLES = {  # name: (address, element size)
    "package slot": (0x800A0324, 4), "fighter package slot": (0x800B14C0, 4),
    "normal palette": (0x800B13D0, 4), "frozen palette": (0x800B1448, 4),
    "defeat palette": (0x800B1538, 4), "depth": (0x8009F748, 4), "experience": (0x8009F7C0, 4),
    "idle period": (0x8009F84C, 1), "floor offset": (0x8009FACC, 2), "sweep period": (0x8009FB8C, 2),
    "traits": (0x8009A644, 4), "combo first slot": (0x800A1150, 1),
}

# Functions
PREAMBLE, AWAY, TOWARD, SET_VX, AIR = 0x80053028, 0x80032734, 0x80031CA8, 0x8002B1EC, 0x800321D0
SELECT, SECOND, PRIMARY, START = 0x8002FE54, 0x80030378, 0x80030E98, 0x80030484
STRIKE, WINDOW, DAMAGE, LET_GO = 0x8002BA04, 0x8002E978, 0x8002E1FC, 0x8005BB30
STUMBLE, BLOCK_STUN, BLOCK_SHAKE = 0x800534BC, 0x80053A4C, 0x80053C0C
HARD, KNOCKDOWN, GETUP, EXIT, THAW = 0x80054158, 0x800541D4, 0x80054218, 0x800328FC, 0x80055B18
TIER, FIND, INSTALL = 0x80074FBC, 0x80028510, 0x80032CD4
UNMAPPED = {0x8004BD28}     # entry kept in assembly at this checkpoint


# ---------------------------------------------------------------------------
# Pure decoders. ``load`` maps a virtual address and struct code to one value.


class Image:
    def __init__(self, rom, delta=DELTA):
        self.rom, self.delta = rom, delta

    def get(self, addr, code):
        return struct.unpack_from(">" + code, self.rom, addr - self.delta)[0]

    def u8(self, addr):
        return self.get(addr, "B")

    def u16(self, addr):
        return self.get(addr, "H")

    def u32(self, addr):
        return self.get(addr, "I")


def special_records(img, addr):
    """44-byte records up to a zero first mask. The first halfword of the list
    is the age limit. Actors facing right read from entry 1, left from entry 7."""
    out = []
    while img.u16(addr):
        words = [img.u16(addr + 0x10 + 2 * i) for i in range(14)]
        require(0 in words[1:7] and 0 in words[7:], ("unterminated sequence", hex(addr)))
        out.append(dict(addr=addr, masks=(img.u16(addr), img.u16(addr + 2)), mode=img.u32(addr + 4),
                        test=img.u32(addr + 8), entry=img.u32(addr + 12), limit=words[0],
                        right=words[1:1 + words[1:7].index(0)],
                        left=words[7:7 + words[7:].index(0)]))
        addr += 0x2C
    return out


def packed(value):
    """Combo animation halfword: table (0 primary, 1 secondary), slot, phase."""
    return value >> 15, value >> 8 & 0x7F, value & 0xFF


def combo_alternatives(img, addr, bound=16):
    """16-byte records up to and including the first with window bit 15."""
    out = []
    for _ in range(bound):
        window, anim, timing, recovery, strike, pad, high, low = (
            img.u16(addr + 2 * i) for i in range(8))
        link = high << 16 | low
        out.append(dict(addr=addr, last=bool(window & 0x8000), window=window & 0xFF,
                        event=timing & 0xF, rate=timing >> 8, strike=strike >> 8,
                        test=strike & 0xFF, animation=anim, recovery=recovery, link=link))
        if window & 0x8000:
            return out
        addr += 16
    raise ValueError(f"unterminated combo alternatives at {addr:08X}")


def combo_graph(img, first):
    """Follow links. A negative link is a record, a sentinel animation makes it
    a process, anything else is a recovery time."""
    seen, todo = {}, [first]
    while todo:
        addr = todo.pop()
        if addr in seen:
            continue
        seen[addr] = combo_alternatives(img, addr)
        for r in seen[addr]:
            if r["animation"] != 0x1111 and r["link"] & K0:
                todo.append(r["link"])
    return seen


def strike_record(img, addr):
    x, y, w, h = (s16(img.u16(addr + 2 * i)) for i in range(4))
    reaction, damage, flags, trailer = (img.u16(addr + 8 + 2 * i) for i in range(4))
    return dict(addr=addr, box=(x, y, w, h), reaction=reaction >> 8, block=reaction & 0xFF,
                damage=damage >> 8, chip=damage & 0xFF, flags=flags, trailer=trailer)


def strike_table(img, kind, starts):
    """Pointers from the kind's table to the next table or the first
    non-record word. The image stores no explicit count."""
    base = img.u32(STRIKES + 4 * kind)
    out = []
    while base:
        addr = base + 4 * len(out)
        value = img.u32(addr)
        if (out and addr in starts) or value & 1 or not STRIKE_LOW <= value < STRIKE_HIGH:
            break
        out.append(strike_record(img, value))
    return out


def decode(rom):
    img = Image(rom)
    starts = {img.u32(STRIKES + 4 * k) for k in range(KINDS)} - {0}
    info = {
        "maps": {n: [img.u16(a + 2 * i) for i in range(12)] for n, a in INPUT_MAPS.items()},
        "press": [[img.u32(img.u32(EVENT_PRESS + 4 * e) + 4 * k) for k in range(KINDS)] for e in range(12)],
        "release": [[img.u32(img.u32(EVENT_RELEASE + 4 * e) + 4 * k) for k in range(KINDS)] for e in range(12)],
        "records": {n: special_records(img, a) for n, a in RECORDS.items()},
        "transfer": [img.u32(TRANSFER + 4 * i) for i in range(3)],
        "specials": [img.u32(SPECIALS + 4 * i) for i in range(22)],
        "moves": [img.u32(MOVES + 4 * i) for i in range(25)],
        "combos": {n: {k: combo_graph(img, img.u32(a + 4 * k)) for k in range(KINDS) if img.u32(a + 4 * k)}
                   for n, a in (("punch", COMBO_HP), ("kick", COMBO_KICK))},
        "combo_tests": [img.u32(COMBO_TEST + 4 * i) for i in range(8)],
        "strikes": {k: strike_table(img, k, starts) for k in range(KINDS)},
        "reactions": [img.u32(REACTIONS + 4 * i) for i in range(0x5D)],
        "subtypes": [img.u32(SUBTYPES + 4 * i) for i in range(5)],
        "throws": [img.u32(THROWS + 4 * k) for k in range(KINDS)],
        "hooks": [img.u32(a + 4 * k) for a in (BLOCK_HOOKS, HIT_HOOKS) for k in range(KINDS)],
        "kinds": {n: [{1: img.u8, 2: img.u16, 4: img.u32}[s](a + s * k) for k in range(KINDS)]
                  for n, (a, s) in KIND_TABLES.items()},
    }
    return info


def known_functions():
    with open("config/functions.tsv", encoding="utf-8") as f:
        return {int(r["start"], 16): r["name"] for r in csv.DictReader(f, delimiter="\t")
                if r["scope"] == "global"}


def tables(rom):
    info, names = decode(rom), known_functions()
    pointers = [p for part in ("press", "release") for row in info[part] for p in row if p]
    pointers += [p for part in ("transfer", "specials", "moves", "combo_tests", "reactions", "throws")
                 for p in info[part] if p]
    pointers += [r[k] for rows in info["records"].values() for r in rows for k in ("test", "entry")]
    for graphs in info["combos"].values():
        for g in graphs.values():
            pointers += [r["link"] for rows in g.values() for r in rows if r["animation"] == 0x1111]
    unknown = {p for p in pointers} - set(names) - UNMAPPED
    require(not unknown, ("table pointer is not a function start", [hex(p) for p in unknown]))
    require(not any(info["hooks"]), "stock kind hooks are empty")
    require(max(max(m) for m in info["maps"].values()) < 25, "request slot bound")
    require(BLOCKS == REACTIONS + 4 * 0x40, "block table is the reaction table from 0x40")
    for kind, rows in info["strikes"].items():
        for i, r in enumerate(rows):
            require(r["reaction"] < 0x40 and r["block"] < 0x1C, ("strike range", kind, i))
            require(info["reactions"][r["reaction"]] and info["reactions"][0x40 + r["block"]],
                    ("strike reaction is null", kind, i))
    return info, names, len(pointers)


# ---------------------------------------------------------------------------
# Shallow execution: run one function, record and skip every callee.


def callees(rom):
    out = set()
    for off in range(CODE_START - DELTA, CODE_END - DELTA, 4):
        w = struct.unpack_from(">I", rom, off)[0]
        if w >> 26 == 3:
            out.add(K0 | (w & 0x3FFFFFF) << 2)
    return out


def shallow(m, start, *args, entries=(), allow=(), returns=None, stops=(), waits=400, limit=60000):
    """Run start. A callee outside ``allow`` is logged with four registers and
    two stack arguments and returns ``returns[callee]`` (default 0x4000).
    Execution ends at ``stops``, at a scheduler restart or after ``waits``."""
    log, cpu, count = [], m.cpu, [0]
    returns = returns or {}
    stops = set(stops) | {RESTART}
    allow = set(allow) | {start}

    def hook(uc, pc, size, data):
        if pc not in entries and pc not in stops or pc in allow:
            return
        sp = uc.reg_read(UC_MIPS_REG_SP)
        regs = [uc.reg_read(UC_MIPS_REG_A0 + i) for i in range(4)] + [
            struct.unpack(">I", uc.mem_read((sp + 0x10 + 4 * i) & 0x3FFFFF, 4))[0] for i in range(2)]
        log.append((pc, regs))
        if pc == WAIT:
            count[0] += 1
        if pc in stops or count[0] > waits:
            uc.emu_stop()
            return
        value = returns.get(pc, NO)
        uc.reg_write(UC_MIPS_REG_V0, (value(uc, regs) if callable(value) else value) & MASK)
        uc.reg_write(UC_MIPS_REG_PC, uc.reg_read(UC_MIPS_REG_RA))

    handle = cpu.hook_add(UC_HOOK_CODE, hook, begin=CODE_START, end=CODE_END)
    cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
    for i, arg in enumerate(args):
        cpu.reg_write(UC_MIPS_REG_A0 + i, arg & MASK)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    try:
        cpu.emu_start(start, RETURN, count=limit)
    except UcError as error:
        raise ValueError(f"{start:08X}: {error} at {cpu.reg_read(UC_MIPS_REG_PC):08X}") from error
    finally:
        cpu.hook_del(handle)
    return cpu.reg_read(UC_MIPS_REG_V0), log, cpu.reg_read(UC_MIPS_REG_PC)


def fighters(m, kind=14, attacker=4, player=False):
    """Enemy (or player) victim at X 0x200, opponent at X 0x100."""
    setup(m)
    me, foe = (PLAYER, CTRL) if player else (CTRL, PLAYER)
    mine, other = (PACTOR, ACTOR) if player else (ACTOR, PACTOR)
    word(m, CURRENT, K0 + me)
    half(m, mine + KIND, kind)
    half(m, other + KIND, attacker)
    word(m, mine + 0x2C, 0x20000)
    word(m, other + 0x2C, 0x10000)
    for c, a, f, fa in ((me, mine, foe, other), (foe, other, me, mine)):
        word(m, c + 0x63C, K0 + fa)
        word(m, c + 0x640, K0 + f)
        word(m, c + 0x6B4, 0x9000)
        half(m, c + 0x654, 100)
        word(m, c + 0x638, K0 + c + 0x700)
        word(m, c + 0x680, K0 + f)
    half(m, CTRL + 0x6D8, 2)
    half(m, PLAYER + 0x6D8, 1)
    half(m, PLAYER + 0x6BE, 1)
    word(m, 0x802E73DC, K0 + PACTOR)
    word(m, 0x802C194C, K0 + foe)
    return me, mine, foe, other


# Shared endings where a catalog entry stops.
LANDINGS = {HARD: "hard landing", KNOCKDOWN: "knockdown landing", GETUP: "get-up", EXIT: "action exit",
            BLOCK_STUN: "block return", THAW: "thaw"}
# Straight-line pieces that a catalog entry continues into.
PIECES = {0x8005163C, 0x80051EB0, 0x80053880, 0x800538A0, STUMBLE}


def reaction_entry(m, entries, start, kind=14, attacker=4):
    fighters(m, kind, attacker)
    seen = dict(preamble=None, action=None, motion=[], land=None, slots=[], shake=False, chain=[])
    todo, done = [start], set()
    while todo:
        pc = todo.pop()
        if pc in done:
            break
        done.add(pc)
        _, log, end = shallow(m, pc, entries=entries, allow=PIECES | {AWAY, 0x80032C98},
                            stops=LANDINGS, waits=80,
                            returns={0x80031DDC: NO, 0x80034A20: NO, 0x80055FBC: NO, 0x8001C528: MASK, 0x8001C2B4: MASK})
        if end == RETURN:
            seen["land"] = RETURN
        for callee, a in log:
            if callee == PREAMBLE and seen["preamble"] is None:
                seen["preamble"] = (a[0] & 0xFFFF, a[1], a[2] & 0xFFFF, a[3])
            elif callee == SET_VX:
                # The opponent is on the left, so a positive value moves away.
                if not seen["motion"] or seen["motion"][-1] != ("push", s32(a[1])):
                    seen["motion"].append(("push", s32(a[1])))
            elif callee == AIR:
                seen["motion"].append(("launch", s32(a[1]), s32(a[2]), s32(a[3])))
            elif callee == PRIMARY:
                seen["slots"].append(a[1] & 0xFFFF)
            elif callee == SELECT and not a[0] & 0xFFFF:
                seen["slots"].append(a[1] & 0xFFFF)
            elif callee == SECOND:
                seen["slots"].append(a[0] & 0xFFFF)
            elif callee == 0x800556A4:
                seen["shake"] = True
            elif callee in LANDINGS:
                seen["land"] = callee
            elif callee == RESTART:
                target = word(m, (word(m, CURRENT) & 0x3FFFFF) + 8)
                seen["chain"].append(target)
                if target != PLAYER_STATE:
                    todo.append(target)
    return seen


def catalog(rom, info):
    m = machine(rom, None, False)
    entries = callees(rom)
    reactions = {}
    for target in dict.fromkeys(p for p in info["reactions"] if p):
        reactions[target] = reaction_entry(m, entries, target)

    moves = {}
    for i, target in enumerate(info["moves"]):
        if not target:
            continue
        fighters(m, 4, 14, player=True)
        _, log, _ = shallow(m, target, entries=entries, allow={0x80033880, 0x800338E8}, waits=300)
        window = next(a for pc, a in log if pc == WINDOW)
        moves[i] = dict(entry=target, record=s16(read_half(m, PLAYER + 0x6C2)), mode=window[0] & 0xFFFF,
                        rate=window[1] & 0xFFFF, action=window[2] & 0xFFFF, slot=s16(window[3]),
                        polls=window[4] & 0xFFFF, strike=window[5] & 0xFFFF)
        require(moves[i]["record"] == moves[i]["strike"], ("published strike record", i))

    throws = {}
    for kind, target in enumerate(info["throws"]):
        if not target:
            continue
        fighters(m, kind, 4 if kind != 4 else 14, player=kind == 4)
        amounts = []

        def damage(uc, regs):
            amounts.append(struct.unpack(">H", uc.mem_read(regs[1] & 0x3FFFFF, 2))[0])
            return NO

        _, log, _ = shallow(m, target, entries=entries, returns={DAMAGE: damage}, stops=(EXIT,))
        release = [a[0] for pc, a in log if pc == LET_GO]
        require(len(release) == 1, ("one release per throw", kind, release))
        fighters(m, 14, kind)
        _, tail, _ = shallow(m, release[0], entries=entries, returns={DAMAGE: damage}, stops=(KNOCKDOWN,))
        launch = next(a for pc, a in tail if pc == AIR)
        throws[kind] = dict(entry=target, release=release[0], damage=amounts,
                            launch=(s32(launch[1]), s32(launch[2]), s32(launch[3])))
    return dict(reactions=reactions, moves=moves, throws=throws)


# ---------------------------------------------------------------------------
# Primitive probes


PRESS_RING, RELEASE_RING = 0x801AF3B0, 0x802C0C20
DATA_CURSOR = 0x184000
NOW, BUTTONS, STAGE, FACE_LEFT = 0x802C0CE8, 0x800BF2EE, 0x8009A910, 0x10


def put_history(m, tokens, times, newest=5):
    """Newest first in slots 1..22 of the player's ring for this token class."""
    ring = RELEASE_RING if tokens and tokens[0] >= 6 else PRESS_RING
    m.cpu.mem_write(ring & 0x3FFFFF, b"\0" * 0x60)
    word(m, ring, newest)
    index = newest
    for token, when in zip(tokens, times):
        index = 22 if index == 1 else index - 1
        word(m, ring + 4 * index, token << 16 | (when & 0xFFFF))


def special_inputs(rom, info):
    """Run the matcher 80049E60 for every stock record and both facings."""
    m, cases = machine(rom, None, False), 0
    for rows in info["records"].values():
        for r in rows:
            for facing in (0, FACE_LEFT):
                seq = r["left"] if facing else r["right"]
                for case in ("match", "edge", "late", "wrong", "extra button", "missing button", "wrap"):
                    fighters(m, 4, 14, player=True)
                    half(m, PACTOR + RENDER, facing)
                    word(m, NOW, 0x5000)
                    held = r["masks"][0]
                    if case == "extra button":
                        held |= 0x04
                    if case == "missing button":
                        held = 0
                    half(m, BUTTONS, held)
                    oldest = 0x5000 - {"edge": r["limit"], "late": r["limit"] + 1}.get(case, 3)
                    times = [0x5000 - 1] * (len(seq) - 1) + [oldest]
                    tokens = list(seq)
                    if case == "wrong":
                        tokens[-1] = 11
                    put_history(m, tokens, times, 2 if case == "wrap" else 9)
                    v, _, pc = run(m, 0x80049E60, *r["masks"], r["addr"] + 0x10)
                    require(pc == RETURN, "matcher returned")
                    # Only buttons outside the mask reject. The press event supplies
                    # the required one, so an empty button word still matches.
                    want = NO if case in ("late", "wrong", "extra button") else YES
                    require(v & 0xFFFF == want, ("special input", hex(r["addr"]), facing, case, hex(v)))
                    cases += 1
    return cases


def special_conditions(rom):
    """Tier, mana and state gates of the stock special conditions."""
    m, cases = machine(rom, None, False), 0
    gates = {  # test: (minimum tier, minimum mana, mana spent on success)
        0x8004A434: (3, 0, 0), 0x8004A4A4: (3, 0, 0), 0x8004A684: (9, 0xA6, 0xA6),
        0x8005A9AC: (8, 0x80, 0), 0x8004A22C: (5, 0x60, 0x60), 0x8004A304: (1, 0x20, 0)}
    for test, (tier, mana, cost) in gates.items():
        for have_tier in range(0, 11):
            for have_mana in {0, max(mana - 1, 0), mana, 0xFF}:
                fighters(m, 4, 14, player=True)
                half(m, PLAYER + 0x656, have_mana)
                word(m, PACTOR + 0x30, 0x9000)
                word(m, NOW, 0x5000)
                word(m, STAGE, 0)   # the image starts at 1, where the clone is refused
                v, _, _ = run(m, test, stubs={
                    TIER: lambda uc, r, t=have_tier: t, FIND: lambda uc, r: 0,
                    0x8001C2B4: lambda uc, r: 3, 0x8001C424: lambda uc, r: 0})
                ok = have_tier >= tier and have_mana >= mana
                require((v & 0xFFFF == YES) == ok, ("condition", hex(test), have_tier, have_mana, hex(v)))
                left = read_half(m, PLAYER + 0x656)
                require(left == have_mana - (cost if ok else 0), ("mana", hex(test), have_mana, left))
                cases += 1
    return cases


def slide_chords(rom):
    """80049D14 is reached only for back, the exact buttons, tier and mana."""
    m, cases = machine(rom, None, False), 0
    for test, buttons, tier, mana, entry, repeat in (
            (0x8003C9F8, 0xC8, 2, 0, 0x8003CFAC, 0x210), (0x8003CAF4, 0x98, 7, 0x60, 0x8005A5C0, 0x215)):
        base = dict(back=True, buttons=buttons, tier=tier, mana=mana, action=0, lock=0, since=0x40, left=False)
        changes = [{}, {"left": True}, {"back": False}, {"buttons": buttons | 0x10 if buttons == 0xC8 else 0xD8},
                   {"buttons": buttons & ~8}, {"tier": tier - 1}, {"action": repeat}, {"action": 0x1E},
                   {"action": 0x1F}, {"action": 0x30F}, {"lock": 1}, {"since": 0x3F}]
        if mana:
            changes.append({"mana": mana - 1})
        for change in changes:
            s = {**base, **change}
            fighters(m, 4, 14, player=True)
            half(m, PACTOR + RENDER, FACE_LEFT if s["left"] else 0)
            back = 0x2000 if s["left"] else 0x8000
            half(m, PLAYER + 0x700, back if s["back"] else 0)
            half(m, BUTTONS, s["buttons"])
            half(m, PLAYER + 0x656, s["mana"])
            half(m, PLAYER + 0x6AA, s["action"])
            half(m, 0x800BF308, s["lock"])
            word(m, NOW, 0x5000)
            word(m, 0x802E7230, 0x5000 - s["since"])
            _, log, _ = run(m, test, stubs={TIER: lambda uc, r, t=s["tier"]: t, 0x80049D14: "stop",
                                            0x80032AF8: lambda uc, r: 0})
            hit = [r for pc, r in log if pc == 0x80049D14]
            want = not change or change == {"left": True}
            require(bool(hit) == want and (not hit or hit[0][1] == entry), ("slide", hex(test), change))
            cases += 1
    return cases


STAMPS = (0x802E8294, 0x802E7E04, 0x800C11D0, 0x800C1240, 0x800C11EE)


def combo_inputs(rom, info):
    """8004D764 on every alternative set of every stock combo."""
    m, cases = machine(rom, None, False), 0
    sets = {a: rows for graphs in info["combos"].values() for g in graphs.values() for a, rows in g.items()}
    held = {1: "back", 3: "toward", 4: "down", 6: "up"}
    for addr, rows in sets.items():
        for event in range(5):
            for direction in (None, "back", "toward", "down", "up"):
                for extra in (0, 1, 2):
                    fighters(m, 4, 14, player=True)
                    # Opponent on the left and the player facing it.
                    half(m, PACTOR + RENDER, FACE_LEFT)
                    word(m, PLAYER + 0x71C, 0)
                    half(m, PLAYER + 0x700, {None: 0, "back": 0x2000, "toward": 0x8000,
                                            "down": 0x4000, "up": 0x1000}[direction])
                    for s in STAMPS:
                        half(m, s, 0)
                    pressed = [event] + [e for e in range(5) if e != event][:extra]
                    for e in pressed:
                        half(m, STAMPS[e], 7)
                    word(m, DATA_CURSOR, addr)
                    v, _, _ = run(m, 0x8004D764, K0 + DATA_CURSOR,
                                  stubs={0x80031DDC: lambda uc, r: NO})
                    previous = 0
                    others = sum(1 for e in pressed if e != previous)
                    want = next((r for r in rows if r["event"] in pressed and others < 2 and
                                 (not r["test"] or r["test"] in (5, 8) or
                                  held.get(r["test"]) == direction)), None)
                    require((v & 0xFFFF == YES) == bool(want), ("combo", hex(addr), pressed, direction))
                    if want:
                        require(word(m, DATA_CURSOR) == want["addr"], ("combo cursor", hex(addr)))
                    cases += 1
    return cases


def preamble(rom, info, entries):
    """Action, counters and handler order of reaction_preamble."""
    m, cases = machine(rom, None, False), 0
    airborne, finish = 0x80000400, 0x80000500   # never run: recorded and skipped
    for mode in (0, 1, 2):
        for air in (0, 1):
            for kind, subtype in ((14, 0), (14, 2), (0x1D, 0), (0x1D, 1), (0x1D, 2)):
                fighters(m, kind)
                half(m, CTRL + 0x6B2, air)
                half(m, CTRL + 0x6CC, 3)
                half(m, CTRL + 0x6CA, 5)
                half(m, CTRL + 0x6AA, 0x111)
                word(m, CTRL + 0x714, 0x12300)
                _, log, pc = shallow(m, PREAMBLE, mode, airborne, subtype, finish,
                                     entries=entries | {airborne, finish} | set(info["subtypes"][1:3]),
                                     allow={0x80053674, 0x800536B0, 0x80053520, 0x8002B690, 0x800536F8})
                called = [p for p, _ in log]
                require(pc == RETURN, "preamble returned")
                require((airborne in called) == (air and mode != 1), ("airborne handler", mode, air))
                require(called[-1] == finish, "finish handler is last")
                action = read_half(m, CTRL + 0x6AA)
                require(action == (0x111 if mode == 1 else 0x503), ("preamble action", mode))
                combo = 0 if mode == 1 else 4
                if subtype and kind == 0x1D:
                    require(info["subtypes"][subtype] in called, "kind 0x1D substitute")
                    combo = (combo - 1) & 0xFFFF
                require(read_half(m, CTRL + 0x6CC) == combo, ("hit count", mode, kind, subtype))
                require(read_half(m, CTRL + 0x6CA) == 5 + (mode == 1), "streak count")
                require((0x80031EF0 in called) == (mode != 2) and (0x80031F70 in called) == (mode == 2),
                        "facing rule")
                cases += 1
    return cases


def geometry(rom):
    """Side, facing, velocity and wall helpers."""
    m, cases = machine(rom, None, False), 0
    for player in (False, True):
        for right in (False, True):
            for facing in (0, FACE_LEFT):
                me, mine, foe, other = fighters(m, 4 if player else 14, 14 if player else 4, player)
                word(m, other + 0x2C, 0x30000 if right else 0x10000)
                half(m, mine + RENDER, facing)
                found = {FIND: lambda uc, r: K0 + CTRL if r[0] == 2 else 0}
                side, _, _ = run(m, 0x80031DDC, K0 + me, stubs=found)
                require(side & 0xFFFF == (YES if right else NO), ("side", player, right, hex(side)))
                _, log, _ = run(m, 0x80031EF0, K0 + mine, stubs={**found, FLIP: lambda uc, r: 0})
                flipped = any(pc == FLIP for pc, _ in log)
                require(flipped == ((facing == 0) != right), ("face opponent", right, facing))
                for helper, sign in ((TOWARD, 1), (AWAY, -1)):
                    _, log, _ = run(m, helper, K0 + me, K0 + mine, 0x4000,
                                    stubs={**found, SET_VX: lambda uc, r: 0})
                    speed = [s32(r[1]) for pc, r in log if pc == SET_VX][0]
                    require(speed == 0x4000 * sign * (1 if right else -1), ("velocity sign", hex(helper)))
                for helper, ahead in ((0x80052788, False), (0x80052810, True)):
                    for left_wall, right_wall in ((50, 500), (500, 50), (129, 130), (130, 129)):
                        def walls(uc, r, a=left_wall, b=right_wall):
                            uc.mem_write(r[1] & 0x3FFFFF, struct.pack(">I", a))
                            uc.mem_write(r[2] & 0x3FFFFF, struct.pack(">I", b))
                        v, _, _ = run(m, helper, K0 + me, 130, 0, stubs={**found, 0x80034C8C: walls})
                        distance = right_wall if right == ahead else left_wall
                        require((v & 0xFFFF == YES) == (distance < 130), ("wall", hex(helper), right))
                        cases += 1
                cases += 4
    return cases




def action_start(rom, entries):
    """Ordinary and special action starts, and the shared strike window."""
    m, cases = machine(rom, None, False), 0
    for start, snaps in ((0x80032880, True), (0x80049F90, False)):
        for floor in (0x9000, 40000):
            fighters(m, 4, 14, player=True)
            word(m, PACTOR + 0x30, 0x1234)
            word(m, PLAYER + 0x6B4, floor)
            _, log, _ = shallow(m, start, K0 + PACTOR, entries=entries)
            called = {pc: a for pc, a in log}
            require(word(m, PACTOR + FLAGS) & 4 and read_half(m, PLAYER + 0x6BE) & 0x10, "action flags")
            require(called[0x8002B05C][1] == INPUT_MAPS["empty"], "empty input map")
            want = floor if snaps and floor < 30000 else 0x1234
            require(word(m, PACTOR + 0x30) == want, ("floor snap", hex(start), floor))
            require((0x80031EF0 in called) != snaps, "special start faces opponent")
            cases += 1
    for hit_at in (0, 1, 5, None):
        fighters(m, 4, 14, player=True)
        tries = []

        def strike(uc, r):
            tries.append(r[0])
            return YES if len(tries) - 1 == hit_at else NO
        word(m, 0x1C0010, 6)
        word(m, 0x1C0014, 3)
        v, log, _ = shallow(m, WINDOW, 2, 4, 0x123, 9, entries=entries, returns={STRIKE: strike})
        require(v & 0xFFFF == (NO if hit_at is None else YES), ("window result", hit_at))
        require(len(tries) == (6 if hit_at is None else hit_at + 1), ("window polls", hit_at, len(tries)))
        require(read_half(m, PLAYER + 0x6AA) == 0x123, "window action")
        cases += 1
    return cases


def get_up(rom, entries):
    """Player restart requests from held input, and the enemy root restart."""
    m, cases = machine(rom, None, False), 0
    for slot in (0x21, 0x22):
        for held, request in ((0x4000, 0x12), (0, None)):
            fighters(m, 4, 14, player=True)
            half(m, PLAYER + 0x700, held)
            word(m, PLAYER + 0x6E4, K0 + DATA_CURSOR)
            word(m, DATA_CURSOR, 1)
            _, log, _ = shallow(m, GETUP, slot, entries=entries, returns={0x80055FBC: YES},
                                stops=(EXIT,), waits=3)
            restarted = [a for pc, a in log if pc == RESTART]
            require(bool(restarted) == (request is not None), ("get-up restart", slot, held))
            if request is not None:
                require(read_half(m, PLAYER + 0x6DC) == request, "get-up request")
                require(word(m, PLAYER + 8) == PLAYER_STATE, "player state machine")
            cases += 1
        for late, request in ((0x4000, 0x11), (0x1000, 0x10)):
            fighters(m, 4, 14, player=True)
            word(m, PLAYER + 0x6E4, K0 + DATA_CURSOR)
            word(m, DATA_CURSOR, 1)

            def press(uc, r, late=late):
                half(m, PLAYER + 0x700, late)
                return 0
            _, log, _ = shallow(m, GETUP, slot, entries=entries, stops=(EXIT,), waits=6,
                                returns={0x80055FBC: YES, 0x8003174C: press})
            got = read_half(m, PLAYER + 0x6DC) if any(pc == RESTART for pc, _ in log) else None
            require(got == (request if slot == 0x21 else None), ("late get-up request", slot, late, got))
            cases += 1
        fighters(m, 14)
        word(m, CTRL + 0x6E4, K0 + DATA_CURSOR)
        word(m, DATA_CURSOR, 0)
        shallow(m, GETUP, slot, entries=entries, stops=(EXIT,), waits=6)
        require(word(m, CTRL + 8) == ENEMY_ROOT, "enemy get-up returns to the decision root")
        cases += 1
    return cases


def button_event(rom, info, entries):
    """A press selects the request through the active map and restarts the
    player state machine, then the per-kind handler runs."""
    m, cases = machine(rom, None, False), 0
    for name, addr in INPUT_MAPS.items():
        for event in range(12):
            for case in ("normal", "action 0x502", "suspended", "lock"):
                fighters(m, 4, 14, player=True)
                word(m, CURRENT, K0 + CTRL)
                word(m, 0x802E7DFC, addr)
                word(m, 0x800EEC1C, case == "suspended")
                word(m, 0x800BF308, 0)
                half(m, 0x800BF308, case == "lock")
                half(m, PLAYER + 0x6AA, 0x502 if case == "action 0x502" else 0)
                half(m, PLAYER + 0x6DC, 0)
                _, log, _ = shallow(m, 0x800155C0, event, K0 + DATA_CURSOR, 0, 1,
                                    entries=entries | {p for row in info["press"] for p in row if p},
                                    stops=(0x80028564,))
                slot = info["maps"][name][event]
                blocked = case in ("action 0x502", "suspended")
                installed = [a for pc, a in log if pc == INSTALL]
                require(bool(installed) == (bool(slot) and not blocked), ("install", name, event, case))
                if installed:
                    require(installed[0][:2] == [K0 + PLAYER, PLAYER_STATE], "installed state machine")
                    require(read_half(m, PLAYER + 0x6DC) == slot, "request slot")
                handler = info["press"][event][4]
                ran = handler and handler in [pc for pc, _ in log]
                require(bool(ran) == (bool(handler) and case == "normal"), ("handler", name, event, case))
                cases += 1
    return cases


def probe(rom, info):
    entries = callees(rom)
    return {
        "special input sequences": special_inputs(rom, info),
        "special conditions": special_conditions(rom),
        "slide chords": slide_chords(rom),
        "combo selection": combo_inputs(rom, info),
        "reaction preamble": preamble(rom, info, entries),
        "side, facing and walls": geometry(rom),
        "action start and strike window": action_start(rom, entries),
        "get-up requests": get_up(rom, entries),
        "button events": button_event(rom, info, entries),
    }


# ---------------------------------------------------------------------------
# Report


def fixed(v):
    return ("-" if v < 0 else "") + f"0x{abs(v):X}"


def reaction_rows(info, cat, names):
    users = defaultdict(set)
    for kind, rows in info["strikes"].items():
        for r in rows:
            users[r["reaction"]].add(kind)
            users[0x40 + r["block"]].add(kind)
    out = []
    for i, target in enumerate(info["reactions"]):
        if not target:
            continue
        c = cat["reactions"][target]
        p = c["preamble"]
        motion = "; ".join(f"push {fixed(x[1])}" if x[0] == "push" else
                           f"launch {fixed(x[1])}, {fixed(x[2])}, {fixed(x[3])}" for x in c["motion"])
        out.append((f"{i:02X}", f"{target:08X}", names.get(target, "?"),
                    "-" if p is None else f"{p[0]}/{p[2]}", motion or "-",
                    " ".join(f"{s:X}" for s in dict.fromkeys(c["slots"])) or "-",
                    {**LANDINGS, RETURN: "returns", None: "waits"}[c["land"]],
                    " ".join(f"{k:X}" for k in sorted(users[i])) or "-"))
    return out


def packed_name(value):
    table, slot, phase = packed(value)
    return f"{'S' if table else 'P'}{slot:X}.{phase}"


def combo_rows(info):
    """One row per record. A node is one link target with its alternatives, so a
    record that is both an alternative and a target appears twice."""
    out = []
    for name, graphs in info["combos"].items():
        for kind, graph in graphs.items():
            for node, addr in enumerate(graph):
                for r in graph[addr]:
                    if r["animation"] == 0x1111:
                        link, animation = f"process {r['link']:08X}", "-"
                    else:
                        link = f"{r['link']:08X}" if r["link"] & K0 else f"end, wait {r['link']}"
                        animation = packed_name(r["animation"])
                    out.append((name, f"{kind:X}", str(node), f"{r['addr']:08X}", EVENTS[r["event"]],
                                str(r["window"]), animation, str(r["rate"]), f"{r['strike']}",
                                str(r["test"] or "-"), packed_name(r["recovery"]), link))
    return out


def special_rows(info, names):
    out = []
    for name, records in info["records"].items():
        for r in records:
            out.append((name, f"{r['addr']:08X}", f"{r['masks'][0]:02X}/{r['masks'][1]:02X}",
                        " ".join(map(str, r["right"])) or "-", " ".join(map(str, r["left"])) or "-",
                        str(r["limit"]), str(r["mode"]),
                        f"{names.get(r['test'], '-')} {r['test']:08X}" if r["test"] else "-",
                        f"{names.get(r['entry'], 'assembly')} {r['entry']:08X}"))
    return out


def table(title, header, rows):
    lines = [f"\n## {title}\n", "| " + " | ".join(header) + " |", "|" + "---|" * len(header)]
    return "\n".join(lines + ["| " + " | ".join(map(str, r)) + " |" for r in rows])


def markdown(info, cat, names):
    strikes = info["strikes"]
    kinds = [(f"{k:X}", len(strikes[k]) or "-",
              "yes" if k in info["combos"]["punch"] else "-", "yes" if k in info["combos"]["kick"] else "-",
              names.get(info["throws"][k], "-") if info["throws"][k] else "-",
              *(f"{info['kinds'][n][k]:X}" for n in KIND_TABLES)) for k in range(KINDS)]
    return "\n".join((
        table("Reactions", ("Index", "Routine", "Name", "Mode/subtype", "Motion", "Slots", "End", "Kinds"),
              reaction_rows(info, cat, names)),
        table("Special-move records", ("Table", "Record", "Masks", "Right", "Left", "Limit", "Mode", "Test", "Entry"),
              special_rows(info, names)),
        table("Ordinary moves with a strike window", ("Move", "Routine", "Action", "Slot", "Strike", "Period", "Polls"),
              [(i, names[v["entry"]], f"{v['action']:X}", f"{v['slot']:X}", v["strike"], v["rate"], v["polls"])
               for i, v in cat["moves"].items()]),
        table("Combo records", ("Opener", "Kind", "Node", "Record", "Event", "Window", "Animation", "Period",
                                "Strike", "Test", "Recovery", "Link"), combo_rows(info)),
        table("Throws", ("Kind", "Routine", "Release process", "Damage", "Launch"),
              [(f"{k:X}", names[v["entry"]], names[v["release"]], " + ".join(map(str, v["damage"])),
                ", ".join(fixed(x) for x in v["launch"])) for k, v in cat["throws"].items()]),
        table("Kind-indexed tables (hexadecimal values)", ("Kind", "Strikes", "HP combo", "Kick combo", "Throw",
                                                          *KIND_TABLES), kinds)))


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--part", choices=("tables", "catalog", "probe", "all"), default="all")
    parser.add_argument("--markdown", action="store_true", help="print the catalogs as tables")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    info, names, pointers = tables(rom)
    if args.part in ("tables", "all"):
        strikes = {k: len(v) for k, v in info["strikes"].items() if v}
        print(f"PASS tables: {pointers} code pointers resolve")
        print(f"  {sum(strikes.values())} strike slots over {len(strikes)} kinds, "
              f"{sum(len(r) for r in info['records'].values())} special records, "
              f"{ {n: sorted(g) for n, g in info['combos'].items()} } combo kinds")
        unused = [i for i in range(0x5D) if i not in
                  {r["reaction"] for v in info["strikes"].values() for r in v} |
                  {0x40 + r["block"] for v in info["strikes"].values() for r in v}]
        print("  reactions selected by no strike record: " + " ".join(f"{i:02X}" for i in unused))
    if args.part in ("catalog", "all"):
        cat = catalog(rom, info)
        print(f"PASS catalog: {len(cat['reactions'])} reaction routines, {len(cat['moves'])} moves, "
              f"{len(cat['throws'])} throws")
        risky = sorted({r["reaction"] for r in info["strikes"][4]
                        if (cat["reactions"][info["reactions"][r["reaction"]]]["preamble"] or (0, 0, 0))[2] > 2})
        print(f"  player strike reactions with a preamble subtype above 2: {[hex(r) for r in risky]}")
        if args.markdown:
            print(markdown(info, cat, names))
    if args.part in ("probe", "all"):
        result = probe(rom, info)
        print(f"PASS probe: {sum(result.values())} cases")
        for label, n in result.items():
            print(f"  {label}: {n}")


if __name__ == "__main__":
    main()
