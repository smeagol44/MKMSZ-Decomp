"""Print a repeatable pad script for `cadence --fight`: menus, then random moves.

    ./cadence CORE.so RSP.so ROM.z64 8000 r1.csv --fight $(python3 tools/runtime/fight_pads.py 1 8000)

Start presses skip the menus of the first stage. From retrace 2630 on, each
move comes from a generator seeded with the first argument. Each entry is
RETRACE:BUTTONS in the emulator's own button order.
"""
import random
import sys

HP, LP, HK, LK, BLOCK, START = 0x200, 0x400, 0x800, 0x100, 0x2000, 0x10
UP, DOWN, LEFT, RIGHT = 8, 4, 2, 1
FIRST = 2630
BUTTON = {"HP": HP, "LP": LP, "HK": HK, "LK": LK, "UPC": HP, "CLP": LP, "CHK": HK, "CLK": LK,
          "SWP": LK, "RH": HK, "JK": HK, "JP": HP}
MOVES = "HP LP HK LK UPC SWP RH CLP CHK CLK JK JP BLK CBL WF WB IDLE FJK".split()


def script(seed, end):
    draw, out, at = random.Random(seed), [], FIRST

    def hold(buttons, count):
        nonlocal at
        out.append((at, buttons))
        at += count

    while at < end:
        move = draw.choice(MOVES)
        if move in ("HP", "LP", "HK", "LK"):
            hold(BUTTON[move], 4)
        elif move in ("UPC", "CLP", "CHK", "CLK"):
            hold(DOWN, 24)
            hold(DOWN | BUTTON[move], 4)
            hold(DOWN, 30)
        elif move in ("SWP", "RH"):
            hold(BUTTON[move] | draw.choice((LEFT, RIGHT)), 4)
        elif move in ("JK", "JP"):
            hold(UP, 4)
            hold(0, 8)
            hold(BUTTON[move], 4)
            hold(0, 30)
        elif move == "FJK":
            hold(UP | draw.choice((LEFT, RIGHT)), 4)
            hold(0, 10)
            hold(HK, 4)
            hold(0, 30)
        elif move == "BLK":
            hold(BLOCK, 60)
        elif move == "CBL":
            hold(DOWN, 16)
            hold(DOWN | BLOCK, 60)
        elif move == "WF":
            hold(RIGHT, 16)
        elif move == "WB":
            hold(LEFT, 10)
        hold(0, draw.choice((14, 24, 30, 40)))
    return out


def main():
    seed, end = map(int, sys.argv[1:3])
    menus = [entry for at in range(200, 1701, 60) for entry in ((at, START), (at + 5, 0))]
    # A short step toward the first enemy.
    pads = menus + [(2000, RIGHT), (FIRST - 10, 0)] + script(seed, end)
    print(*(f"{at}:{buttons:04x}" for at, buttons in pads))


if __name__ == "__main__":
    main()
