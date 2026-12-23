"""Run the small resident helpers that no larger probe reaches, on synthetic records.

Sorted actor lists, sound choices, the screen flash, trigger boxes, distance
removal, the auxiliary spawner and its remover, the three effect children,
audio request wrappers, and the two developer menus with their test table.
Records are supplied by the probe. Nothing here shows that a stage reaches a
helper.

    tools/run_trace.py resident_helpers ROM [--check | --write]
"""
import argparse
import random
from pathlib import Path

from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3

from layout import read_rom, require
from traces.combat.fight_lab import CLONE, CURRENT, PLAYER, PLAYER_ACTOR, RETURN
from traces.inventory.frontend_lab import DOWN, NODES, UP, FrontEnd, press

TABLE = Path("docs/campaigns/sigma/sigma7/test-characters.tsv")
SCRATCH, ACTIVE = 0x807B0000, 0x80111C98
ALLOC, FIND, REMOVE_ACTOR, REMOVE_CONTROLLER = 0x800245A4, 0x80028510, 0x80024B00, 0x80028408
TRIGGERS, TRIGGER_COUNT = 0x801114F4, 0x802E8228
SPAWN, SOUND = 0x80071B20, 0x80064C18
TESTS, NAMES, STAGE_NAMES = 0x8009AC0C, 0x8009AEC8, 0x8009ABDC
SELECTION, STAGE_CHOICE, DIFFICULTY, MODE = 0x800C1F64, 0x800C11E0, 0x802E7DC8, 0x802ECE18


def lab(rom):
    front = FrontEnd(rom)
    front.player_actor, front.other_actor = front.call(ALLOC), front.call(ALLOC)
    front.player, front.other = front.call(CLONE, 0x100, RETURN), front.call(CLONE, 3, RETURN)
    front.put(front.player + 0x6E0, front.player_actor)
    front.put(front.other + 0x6E0, front.other_actor)
    front.put(PLAYER, front.player)
    front.put(PLAYER_ACTOR, front.player_actor)
    return front


def record(front, address, *registers):
    seen = []
    front.on(address, lambda: (seen.append(tuple(front.reg(r) for r in registers)), front.leave()))
    return seen


def sorting(front):
    rng = random.Random(7)
    for size in (0, 1, 2, 5, 12):
        nodes = [SCRATCH + 0x200 * (i + 1) for i in range(size)]
        keys = {n: (rng.randrange(-3, 4), rng.randrange(-900, 900)) for n in nodes}
        for a, b in zip([SCRATCH, *nodes], [*nodes, 0]):
            front.put(a, b)
        for n, (z, y) in keys.items():
            front.put(n + SORT_Z, z & 0xFFFF, 2)
            front.put(n + SORT_Y, y & 0xFFFFFFFF)
        previous = None
        for _ in range(size + 1):                              # one call can leave work for the next one
            front.call(0x80028000, SCRATCH)
            order, at = [], front.get(SCRATCH)
            while at:
                order.append(at)
                at = front.get(at)
            if order == previous:
                break
            previous = order
        require(sorted(order) == sorted(nodes), "the list keeps its nodes")
        require([keys[n] for n in order] == sorted(keys.values(), reverse=True), f"descending layer, then y: {[keys[n] for n in order]}")


def sounds(front):
    seen = record(front, SOUND, UC_MIPS_REG_A0, UC_MIPS_REG_A1)
    for who, expected in ((front.player, {32, 33}), (front.other, {45, 46, 47})):
        seen.clear()
        front.put(CURRENT, who)
        for _ in range(400):
            front.call(0x80028DA8)
        require({s[0] for s in seen} == expected, f"voices {sorted({s[0] for s in seen})}")


def flash(front):
    colors = []
    front.on(0x8001EAE4, lambda: (colors.append(front.get(NODES + 20) >> 8), front.leave()))
    require(front.play(0x80062E08, limit=20) == "exit" and front.waits == [1] * 7, "seven frames")
    # The level drops by 32 a frame. The last two frames go below zero and wrap to bright levels.
    require(colors == [level * 0x10101 for level in (0x80, 0x60, 0x40, 0x20, 0x00, 0xE0, 0xC0)], f"levels {colors}")


def triggers(front):
    front.put(TRIGGERS, SCRATCH)
    front.put(TRIGGER_COUNT, 2)
    for i, (x, y, w, h, flags) in enumerate(((100, 50, 40, 30, 0x1000), (300, 50, 40, 30, 0x800))):
        base = SCRATCH + 0x3C * i
        for offset, value in ((0, x), (4, y), (12, w), (16, h), (24, flags)):
            front.put(base + offset, value)
    for x, y, free in ((100, 50, 0), (80, 20, 0), (120, 50, 0), (121, 50, 1), (100, 51, 1), (100, 19, 1), (300, 40, 1)):
        require(front.call(0x80063DC0, x << 8, y << 8) == free, f"box {x} {y}")


def distance(front):
    gone = record(front, REMOVE_CONTROLLER, UC_MIPS_REG_A0)
    front.on(REMOVE_ACTOR, front.leave)
    # The root of a 32-bit sum is at most 65536, so the limit of 128000 for action 502 is out of reach.
    for action, cases in ((0x100, ((0x600, 0), (0x601, 1))), (0x502, ((0x601, 0), (0x7FFF, 0), (0xB504, 0), (0xFFFF, 0)))):
        for value, count in cases:
            gone.clear()
            front.put(front.other + 0x6AA, action, 2)
            front.put(front.other_actor + 0x34, value << 8)
            front.put(front.other_actor + 0xDC, 0)
            front.put(front.other_actor + 0x78, 1, 2)
            front.call(0x80063A5C, front.other)
            require(len(gone) == count, f"action {action:X} at {value:X}: {gone}")
    for offset, size, value in ((0xDC, 4, 1), (0x78, 2, 7)):
        gone.clear()
        front.put(front.other_actor + offset, value, size)
        front.call(0x80063A5C, front.other)
        require(not gone, "a held object and kind 7 stay")
        front.put(front.other_actor + offset, 0, size)
    # The kind 7 remover needs both flags. The first one also sets itself after 81 polls.
    front.put(front.other_actor + 0x78, 7, 2)
    front.on(FIND, lambda: front.leave(front.other))
    front.put(0x800A1688, 0)
    front.put(0x800A168C, 1)
    gone.clear()
    front.play(0x80063CC4, limit=82)
    require(set(front.waits) == {15} and len(gone) == 1 and front.get(0x800A168C) == 0, f"remover {len(gone)}")


def spawner(front):
    front.on(FIND, front.leave)
    base = SCRATCH
    front.put(0x800BF378, base)
    for i, value in enumerate((11, 22, 33, 0, 5, 0, 0, 77)):
        front.put(base + 4 * i, value)
    front.put(CURRENT, front.other)
    front.put(0x800A1684, 0)
    require(front.play(0x8006352C, limit=6) == "limit" and not front.clones, "nothing without the request word")
    front.put(0x800A1684, 1)
    require(front.play(0x8006352C, limit=6) == "return" and front.clones == [(3, SPAWN)], "one spawn")
    values = [front.get(front.other + o) for o in (0x6F4, 0x6F8, 0x6FC, 0x6E0, 0x714, 0x718)]
    require(values == [33 << 8, 0, 7, 0x22, 11 << 8, 17 << 8] and front.get(0x800A1680) == 77, f"request {values}")


def effects(front):
    """The bank and the texture slot are synthetic, so only placement and the request order are checked."""
    order = []
    front.put(0x8010BCF0, SCRATCH)
    front.on(0x8001C528, lambda: front.leave(0x380))           # palette_acquire
    front.on(0x8001C2B4, lambda: front.leave(0x123))           # texture_acquire

    def make():
        front.put(front.get(CURRENT) + 0x6E0, front.other_actor)
        front.leave(front.other_actor)

    front.on(0x800281A0, make)
    front.on(0x80024650, front.leave)
    front.on(REMOVE_ACTOR, lambda: (order.append("remove"), front.leave()))
    front.on(0x8002FE54, lambda: (order.append(("stream", front.reg(UC_MIPS_REG_A1) & 0xFFFF)), front.leave()))
    front.on(0x80031070, lambda: (order.append(("rate", front.reg(UC_MIPS_REG_A0) & 0xFFFF)), front.leave()))
    front.on(0x800321D0, lambda: (order.append(("fall", front.reg(UC_MIPS_REG_A1), front.reg(UC_MIPS_REG_A2),
                                                front.reg(UC_MIPS_REG_A3))), front.leave()))
    front.on(0x8001C424, lambda: (order.append(("free", front.reg(UC_MIPS_REG_A0))), front.leave()))

    def run(entry, position):
        order.clear()
        front.put(CURRENT, front.other)
        front.put(front.other + 0x6E0, front.player_actor)
        for offset, value in zip((0x6F4, 0x6F8, 0x6FC, 0x700, 0x704, 0x708, 0x70C), (*position, 0x20, 6, 3, 0x45)):
            front.put(front.other + offset, value)
        require(front.play(entry, limit=4) == "exit", f"{entry:08X} must exit")
        return [front.get(front.other_actor + o) for o in (0x2C, 0x30, 0x34)], front.get(front.other_actor + 0x8C, 2)

    for offset, value in ((0x2C, 0x5000), (0x30, 0x6000), (0x34, 0x7000)):
        front.put(front.player_actor + offset, value)
    place, render = run(0x80062448, (0x1100, 0x2200, 0x3300))
    require(place == [0x1100, 0x2200, 0x3300] and render == 0x1060, f"copied position {place}")
    require(order == [("stream", 6), ("rate", 3), ("free", 0x45), "remove"], f"order {order}")
    place, render = run(0x80062294, (0, 0, 0))
    require(place == [0x5000, 0x6000 + 0x6E00, 0x7000 - 0x100], f"at the player {place}")
    place, render = run(0x800625DC, (0x1100, 0x2200, 0x3300))
    require(place == [0x1100, 0x2200, 0x3300] and render == 0x1040, f"debris {place}")
    require(order == [("stream", 8), ("fall", 6, 0x20, 0x7851), ("stream", 10), ("rate", 4), ("free", 0x123), "remove"],
            f"debris order {order}")


class Requests(FrontEnd):
    """The six request wrappers run as original code. The audio driver below them stays replaced."""

    def _stub(self, _, pc, *__):
        if pc not in range(0x80064A18, 0x80064A9C) and pc not in range(0x800649D8, 0x80064A00):
            self.leave()


def audio(rom):
    front = Requests(rom)
    for entry, expected in ((0x80064950, (5,)), (0x80064A18, (5, 1)), (0x80064A38, (5,)), (0x80064A58, (1, 3)),
                            (0x80064A7C, (1,)), (0x800649D8, (5,))):
        call = next(word for word in (front.get(entry + 4 * i) for i in range(12)) if word >> 26 == 3)
        seen = record(front, 0x80000000 | (call & 0x3FFFFFF) << 2, UC_MIPS_REG_A0, UC_MIPS_REG_A1)
        front.call(entry, 5)
        require(len(seen) == 1 and seen[0][:len(expected)] == expected, f"{entry:08X} {seen}")


def developer(front, rom):
    names, at = [], NAMES
    while front.get(at):
        names.append(front.string(front.get(at)))
        at += 4
    require(names[25:] == ["", "DIFF 0"], f"{len(names)} labels")
    require(front.play(0x8000D0B8, tape=press(DOWN, DOWN, UP, UP, UP, gap=2), limit=20) == "limit", "a menu process")
    require(front.get(STAGE_CHOICE) == 10 and front.get(MODE, 2) == 0x18, "the stage choice wraps to the last entry")
    require("SELECT LEVEL" in " ".join(front.texts()) and "TEST CHARACTERS" in front.texts(), front.texts())
    stages = [front.string(front.get(STAGE_NAMES + 4 * i)) for i in range(11)]
    front.put(DIFFICULTY, 9, 2)
    front.play(0x8000D468, tape=press(UP, UP, 4, gap=2), limit=12)
    require(front.get(SELECTION, signed=True) == 23 and front.get(DIFFICULTY, 2) == 0, "character and difficulty choice")
    require("DIFF 0" in front.texts(), "the difficulty label")
    lines = ["index\tlabel\tkind\tfighter_slot\tfighter_file\textra_slot\textra_file\tsound_bank\tsound_file"]
    for i in range(25):
        dest, file, extra, extra_file, kind, bank, size = (front.get(TESTS + 28 * i + 4 * k) for k in range(7))
        lines.append("\t".join((str(i), names[i], str(kind), f"{dest:08X}", f"{file:02X}",
                                f"{extra:08X}" if extra else "-", f"{extra_file:02X}" if extra else "-", str(bank),
                                f"{size:02X}")))
    return stages, "\n".join(lines) + "\n"


SORT_Y, SORT_Z = 0x30, 0x5C


def verify(rom, mode=None):
    for check in (sorting, sounds, flash, triggers, distance, spawner, effects):
        check(lab(rom))
    audio(rom)
    stages, text = developer(lab(rom), rom)
    if mode == "write":
        TABLE.parent.mkdir(parents=True, exist_ok=True)
        TABLE.write_text(text)
    else:
        require(TABLE.read_text() == text, f"{TABLE.name} differs from the ROM")
    print(f"  Helpers: nine groups pass. The developer menus list {len(stages)} stages and 25 fighters.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--check", dest="mode", action="store_const", const="check")
    parser.add_argument("--write", dest="mode", action="store_const", const="write")
    args = parser.parse_args()
    verify(read_rom(args.rom), args.mode)
