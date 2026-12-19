"""Check stock WESS pitch ranges, float rounding and command 9 on synthetic voices."""
import argparse
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_F0

from engine_contracts import ARGS, Probe
from layout import read_rom, require


def bank(rom):
    sizes = struct.unpack_from(">6H", rom, 0x947CA4)
    require(sizes == (683, 4, 740, 20, 598, 24), "patch / subpatch / waveform table")
    patches, stride, count, subsize, waves, wavesize = sizes
    sub = (0x947CB8 + patches*stride + 7) & ~7
    wave = (sub + count*subsize + 7) & ~7

    def bounds(fmt, base, n, size):
        values = [struct.unpack_from(fmt, rom, base + i*size)[0] for i in range(n)]
        return min(values), max(values)

    require(bounds(">B", sub + 4, count, subsize) == (36, 95), "base key")
    require(bounds(">b", sub + 5, count, subsize) == (0, 85), "fine adjustment")
    for offset in (8, 9):
        require(bounds(">b", sub + offset, count, subsize) == (0, 12), "pitch depth")
    require(bounds(">i", wave + 12, waves, wavesize) == (-1755, 644), "wave pitch")


def single(x):
    return struct.unpack(">f", struct.pack(">f", x))[0]


def ratio(cents, factor):
    step = single(2.0 ** ((1 if cents >= 0 else -1) / 1200.0))
    result = 1.0
    n = abs(cents)
    while n:
        if n & 1:
            result = single(result * step)
        step = single(step * step)
        n >>= 1
    return int.from_bytes(struct.pack(">f", result * factor), "big")


def check(p):
    require(p.get(0x800A81A0 + 4*9) == 0x80086D04, "driver 1 command 9")
    require(p.get(0x800B3D60, 8) == int.from_bytes(struct.pack(">d", 0.0122), "big"),
            "command scale")
    for factor in (0.5, 1.0):
        p.put(0x800A8200, int.from_bytes(struct.pack(">f", factor), "big"))
        for cents in (-16137, -1200, -99, -1, 0, 1, 99, 1200, 27341):
            p.run(0x800862E0, args=(cents & 0xFFFFFFFF,))
            require(p.reg(UC_MIPS_REG_F0) == ratio(cents, factor), ("ratio", cents))

    track, cmd, voices = 0x80300000, 0x80300100, 0x80300200
    patch, wave, synth = 0x80300400, 0x80300500, 0x80300600
    p.put(0x800BCA7C, voices)
    p.put(0x800BCA80, 4)
    p.put(0x800BA460, synth)
    p.put(0x800A8210, 0x80301000)
    p.put(track + 1, 4, 1)
    p.put(track + 52, cmd)
    p.put(patch + 4, 0x3C11, 2)
    p.put(patch + 8, 0x0C02, 2)
    p.put(wave + 20, (-1200) & 0xFFFFFFFF)
    for i, (flags, index) in enumerate(((0, 4), (128, 1), (192, 4), (128, 4))):
        v = voices + i*20
        p.put(v, flags << 24 | i << 8 | index)
        p.put(v + 5, 56 + i, 1)
        p.put(v + 8, patch)
        p.put(v + 12, wave)

    calls = []

    def observe(uc, pc, *_):
        if pc == 0x80089930:
            calls.append(tuple(p.reg(reg) for reg in ARGS[:3]))

    hook = p.cpu.hook_add(UC_HOOK_CODE, observe)
    try:
        for value in (-32768, -1, 0, 1, 32767):
            p.put(cmd, 9, 1)
            p.put(cmd + 1, value & 255, 1)
            p.put(cmd + 2, value >> 8 & 255, 1)
            for remaining in (0, 1, 2):
                p.put(track + 17, remaining, 1)
                p.put(track + 6, (value + 1) & 65535, 2)
                calls.clear()
                p.run(0x80086D04, args=(track,), stubs={0x80089930: 0})
                require(p.get(track + 6, 2) == value & 65535, "new pitch")
                offset = int(value * (12 if value < 0 else 2) * 0.0122)
                want = [(0x80301000, synth + i*28, ratio(-1200 + offset + (i-4)*100 - 17, 1.0))
                        for i in range(2, 2 + remaining)]
                require(calls == want, ("rate calls", value, remaining, calls, want))
                calls.clear()
                p.run(0x80086D04, args=(track,), stubs={0x80089930: 0})
                require(not calls, "identical value must not resend")
    finally:
        p.cpu.hook_del(hook)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    data = read_rom(parser.parse_args().rom)
    bank(data)
    check(Probe(data))
    print("Stock pitch bounds, 18 ratios and 15 command scenarios with repeats passed")
