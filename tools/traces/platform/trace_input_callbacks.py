"""Check the 64 button callbacks of the stock scheduler, both pads, press and release.

Record n of the table at 8009A9D4 is the process for one edge: 0 to 15 are
releases of the first pad, 16 to 31 releases of the second pad, 32 to 47
presses of the first pad and 48 to 63 presses of the second pad. The probe
starts every callback alone, records its call to the shared dispatcher
800155C0 and its other effects, and drives the retrace routine with raw words.

    tools/run_trace.py input_callbacks ROM
"""
import argparse

from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3

from layout import read_rom, require
from traces.inventory.frontend_lab import FrontEnd

TABLE, HISTORY, RETRACE, RAW = 0x8009A9D4, 0x800155C0, 0x80015950, 0x800707B4
MODE, SCHEDULER = 0x802ECE18, 0x802ECE2C
QUEUE, HEAD = 0x800C1310, 0x800C11D4
# History rings by side: releases, presses of buttons 0 to 5 (10 and 11 share it), presses of buttons 6 to 9.
RINGS = (0x802C1018, 0x801AF3B0, 0x802C0C20), (0x802ECDA0, 0x802C0CF8, 0x800EEBC0)
HALF, TILT, STEP = 0x8009A94C, 0x8009A8D2, 0x8009A9C4         # cells that second-pad presses change
# Record offset inside a group of 16 -> button number of the history.
BUTTON = {0: 11, 1: 10, 2: 5, 3: 2, 4: 0, 5: 3, 6: 4, 7: 1, 12: 6, 13: 9, 14: 7, 15: 8}
EFFECT = {50: (HALF, 4, -8), 51: (HALF, 4, 8), 54: (TILT, 2, -12), 55: (TILT, 2, 12), 60: (STEP, 4, -1),
          62: (STEP, 4, 1)}


def verify(rom):
    front = FrontEnd(rom)
    seen = []
    front.on(HISTORY, lambda: (seen.append(tuple(front.reg(r) & m for r, m in (
        (UC_MIPS_REG_A0, 0xFFFF), (UC_MIPS_REG_A1, 0xFFFFFFFF), (UC_MIPS_REG_A2, 0xFFFF),
        (UC_MIPS_REG_A3, 0xFFFF)))), front._stop("history")))

    def start(index, mode=2):
        seen.clear()
        front.put(MODE, mode, 2)
        front.play(front.get(TABLE + 8 * index + 4), limit=2)
        return front.reason, list(seen)

    used = [i for i in range(64) if front.get(TABLE + 8 * i + 4)]
    empty = [i for i in used if start(i) == ("exit", [])]
    require(all(front.get(TABLE + 8 * i, 2) == (0x301 if i & 16 else 0x300) for i in used), "one process type a pad")
    for index in used:
        side, pressed, slot = index >> 4 & 1, index >> 5, index & 15
        if slot not in BUTTON or index in empty or start(index)[0] != "history":
            continue
        button = BUTTON[slot]
        history = RINGS[side][pressed * (1 + (5 < button < 10))]
        cell = EFFECT.get(index)
        if cell:
            front.put(cell[0], 40, cell[1])
            if cell[0] == STEP:
                front.put(STEP, 5)
        before = cell and front.get(cell[0], cell[1])
        got = start(index)
        require(got == ("history", [(button, history, side, pressed)]), f"callback {index} {got}")
        if cell:
            require(front.get(cell[0], cell[1]) - before == cell[2], f"callback {index} counter")
        if pressed and side:
            require(start(index, 1) == ("exit", []), f"mode 1 drops press {index}")
    front.put(STEP, 0)
    start(60)
    low = front.get(STEP)
    front.put(STEP, 9)
    start(62)
    require((low, front.get(STEP)) == (0, 9), "the third counter stays from 0 to 9")

    require(empty == [i for i in used if i in (0, 1, 8, 11, 27, 40, 41, 43, 59)], f"plain exits {empty}")
    for before, after in ((2, 0), (1, 1), (0, 0)):
        front.put(SCHEDULER, before, 2)
        require(start(27) == ("exit", []) and front.get(SCHEDULER, 2) == after, "second Start release")

    # Edges become record numbers.
    front.call(0x800145D8)                                     # input_setup_buttons
    words = []
    front.on(RAW, lambda: front.leave(words[0]))
    front.put(MODE, 1, 2)
    queues = []
    for word in (0, 0, 0x08000800, 0x08000800, 0, 0):
        words[:] = [word]
        front.put(HEAD, QUEUE)
        front.call(RETRACE)
        queues.append([front.get(QUEUE + 2 * i, 2) for i in range((front.get(HEAD) - QUEUE) // 2)])
    require(queues == [[], [], [32 + 11, 32 + 27], [], [11, 27], []], f"queued edges {queues}")
    print(f"  Input: {len(used)} callbacks. Second-pad presses also move three counters.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    verify(read_rom(parser.parse_args().rom))
