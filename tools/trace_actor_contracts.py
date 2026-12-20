"""Bounded checks of stock pad query, animation and scheduler contracts.

Use the verified USA Rev. 0 image and research dependencies. No ROM writes,
devices, real context switches, game boot or original data exports.
"""
import argparse
from itertools import product

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2

from engine_contracts import CURRENT, OBJECT, PARENT, SENTINEL, Probe
from layout import DELTA, read_rom, require
from workpkg import tail_references


def references(rom):
    """Include absolute words, transfers and nearby high/low pointer pairs."""
    for entry, expected in (
        (0x800019F0, (0x800142C4,)),
        (0x80001D08, (0x8003C3A0,)),
        (0x80001ED8, (0x8003C564,)),
        (0x8008B220, (0x800019D8, 0x80001D80)),
        (0x80001BA0, (0x8003C2B0,)),
        (0x80001C90, (0x8003C60C,)),
        (0x80001CBC, (0x8003C644,)),
        (0x80030178, (0x80008598, 0x800293F0)),
        (0x80030208, (0x80008538, 0x800293C8)),
        (0x800317C8, (0x800317B0, 0x80031AA8)),
        (0x8003196C, (0x80031B70, 0x80031B9C)),
        (0x80031B00, (0x8003181C, 0x80031A70)),
    ):
        refs = tail_references(rom, "global", entry, entry + 4)
        require(len(refs) == len(expected) and
                all(ref.startswith(f"global {site:08X} ") and "transfer to" in ref
                    for ref, site in zip(refs, expected)), (hex(entry), refs))


def pad_query(rom):
    p = Probe(rom)
    # Supply status bytes directly. The three OS services only return.
    stubs = {0x8008B180: 0, 0x8008F1A0: 0, 0x8008B200: 0}
    port = 0x800C1150
    for status, error in product((0, 1, 2, 255), (0, 4, 8, 255)):
        p.put(port, 0xABCD0000 | status << 8 | error)
        for entry, arg, which, want in (
            (0x8000196C, 0, 3, error == 0),
            (0x80001BA0, 0, 2, not status & 1),
            (0x80001BA0, 0xDEADBEEF, 2, not status & 1),
            (0x8003C2A0, 0, 2, not status & 1),
        ):
            got = p.run(entry, args=(arg,), stubs=stubs, watch=(port, port + 16))
            require(got == (want, [which], []), (hex(entry), status, error, got))

    # These wrappers forward the external status. Do not run the Pak
    # services or the caller which temporarily replaces the stack.
    for entry, service in ((0x80001C90, 0x8008CB60), (0x80001CBC, 0x8008D2F0)):
        for status in (0, 10, 0xFFFFFFFF):
            got = p.run(entry, args=(OBJECT,), stubs={service: status})[0]
            require(got == status, ("status forwarding", hex(entry), status))


def pad_poll(rom):
    """Differential against the blocking reader. Supply already decoded port data."""
    start, end = 0x80001D3C, 0x80001ED8
    require(not tail_references(rom, "global", start, end, skip=range(start - DELTA, end - DELTA, 4)),
            "unexpected pad poll entry or interior reference")
    for i in range(0, 0x138, 4):
        a = 0x80001A20 + i - DELTA
        b = 0x80001D88 + i - DELTA
        left = int.from_bytes(rom[a:a+4], "big")
        right = int.from_bytes(rom[b:b+4], "big")
        if left != right:
            require(left >> 26 == right >> 26 == 2 and (right - left) * 4 == b - a,
                    ("different pad translation", hex(i)))
    p = Probe(rom)
    receive, get, restart = 0x8008F1A0, 0x8008B2D0, 0x8008B220
    queue, pad, cached, fast = 0x802E72A8, 0x802C1950, 0x8009A5A0, 0x802909D8
    calls = []

    def observe(cpu, pc, *_):
        if pc == receive:
            require(p.reg(UC_MIPS_REG_A1) == 0, "unexpected queue destination")
            calls.append((pc, p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A2)))
        else:
            calls.append((pc, p.reg(UC_MIPS_REG_A0)))

    for pc in (receive, get, restart):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)

    def read(entry, status=0):
        calls.clear()
        p.put(pad, 0x8040, 2)
        p.put(cached, 0xA5A5)
        p.put(fast, 7)
        got = p.run(entry, stubs={receive: status, get: 0, restart: 0})[0]
        require(got == p.get(cached), "pad cache")
        return got, p.get(fast), p.get(pad, 2)

    unchanged = 0xA5A5, 7, 0x8040
    require(read(start, 0xFFFFFFFF) == unchanged and calls == [(receive, queue, 0)], "empty poll")
    for x, y, error in product((-61, -60, -21, -20, 0, 20, 21, 60, 61),
                               (-21, -20, 0, 20, 21), (0, 4, 8, 12)):
        p.put(pad + 2, x & 255, 1)
        p.put(pad + 3, y & 255, 1)
        p.put(pad + 4, error, 1)
        blocking = read(0x800019F0)
        require(calls == [(receive, queue, 1), (get, pad)], "blocking pad sequence")
        poll = read(start)
        require(calls == [(receive, queue, 0), (get, pad), (restart, queue)], "poll sequence")
        buttons = 0x8040 | (0x100 if x > 20 else 0x200 if x < -20 else 0)
        buttons |= 0x800 if y > 20 else 0x400 if y < -20 else 0
        mapped = 0
        for address in range(0x8009A5A8, 0x8009A5E0, 4):
            if p.get(address, 2) & buttons:
                mapped |= p.get(address + 2, 2)
        expected = unchanged if error in (4, 8) else (mapped, abs(x) > 60, buttons)
        require(blocking == poll == expected, ("pad poll", x, y, error, blocking, poll, expected))


def locomotion(rom):
    p = Probe(rom)
    p.put(CURRENT, PARENT)
    p.put(PARENT + 0x6E0, OBJECT)
    p.put(OBJECT + 0x78, 2, 2)
    for entry, table, action, selector in (
        (0x80030178, 0x8009F86C, 0x305, 1), (0x80030208, 0x8009F8E4, 0x307, 2),
    ):
        p.put(table + 8, 0x0007000B)
        for flip in (0, 16):
            p.put(OBJECT + 0x8C, flip, 2)
            result = p.run(entry)[0]
            negative = bool(flip) != (selector == 2)
            require(result == selector == p.get(PARENT + 0x6FC) and
                    p.get(PARENT + 0x6AA, 2) == action and p.get(PARENT + 0x6F4) == 7 and
                    p.get(PARENT + 0x6F8) == (-176 if negative else 176) & 0xFFFFFFFF,
                    ("motion selector", hex(entry), flip))


def frame_offsets(rom):
    p = Probe(rom)
    p.put(CURRENT, PARENT)
    p.put(PARENT + 0x6E0, OBJECT)
    old, new = 0x80310000, 0x80310100
    x, y = 0x1234, 0x5678
    for record, width, height, dx, dy in ((old, 9, 12, 3, 4), (new, 16, 27, -2, 5)):
        p.put(record, record + 32)
        p.put(record + 4, width << 16 | height)
        p.put(record + 8, (dx & 0xFFFF) << 16 | dy)
    for before, after in product((0, 16, 32, 48), repeat=2):
        p.put(OBJECT + 0x7C, old)
        p.put(OBJECT + 0x8C, before, 2)
        p.put(OBJECT + 0x2C, x)
        p.put(OBJECT + 0x30, y)
        p.put(PARENT + 0x70C, 101)
        p.put(PARENT + 0x710, 202)
        p.run(0x80031B00, args=(1, new, after))
        dx = (5 if before & 16 else 3) - (17 if after & 16 else -2)
        dy = (7 if before & 32 else 4) - (21 if after & 32 else 5)
        require(p.get(OBJECT + 0x2C) == (x + (dx << 16)) & 0xFFFFFFFF and
                p.get(OBJECT + 0x30) == (y + (dy << 16)) & 0xFFFFFFFF,
                ("anchor adjustment", before, after))
        require(p.get(OBJECT + 0x7C) == new and p.get(OBJECT + 0x8C, 2) == after and
                p.get(OBJECT + 0x94) == new + 32 and p.get(OBJECT + 0x84) == 0x10001B and
                p.get(PARENT + 0x70C) == 101 and p.get(PARENT + 0x710) == 202,
                ("frame installation", before, after))


def animation_step(rom):
    p = Probe(rom)
    stream = 0x80310000
    p.put(CURRENT, PARENT)
    p.put(PARENT + 0x6E0, OBJECT)
    p.put(OBJECT + 0x98, stream)
    p.put(OBJECT + 0x7C, stream + 0x100)
    for words, advance, result in (
        ((0,), 4, 0x8000),
        ((13, 0), 8, 0x8000),
        ((1, 123, 44), 44, 0x4000),
        ((0x100, 0), 4, 0x8000),
        ((13, 0x100, 0x200), 8, 0x4000),
    ):
        p.put(PARENT + 0x6E4, stream)
        for i, word in enumerate(words):
            p.put(stream + 4 * i, word)
        got = p.run(0x800317C8, args=(OBJECT,))[0]
        require((got, p.get(PARENT + 0x6E4)) == (result, stream + advance), ("step", words))
    # Only the alternate interpreter is used here. Timer zero first wraps.
    for timer, word, expected, delta in ((0, 13, 65535, 0), (2, 13, 1, 0),
                                          (1, 0, 9, 0), (1, 13, 9, 8)):
        p.put(PARENT + 0x6E4, stream)
        p.put(PARENT + 0x6A6, 9, 2)
        p.put(PARENT + 0x6A8, timer, 2)
        p.put(stream, word)
        p.put(stream + 4, 0)
        p.run(0x8003174C)
        require(p.get(PARENT + 0x6A8, 2) == expected and
                p.get(PARENT + 0x6E4) == stream + delta, ("rate", timer, word))


def scheduler(rom):
    p = Probe(rom)
    switch = 0x8007CAF8
    calls = []

    def observe(*_):
        calls.append((p.reg(UC_MIPS_REG_A0), p.reg(UC_MIPS_REG_A1)))

    p.cpu.hook_add(UC_HOOK_CODE, observe, begin=switch, end=switch)
    p.put(SENTINEL, PARENT)
    p.put(PARENT, 0)
    for mode, kind, wait, remaining, runs in (
        (0, 1, 4, 1, False), (2, 1, 2, 0, True), (2, 1, 3, 0, True),
        (3, 0x401, 1, 0, True), (3, 0x401, 0, 65535, False),
        (4, 0x400, 2, 1, False), (4, 1, 1, 1, False),
    ):
        calls.clear()
        p.put(PARENT + 0x6D8, kind, 2)
        p.put(PARENT + 0x6DA, wait, 2)
        p.put(0x802ECE2C, mode, 2)
        p.put(0x802ECD44, 2, 2)
        p.put(0x802E7DF4, 4)
        p.fill(0x801AE480, 64, 0xAB)
        p.run(0x80028610, stubs={switch: 0})
        require(calls == ([(PARENT + 8, 0x802E71F8)] if runs else []) and
                p.get(PARENT + 0x6DA, 2) == remaining and p.get(CURRENT) == 0 and
                p.get(0x802ECD44, 2) == 0, ("dispatch", mode, kind, wait, calls))
        clears = runs and mode < 3
        require(p.get(0x802E7DF4) == (0 if clears else 4) and
                p.get(0x801AE480, 64) == (0 if clears else int("AB" * 64, 16)),
                ("saved entries", mode, kind, wait))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    for check in (references, pad_query, pad_poll, locomotion, frame_offsets, animation_step, scheduler):
        check(image)
        print(check.__name__, "passed")
