"""Compare the private native pose pipe with bounded stock MIPS execution.

Only the intended next button mask is supplied to the reference. Both sides
use one process, an empty lane and equal scheduler, input and floor policy.
The guest executes its own player, history, animation VM, descriptors and
block contact directly from the authenticated cartridge image.
"""
import argparse
from pathlib import Path
import subprocess
import sys

from unicorn import Uc, UC_ARCH_MIPS, UC_HOOK_CODE, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32
from unicorn.mips_const import (UC_MIPS_REG_A0 as A0, UC_MIPS_REG_A1 as A1,
                                UC_MIPS_REG_PC as PC, UC_MIPS_REG_RA as RA,
                                UC_MIPS_REG_SP as SP, UC_MIPS_REG_V0 as V0)

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from layout import read_rom, require
from packages import decode

# Test placements in unused guest RAM, independent of host addresses.
CTRL, HISTORY, ACTOR = 0x80310000, 0x80312000, 0x80320000
BOUNDS, WALLS, FILE, RETURN = ACTOR + 0x108, 0x80340000, 0x80360000, 0x803EFF00
CURRENT, BUTTONS = 0x802ECE20, 0x800BF2EE
DISPATCH, WAIT, INSTALL, EXIT = 0x80028F3C, 0x80028794, 0x80032CD4, 0x80028564
STRIKE, THROW, CONTACT = 0x8002BA04, 0x8002E538, 0x80025498
SILENT = (0x80064FA4, 0x80064C18, 0x80064B00, 0x80064B98, 0x80064D08)
FIELDS = "tick action x y vx vy image cursor period timer wait buttons horizontal vertical dx dy width height strikes contacts".split()


class Guest:
    def __init__(self, rom):
        self.cpu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
        self.cpu.mem_map(0, 0x400000)
        self.cpu.mem_write(0x400, rom[0x1000:0xB4FC0])
        self.cpu.mem_write(FILE & 0x1FFFFFFF, rom[0x748920:0x78E300])
        geo = decode(rom[0x56D670:0x56DD20])[0]
        for i, index in enumerate((18, 0)):
            start = 8 + 60*index
            self.cpu.mem_write((WALLS & 0x1FFFFFFF) + 60*i, bytes(geo[start:start+60]))
        for pc in (WAIT, INSTALL, EXIT, STRIKE, THROW, *SILENT):
            self.cpu.hook_add(UC_HOOK_CODE, self.service, begin=pc, end=pc)
        self.install = False
        self.strikes = self.contacts = self.wait = self.tick = 0
        # Offsets follow src/n64/include/actors.h and config/symbols.ld.
        for address, value in (
            (CURRENT, CTRL), (0x802C1AC0, CTRL), (0x802E73DC, ACTOR),
            (0x80111EAC, CTRL), (CTRL+0x638, BUTTONS), (CTRL+0x6E0, ACTOR),
            (ACTOR+0x7C, BOUNDS), (ACTOR+0x98, FILE), (ACTOR+0x64, 2),
            (ACTOR+0xD8, self.get(0x8009F748+4*4)), (0x801AF3B0, 1), (0x8009A910, 0)
        ):
            self.put(address, value)
        for address, value in ((CTRL+0x6D8, 1), (CTRL+0x654, 1), (ACTOR+0x78, 4),
                               (ACTOR+0x8C, 0x40), (0x802C1A04, 1), (0x802C100A, 1),
                               (0x802ECE18, 2)):
            self.put(address, value, 2)
        for i in range(12):
            self.put(0x800A09C4+4*i, 0x80330000)  # empty special handlers
        self.call(0x80015E44, 17, 31)
        self.call(0x80030484, 0)
        self.resume(True)

    def put(self, address, value, size=4):
        mask = (1 << (8*size)) - 1
        self.cpu.mem_write(address & 0x1FFFFFFF, (value & mask).to_bytes(size, "big"))

    def get(self, address, size=4, signed=False):
        return int.from_bytes(self.cpu.mem_read(address & 0x1FFFFFFF, size), "big", signed=signed)

    def service(self, cpu, pc, size, data):
        if pc == WAIT:
            cpu.emu_stop()
            return
        if pc == INSTALL:
            require(cpu.reg_read(A0) == CTRL and cpu.reg_read(A1) == DISPATCH, "unexpected transfer")
            self.install = True
        if pc == STRIKE:
            self.strikes += 1
        cpu.reg_write(V0, 0x4000 if pc in (STRIKE, THROW) else 0)
        cpu.reg_write(PC, cpu.reg_read(RA))

    def call(self, pc, *args):
        self.cpu.reg_write(RA, RETURN)
        self.cpu.reg_write(SP, 0x803E6000)
        for i, arg in enumerate(args):
            self.cpu.reg_write(A0+i, arg)
        self.cpu.emu_start(pc, RETURN, count=50000)
        require(self.cpu.reg_read(PC) == RETURN, f"non-returning service {pc:08x}")
        return self.cpu.reg_read(V0)

    def resume(self, restart):
        if restart:
            self.cpu.reg_write(RA, RETURN)
            self.cpu.reg_write(SP, 0x803EE000)
            pc = DISPATCH
        else:
            self.cpu.context_restore(self.context)
            pc = self.cpu.reg_read(PC)
        self.cpu.emu_start(pc, RETURN, count=50000)
        require(self.cpu.reg_read(PC) == WAIT, f"did not yield at tick {self.tick}")
        self.wait = self.cpu.reg_read(A0)
        require(0 < self.wait <= 240, "invalid delay")
        self.cpu.reg_write(PC, self.cpu.reg_read(RA))
        self.context = self.cpu.context_save()

    def advance(self, buttons, floor):
        self.tick += 1
        self.wait -= 1
        self.put(0x802C0CE8, self.tick*2)
        # Same identity transform, floor and scheduler model as the host.
        for offset, speed in ((0x2C,0x14), (0x30,0x18)):
            pos = self.get(ACTOR+offset)
            self.put(ACTOR+offset+12, pos)
            self.put(ACTOR+offset, pos + 3*(self.get(ACTOR+speed, signed=True) >> 8))
        self.put(CTRL+0x6AE, 0, 2)
        if not self.call(CONTACT, WALLS, ACTOR, CTRL):
            self.call(CONTACT, WALLS+60, ACTOR, CTRL)
        self.contacts += bool(self.get(CTRL+0x6AE, 2))
        if floor:
            self.put(CTRL+0x6B4, 0)
        if self.get(ACTOR+0x30, signed=True) > 0:
            self.put(ACTOR+0x30, 0)
        self.put(ACTOR+0x18, self.get(ACTOR+0x18) + self.get(ACTOR+0x10)*2)
        edges = buttons & ~self.get(BUTTONS, 2)
        self.put(BUTTONS, buttons, 2)
        for i, mask in enumerate((16, 32, 8, 64, 128, 1)):
            if edges & mask:
                self.put(CURRENT, HISTORY)
                self.call(0x800155C0, 11 if i == 5 else i, 0x801AF3B0, 0, 1)
                self.put(CURRENT, CTRL)
                if self.install:
                    break
        if self.install or not self.wait:
            self.resume(self.install)
            self.install = False

    def pose(self):
        render = self.get(ACTOR+0x8C, 2)
        return [self.tick, self.get(CTRL+0x6AA, 2),
                *(self.get(ACTOR+i, signed=True) for i in (0x2C, 0x30, 0x14, 0x18)),
                self.get(BOUNDS)-FILE, self.get(CTRL+0x6E4)-FILE,
                self.get(CTRL+0x6A6, 2), self.get(CTRL+0x6A8, 2), self.wait,
                self.get(BUTTONS, 2), int(bool(render & 16)), int(bool(render & 32)),
                self.get(BOUNDS+12, 2, True), self.get(BOUNDS+14, 2, True),
                self.get(ACTOR+0x6E, 2), self.get(ACTOR+0x70, 2), self.strikes, self.contacts]


def compare(rom, rows, floor=True):
    guest = Guest(rom)
    for i, (buttons, *native) in enumerate(rows):
        expected = guest.pose()
        require(len(native) == len(expected) == len(FIELDS), "pose shape")
        if expected != native:
            diff = [f"{k} guest={a} native={b}" for k,a,b in zip(FIELDS, expected, native) if a != b]
            return i, ", ".join(diff)
        if i+1 < len(rows):
            guest.advance(buttons, floor)
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("rom", type=Path)
    args = parser.parse_args()
    rom = read_rom(args.rom)
    trace = subprocess.run([str(args.trace.resolve())], input=rom, stdout=subprocess.PIPE,
                           check=True, timeout=30)
    rows = [list(map(int, line.split())) for line in trace.stdout.splitlines()]
    require(len(rows) == 931, "incomplete native route")
    diff = compare(rom, rows)
    require(diff is None, str(diff))
    negative = compare(rom, rows, floor=False)
    require(negative and negative[0] == 158, "failed to catch missing floor service")
    print(f"{len(rows)} snapshots x {len(FIELDS)} fields agree. Missing floor detected at tick 158.")


if __name__ == "__main__":
    main()
