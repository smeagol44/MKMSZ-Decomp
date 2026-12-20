"""Bounded comparisons for Earth and Fortress. Each input stays private.

Run from the repository root with a stock N64 ROM and SLUS-00476 media.
Tests run original instructions in scratch memory, mocking the named calls.
They do not establish gameplay reachability or bank residency at runtime.
"""
import argparse
import json
from pathlib import Path
import sys

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0

from behavior import Machine
from engine_contracts import ARGS, Probe, RETURN, STACK, phys
from layout import layout, read_rom, require

GHIDRA = Path(__file__).resolve().parents[1] / "ps1" / "ghidra"
sys.path.insert(0, str(GHIDRA))
import psx_analysis as psx  # noqa: E402

CTRL, ACTOR, TRIGGERS, RESOURCE = 0x801B0000, 0x801B1000, 0x801B2000, 0x801C0000


class Stage:
    def __init__(self, inputs, scope, ps):
        self.ps = ps
        self.order = "little" if ps else "big"
        base, code = inputs[scope, ps]
        self.cpu = Machine(b"", ps).cpu
        self.cpu.mem_write(phys(base), code)
        self.put(0x800D8118 if ps else 0x802ECE20, CTRL)
        self.actor_slot = CTRL + (0x3E0 if ps else 0x6E0)
        self.put(self.actor_slot, ACTOR)
        self.cpu.reg_write(UC_MIPS_REG_SP, STACK)

    def put(self, address, value, size=4):
        mask = (1 << (size * 8)) - 1
        self.cpu.mem_write(phys(address), (value & mask).to_bytes(size, self.order))

    def get(self, address, size=4):
        return int.from_bytes(self.cpu.mem_read(phys(address), size), self.order)

    def run(self, entry, stubs=None, stop=RETURN):
        def hook(cpu, pc, *_):
            if stubs and pc in stubs:
                result = stubs[pc](*(cpu.reg_read(r) for r in ARGS))
                cpu.reg_write(UC_MIPS_REG_V0, result or 0)
                cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

        self.cpu.reg_write(UC_MIPS_REG_RA, RETURN)
        self.cpu.hook_add(UC_HOOK_CODE, hook)
        self.cpu.emu_start(entry, stop, count=1000)
        require(self.cpu.reg_read(UC_MIPS_REG_PC) == stop, ("stage limit", hex(entry)))


def slots(inputs, ps, first):
    m = Stage(inputs, "earth", ps)
    find, clone, child = ((0x80038694, 0x8003846C, 0x800410E8) if ps else
                          (0x80028510, 0x8002830C, 0x8002F264))
    tested, attempts = [], []
    m.cpu.mem_write(phys(m.actor_slot), b"\xA5" * 0x3C)

    def lookup(kind, mask, *_):
        require(mask == 0xFFFF, "class mask")
        tested.append(kind)
        return CTRL + 0x800 if kind != first else 0

    def allocate(kind, target, *_):
        require(target == child, "clone entry")
        attempts.append((kind, [m.get(m.actor_slot + i) for i in (0, 4, 24, 52, 56)]))
        return 0  # Exercise an unsuccessful allocation too.

    m.run(0x801383D8 if ps else 0x802F3F6C, {find: lookup, clone: allocate},
          0x800386F8 if ps else 0x80028564)
    require(tested == list(range(2, min(first + 1, 5))), "class scan order")
    require(attempts == ([(first, [first + 31, 0, 0, 0xFFDCC000, 0])] if first < 5 else []),
            "inherited words")


def cycle(inputs, ps, count, ids):
    m = Stage(inputs, "earth", ps)
    acquire, release, wait = ((0x80028C80, 0x80028DD4, 0x800389B8) if ps else
                              (0x8001C528, 0x8001C64C, 0x80028794))
    m.put(m.actor_slot + 20, count)
    m.put(m.actor_slot + 24, ACTOR)
    m.put(0x800D82F4 if ps else 0x802E82B8, RESOURCE)
    m.put(ACTOR + 0x9E, 13, 2)
    selected = [ids[0] - 128, 13, ids[1] - 128]
    for index in selected:
        m.put((0x80128CEA if ps else 0x80290A02) + 8 * index, index + 400, 2)

    def observed():
        return m.get(ACTOR + 0x9E, 2), m.get(ACTOR + 0x80, 2)

    trace = []
    results = iter(ids)

    def get(source, size, mode, _):
        trace.append(("get", source - RESOURCE, size, mode))
        return next(results)

    m.run(0x801397A8 if ps else 0x802F535C, {
        acquire: get,
        release: lambda id_, *_: trace.append(("release", id_)),
        wait: lambda delay, *_: trace.append(("wait", delay, *observed()))
    }, 0x800386F8 if ps else 0x80028564)
    expected = [("get", source, 256, 0) for source in (0x4488, 0x450C)]
    expected += [("wait", 2, index & 0xFFFF, index + 400) for index in selected] * count
    expected += [("release", id_) for id_ in ids]
    require(trace == expected and observed() == (13, 413), ("palette trace", trace))


def fortress(inputs, ps, flip):
    m = Stage(inputs, "fortress", ps)
    m.put(0x800D7D88 if ps else 0x802E729C, TRIGGERS)
    m.put(ACTOR + 0x2C, -257)
    m.put(ACTOR + 0x30, 513)
    m.put(ACTOR + 0x8C, flip, 2)
    m.run(0x80134274 if ps else 0x802EFD2C)
    words = [m.get(TRIGGERS + 23 * 60 + n) for n in range(0, 24, 4)]
    x = -2 + (-58 if flip else 58)
    require(words == [x & 0xFFFFFFFF, 2, 0, 128, 64, 0], "trigger 23")
    m = Stage(inputs, "fortress", ps)
    flag = 0x800F91AF if ps else 0x800C246F
    m.put(flag - 3, 0xDEADBEEF)
    m.run(0x801342EC if ps else 0x802EFD98)
    require(m.get(flag - 3) == (0x00ADBEEF if ps else 0xDEADBE00), "clear byte")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("ps1", type=Path)
    args = parser.parse_args()
    rom = read_rom(args.rom)
    # The default zero memory means no free dynamic slots (free is -1).
    result, _, _ = Probe(rom).run(0x8001C528, args=(RESOURCE, 256, 0), count=60000)
    require(result == 0, "N64 exhausted palette search")
    data = json.loads((GHIDRA / "manifest.json").read_text())
    images = [psx.choose(data, name) for name in ("earth", "fortress")]
    files = psx.source_files(args.ps1, data, images)
    inputs = {}
    for image in images:
        name = image["scope"]
        r, = (r for r in layout()[0] if r.name == "overlay_" + name)
        inputs[name, False] = r.vma, rom[r.start:r.end]
        inputs[name, True] = psx.number(image["base"]), files[image["file"]]
    for ps in (False, True):
        for first in (2, 3, 4, 5):
            slots(inputs, ps, first)
        for count in (-1, 0, 1, 3):
            cycle(inputs, ps, count, (0x140, 0x141))
        for flip in (0, 16):
            fortress(inputs, ps, flip)
    cycle(inputs, False, 1, (0, 0))
    print("Earth class scan, Earth palette cycle and both Fortress leaves verified on both images")
    print("N64 palette exhaustion and zero-handle translation verified separately")


if __name__ == "__main__":
    main()
