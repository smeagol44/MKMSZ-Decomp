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
from unicorn.mips_const import (
    UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_S1, UC_MIPS_REG_SP,
    UC_MIPS_REG_V0, UC_MIPS_REG_V1,
)

from behavior import Machine
from engine_contracts import ARGS, CURRENT, FREE_CONTROLLER, Probe, RETURN, STACK, STRIDE, phys
from traces.audio.trace_geometry_sound import payload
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

    def run(self, entry, stubs=None, stop=RETURN, count=1000):
        def hook(cpu, pc, *_):
            if stubs and pc in stubs:
                result = stubs[pc](*(cpu.reg_read(r) for r in ARGS))
                cpu.reg_write(UC_MIPS_REG_V0, result or 0)
                cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

        self.cpu.reg_write(UC_MIPS_REG_RA, RETURN)
        self.cpu.hook_add(UC_HOOK_CODE, hook)
        self.cpu.emu_start(entry, stop, count=count)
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


def monk_failures(rom):
    # Keep the real selector for the fourth case. The free actor list is empty.
    for index, expected in enumerate(([], [0x140], [0x140, 0x141], [0x140, 0x141, 11])):
        p = Probe(rom, "overlay_earth")
        p.put(0x802ECE20, CTRL)
        p.put(0x802E72C4, RESOURCE)
        p.put(CTRL + 0x6E0, ACTOR)
        releases = []
        results = iter((0xFFFFFFFF if index == 0 else 0x140, 0xFFFFFFFF if index == 1 else 0x141))
        stubs = {0x8001C528: 0, 0x8001C2B4: 0xFFFFFFFF if index == 2 else 11,
                 0x8001C64C: 0, 0x8001C424: 0}

        def observe(cpu, pc, *_):
            if pc == 0x8001C528:
                stubs[pc] = next(results)
            if pc in (0x8001C64C, 0x8001C424):
                releases.append(cpu.reg_read(ARGS[0]))

        p.cpu.hook_add(UC_HOOK_CODE, observe)
        p.run(0x802EDF50, 0x80028564, stubs=stubs)
        require(releases == expected and (index < 3 or p.get(CTRL + 0x6E0) == 0),
                ("resource failure", index, releases))


def monk_cycle(rom, inputs, variant, hit):
    """Model animation/sound calls. Let the original clone fail on an empty pool."""
    m = Stage(inputs, "earth", False)
    m.cpu.mem_write(0x400, rom[0x1000:0xB4FC0])
    player = ACTOR + 0x200
    table = RESOURCE + variant * 20
    m.put(0x802E72C4, RESOURCE)
    m.put(0x802E73DC, player)
    m.put(CTRL + 0x6F4, variant)
    m.put(CTRL + 0x6F8, 0x120E00)
    m.put(CTRL + 0x6FC, 0xF00)
    m.put(CTRL + 0x700, 0x12C00)
    m.put(CTRL, CTRL + 0x800)
    m.put(player + 0x2C, 0x120E00 + (100 if variant else -100))
    m.put(player + 0x30, 0xF0000)
    for index in range(5):
        m.put(table + index * 4, 0x100 + 4 * index)
    waits, advances, clones, tags = [], [], [], []
    handles = iter((0x140, 0x141))

    def phase():
        return (m.get(CTRL + 0x6E4) - RESOURCE - 0x100) // 4

    def selector(*args):
        require(args == (table, 0, RESOURCE, 1), "monk table")
        return ACTOR

    def wait(ticks, *_):
        step = phase()
        waits.append((step, ticks))
        if step == hit:
            m.put(CTRL + 0x654, 165, 2)

    def trace(cpu, pc, *_):
        clones.append((len(waits), cpu.reg_read(ARGS[1])))

    def sound(slot, tag, pan, params):
        require((slot, tag, pan, m.get(params)) == (0xB4 + variant, variant + 3, 32, 0), "tag start")
        tags.append(params)

    def update(tag, params, *_):
        require(tag == variant + 3 and m.get(params + 5, 1) == 32, "tag update")
        tags.append(params)

    m.cpu.hook_add(UC_HOOK_CODE, trace, begin=0x8002830C, end=0x8002830C)
    m.run(0x802EDF50, {
        0x8001C528: lambda *_: next(handles), 0x8001C2B4: lambda *_: 11,
        0x800281A0: selector, 0x80024650: lambda *_: None,
        0x80031724: lambda *_: None, 0x8003174C: lambda *_: advances.append(phase()),
        0x802ED7A4: lambda *_: None, 0x80028794: wait,
        0x800314CC: lambda *_: 0xF0000, 0x80016008: lambda n, *_: 0 if n == 500 else 0x8000,
        0x80015FD8: lambda *_: 5, 0x80064FA4: lambda *_: 32,
        0x80064EC8: sound, 0x80080D40: update, 0x80081148: lambda *_: None,
        0x80064C18: lambda *_: None,
    }, 0x802EDCB8, count=30000)
    flight, turn, fade = (32, 14, 12) if variant else (30, 16, 14)
    tick = 9 if variant else 23
    require(clones == [(tick, 0x802ED364), (tick, 0x802ED05C)] and
            m.get(CTRL + 0x70C) == CTRL + 0x800, "failed clone keeps the list successor")
    require(len(tags) == flight and len(set(tags)) == 1, "single sound record")
    expected = [(0, 2)] * (flight + 17) + [(1, 2)] * turn
    expected += [(2, 2)] if hit == 2 else [(2, 2)] * fade + [(2, 120)] + [(3, 2)] * fade
    require(waits == expected and advances.count(0) == flight, "timing")
    args = tuple(m.cpu.reg_read(r) for r in ARGS)
    require(args == (table, int(hit == 2), 0x140, 0x141), ("death arguments", args))


def monk_successors(rom):
    """Challenge the unchecked +6DA store. No claim of reachability."""
    # Accelerate the particle process timeout by entering at its loop test.
    for remaining, end in ((0, 0x80028564), (1, 0x800398E0), (0x7FF0FFFF, 0x800398E0)):
        p = Probe(rom)
        p.reg(UC_MIPS_REG_S1, 0x802F5D18)
        p.put(0x802F5D48, remaining)
        p.put(STACK + 0x7C, ACTOR)
        p.run(0x8003A284, end)
        require(p.get(0x802F5D48) == (remaining - 1) & 0xFFFFFFFF, "particle countdown")

    data = payload(rom, "24")
    fade, tag, burst, delayed = 0x802EDB14, 0x802EDBB0, 0x802EDC34, 0x802ECFE4
    for prior, spare, expected in (
        (0, 0, None), (0x15, 0, 0x80039564), (0x55, 0, delayed),
        (0, 1, fade), (0, 2, tag), (0, 3, burst), (0, 4, delayed),
    ):
        p = Probe(rom, "overlay_earth")
        p.run(0x80028280, 0x800282F4)
        if prior:
            p.run(0x8002830C, args=(prior, 0x80039564 if prior != 0x55 else delayed))
        current = p.run(0x8002830C, args=(0x50, 0x802EDF50))[0]
        p.put(CURRENT, current)
        p.put(current + 0x6E0, ACTOR)
        if spare:
            p.put(current + STRIDE * spare, 0)
        else:
            p.put(FREE_CONTROLLER, 0)
        p.cpu.mem_write(phys(RESOURCE), data)
        p.put(0x802E72C4, RESOURCE)
        p.put(ACTOR + 0x98, RESOURCE)
        p.put(ACTOR + 0x7C, ACTOR + 0x108)
        waits = []

        def collect(cpu, pc, *_):
            waits.append(p.reg(ARGS[0]))

        p.cpu.hook_add(UC_HOOK_CODE, collect, begin=0x80028794, end=0x80028794)
        p.run(0x802EDCB8, 0x802EDE1C, (RESOURCE + 20, 0, 0x140, 0x141),
              stubs=dict.fromkeys((0x80028794, 0x80081148, 0x80064FA4, 0x80064C18), 0), count=100000)
        node = p.get(current)
        require(waits == [2] * 24 + [1] * 6, "fade waits")
        require(p.reg(UC_MIPS_REG_V1) == node and p.reg(UC_MIPS_REG_V0) == 12, "delay destination")
        require((p.get(node + 8) if node else None) == expected, "successor")
        if node:
            p.run(0x802EDE1C, 0x802EDE20)
            require(p.get(node + 0x6DA, 2) == 12, "delay write")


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
    monk_failures(rom)
    monk_successors(rom)
    for variant in (0, 1):
        for hit in (2, 3):
            monk_cycle(rom, inputs, variant, hit)
    print("N64 monk allocation cleanup, attack timing, clone failure and death entries verified")
    print("N64 monk delay destinations verified, including a synthetic zero base")
    print("Earth class scan, Earth palette cycle and both Fortress leaves verified on both images")
    print("N64 palette exhaustion and zero-handle translation verified separately")


if __name__ == "__main__":
    main()
