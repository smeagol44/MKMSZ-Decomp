"""Private, per-query differential against the stock strike dispatcher.

Native execution supplies both actors' transforms and input. Rebuild those
fields in a bounded guest with no intervening scene blocks or overlay. Run
8002BADC including its original hull, block tests and damage. Stop the
process-install service at the boundary, never run reaction code here.
"""
import argparse
from collections import Counter
from pathlib import Path
import subprocess

from stock import (Guest, read_rom, require, CTRL, ACTOR, CURRENT, BUTTONS,
                   INSTALL, A0, RA, PC, V0)

ENEMY = CTRL + 0x1000
CONTROLLERS = (CTRL, ENEMY)
ACTORS = (ACTOR, ACTOR+0x200)


class ContactGuest(Guest):
    def service(self, cpu, pc, size, data):
        if pc == INSTALL:
            require(cpu.reg_read(A0) == self.target, "wrong reaction owner")
            self.installs += 1
            cpu.reg_write(V0, 0)
            cpu.reg_write(PC, cpu.reg_read(RA))
        else:
            super().service(cpu, pc, size, data)

    def fighter(self, side, health, values):
        x, y, render, flags, w, h, dx, dy, action, status, floor, buttons = values
        c, a = CONTROLLERS[side], ACTORS[side]
        b = a+0x108
        for addr, value in (
            (c, 0 if side else ENEMY), (c+0x6e0,a), (c+0x638,BUTTONS+2*side),
            (c+0x63c,ACTORS[1-side]), (c+0x640,CONTROLLERS[1-side]), (c+0x6b4,floor),
            (a+0x7c,b), (a+0xd8,108), (a+0x2c,x), (a+0x30,y), (a+0x64,flags)
        ):
            self.put(addr, value)
        for addr, value in (
            (c+0x654,health), (c+0x6d8,1+side), (c+0x6aa,action), (c+0x6bc,status),
            (a+0x78,0 if side else 4), (a+0x8c,render), (b+4,w), (b+6,h),
            (b+12,dx), (b+14,dy), (BUTTONS+2*side,buttons)
        ):
            self.put(addr, value, 2)

    def check(self, row):
        tick, kind, strike, hp, result, after, *state = row
        side = kind-1
        self.installs = 0
        self.target = CONTROLLERS[1-side]
        self.put(CURRENT, CONTROLLERS[side])
        # Each trial begins below the first power unlock. This oracle
        # checks HP and the reaction owner, not session progression.
        self.put(0x8011200C, 0)
        self.fighter(side, 100, state[:12])
        self.fighter(1-side, hp, state[12:])
        value = self.call(0x8002BADC, strike, 0)
        health = self.get(self.target+0x654, 2)
        expected = (result, after, int(result == 0x8000))
        actual = (value, health, self.installs)
        return None if actual == expected else (tick, kind, expected, actual)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("driver", type=Path)
    parser.add_argument("rom", type=Path)
    args = parser.parse_args()
    rom = read_rom(args.rom)
    pipe = subprocess.run([str(args.driver.resolve()), str(args.rom), "--contacts"],
                          check=True, stdout=subprocess.PIPE, timeout=120)
    rows = [list(map(int, row.split())) for row in pipe.stdout.splitlines()]
    game = ContactGuest(rom)
    require(all(len(row) == 30 and row[1] in (1, 2) for row in rows), "invalid query record")
    require(len(rows) == 8214, f"incomplete or changed query route ({len(rows)})")
    counts = Counter()
    for row in rows:
        diff = game.check(row)
        require(diff is None, f"tick, type, native, guest = {diff}")
        counts[row[1], row[4]] += 1
    require(counts == {(1, 0x4000): 6370, (1, 0x8000): 734,
                       (2, 0x4000): 399, (2, 0x8000): 711}, "contact coverage changed")
    # Retain the native result but displace the victim by 1,000 world
    # units in the guest. The first blocked contact must become a miss.
    moved = rows[0].copy()
    moved[18] -= 1000*256
    negative = game.check(moved)
    require(negative and negative[-1] == (0x4000, moved[3], 0), "missed displaced victim")
    print(f"{len(rows)} strike results, HP and installation counts agree. Displacement detected.")


if __name__ == "__main__":
    main()
