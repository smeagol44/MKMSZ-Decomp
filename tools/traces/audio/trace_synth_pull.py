"""Run the stock one-voice graph in private memory. Only sample DMA is stubbed."""
import argparse
import math
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_F0, UC_MIPS_REG_F1, UC_MIPS_REG_F12,
                                UC_MIPS_REG_F13, UC_MIPS_REG_S0, UC_MIPS_REG_SP)

from census import signed, transfer, unpack
from engine_contracts import Probe, STACK, phys
from layout import BASE, layout, read_rom, require

SYNTH, CONFIG, HEAP, VOICE = 0x80300000, 0x80300100, 0x80300200, 0x80300300
WAVE, LOOP, BOOK, TRACK = 0x80300400, 0x80300500, 0x80300600, 0x80300700
OFFSET, SLOT, EVENT, OUTPUT = 0x80300800, 0x80300900, 0x80300A00, 0x80310000


def graph(p, mode=0):
    p.fill(SYNTH, 0x11000, 0)
    p.put(0x800A8210, 0)
    p.run(0x80088DB0, args=(HEAP, SYNTH + 0x1000, 0xD000))
    for offset, value in ((4, 1), (8, 8), (16, 0x8007D82C), (20, HEAP), (24, 32000)):
        p.put(CONFIG + offset, value)
    p.put(CONFIG + 28, mode, 1)
    p.put(CONFIG + 32, 0x800A9010)  # For mode 6, point to the mode 1 preset.
    p.run(0x80088D00, args=(SYNTH, CONFIG), count=180000)


def setup(p, kind=0, rate=0x3F800000, bypass=0, repeat=0, length=38):
    graph(p)
    # Bind one synthetic voice to the initialized unit, bypassing allocation.
    unit = p.get(SYNTH + 4)
    filt = p.get(unit + 12)
    require(filt == unit + 0x8C and p.get(filt + 4) == 0x80090FD0, "voice entry")
    p.put(VOICE + 8, unit)
    p.put(VOICE + 0x1A, bypass, 2)
    p.put(WAVE, 0x20000)
    p.put(WAVE + 4, length)
    p.put(WAVE + 8, kind, 1)
    p.put(WAVE + 12, LOOP)
    p.put(WAVE + 16, BOOK)
    p.put(LOOP, 8)
    p.put(LOOP + 4, 40)
    p.put(LOOP + 8, repeat)
    p.fill(LOOP + 12, 32, 0xAB)
    p.put(BOOK, 2)
    p.put(BOOK + 4, 8)
    for i, value in enumerate((16000, 40, 22, 2500)):
        p.put(STACK + 16 + i * 4, value)
    p.run(0x80089830, args=(SYNTH, VOICE, WAVE, rate))
    return filt, unit + 0x10


def pull(p, filt, frames, sample=0):
    # Observe both former census roots on the real indirect bus call.
    path = []

    def record(cpu, pc, *_):
        if pc in (0x80090FD0, 0x80091004):
            path.append((pc, p.reg(UC_MIPS_REG_SP), p.reg(UC_MIPS_REG_S0)))

    bus = p.get(SYNTH + 0x34)
    p.put(STACK + 16, OUTPUT)
    hook = p.cpu.hook_add(UC_HOOK_CODE, record, begin=0x80090FD0, end=0x80091004)
    try:
        end = p.run(p.get(bus + 4), args=(bus, OFFSET, frames, sample),
                    stubs={0x8007D658: 0x20203})[0]
    finally:
        p.cpu.hook_del(hook)
    require([v[0] for v in path] == [0x80090FD0, 0x80091004]
            and path[1][1:] == (path[0][1] - 0x50, filt)
            and p.reg(UC_MIPS_REG_SP) == STACK, "voice prologue and frame")
    require(OUTPUT < end < OUTPUT + 0x1000 and end % 8 == 0, "command cursor")
    return [(p.get(pc), p.get(pc + 4)) for pc in range(OUTPUT, end, 8)]


def check_exponent(rom, p):
    # The unreferenced normalization leaf and a 36-byte neighbor are
    # bracketed by a matched mixer and its directly called ramp builder.
    first, limit = 0x800918F0, 0x800919F4
    require(not any(first <= word < limit for word, in struct.iter_unpack(">I", rom)),
            "unexpected raw leaf pointer")
    for region in layout()[0]:
        if region.role != "cpu":
            continue
        resident = region.name == "global"
        code = unpack(rom, 0x1000 if resident else region.start, region.end,
                      0x80000400 if resident else BASE)
        for pc, word in code.items():
            if first <= pc < limit:
                continue
            edge = transfer(pc, word)
            require(not edge or not edge[1] or not first <= edge[1] < limit, "incoming edge")
            if word >> 26 != 15 or word & 65535 != 0x8009:
                continue
            register = word >> 16 & 31
            for step in range(4, 129, 4):
                low = code.get(pc + step, 0)
                if low >> 21 & 31 == register and low >> 26 in (9, 13):
                    address = 0x80090000 + (signed(low) if low >> 26 == 9 else low & 65535)
                    require(not first <= address < limit, "unexpected materialized address")

    # Stock O32 places low and high words in consecutive FPRs. Compare the
    # isolated helper to the inline code at the positive level-ratio bounds
    # and exercise the otherwise unreachable zero and negative cases too.
    for value in (0.0, 1 / 32767, 0.25, 0.5, 0.999, 1.0, 2.0, 32767.0, -2.0, -0.25):
        bits, = struct.unpack(">Q", struct.pack(">d", value))
        fraction, exponent = math.frexp(value)
        for inline in (False, True):
            p.reg(UC_MIPS_REG_F12, bits & 0xFFFFFFFF)
            p.reg(UC_MIPS_REG_F13, bits >> 32)
            if inline:
                p.reg(UC_MIPS_REG_F0, 0)  # independent power conversion in the same block
                p.reg(UC_MIPS_REG_F1, 0)
                p.run(0x80091AC8, 0x80091BA0)
                result = p.reg(UC_MIPS_REG_F12) | (p.reg(UC_MIPS_REG_F13) << 32)
                output = STACK + 0x40
            else:
                p.run(first, args=(0, 0, EVENT))
                result = p.reg(UC_MIPS_REG_F0) | (p.reg(UC_MIPS_REG_F1) << 32)
                output = EVENT
            require(result.to_bytes(8, "big") == struct.pack(">d", fraction) and
                    p.get(output) == exponent & 0xFFFFFFFF, "split exponent")


def check_ramp(p):
    # O32 doubles use consecutive FPR pairs. The fifth and sixth words
    # give a sample count and the address of the low half of the factor.
    def run(level, target, samples):
        for first, value in ((UC_MIPS_REG_F12, level), (UC_MIPS_REG_F12 + 2, target)):
            bits, = struct.unpack(">Q", struct.pack(">d", value))
            p.reg(first, bits & 0xFFFFFFFF)
            p.reg(first + 1, bits >> 32)
        p.put(STACK + 16, samples)
        p.put(STACK + 20, EVENT)
        p.put(EVENT, 0xABCD1234)
        whole = p.run(0x800919F4)[0]
        require(p.get(EVENT + 2, 2) == 0x1234, "ramp output width")
        return whole, p.get(EVENT, 2)

    for level, target in ((1, 1), (0, 20), (16, 1)):
        expected = (32767, 65535) if level <= target else (0, 0)
        require(run(level, target, 0) == expected, "zero-duration ramp")

    bins = [struct.unpack(">d", struct.pack(">II", p.get(addr), p.get(addr + 4)))[0]
            for addr in range(0x800B3FE0, 0x800B4020, 8)]
    for level, target in [(16, value) for value in range(8, 16)] + [(0, 32767), (32767, 0)]:
        mantissa, exponent = math.frexp(max(1, target) / max(1, level))
        # Compare the eight-sample factor with independent exponentiation.
        base = 1.0 + (bins[int(16 * mantissa) - 8] + exponent) * math.log(2) / 2**30
        for duration in (16, 80, 1024):
            scale = base ** (8 * (2**30 // duration))
            whole, low = run(level, target, duration)
            require(whole == int(scale) and abs(low - (scale - whole) * 65535) < 2,
                    ("ramp", level, target, duration, whole, low, scale))


def check_delay(p):
    # Artificial nonzero modes. Stock startup bypasses this optional path.
    for mode, count, length, packets in ((1, 3, 4000, 57), (2, 4, 4000, 72), (3, 1, 800, 26),
                                          (4, 1, 800, 24), (5, 1, 8000, 26), (6, 3, 4000, 57)):
        graph(p, mode)
        main, aux = p.get(SYNTH + 0x30), p.get(SYNTH + 0x34)
        effect = aux + 0x20
        require(p.get(p.get(main + 0x1C)) == effect and p.get(effect) == aux and
                p.get(effect + 4) == 0x80092140 and p.get(effect + 8) == 0x800924F0 and
                p.get(effect + 0x28) == 0x80092504, "delay hook")
        ring, sections = p.get(effect + 0x14), p.get(effect + 0x20)
        require(p.get(effect + 0x18) == ring and p.get(effect + 0x1C) == length and
                p.get(effect + 0x24, 1) == count, "delay dimensions")
        coeff = p.get(sections + 0x28 * (count - 1) + 0x20)
        rate = p.get(sections + 0x24)
        require(bool(coeff) == (mode in (1, 2, 6)) and bool(rate) == (mode in (3, 4)), "options")
        if coeff:
            require(p.get(coeff + 2, 2) == 6144 and p.get(coeff + 8, 16) == 0 and
                    p.get(coeff + 24, 2) == 10240 and p.get(coeff + 38, 2) == 381, "preset tap")
            # Invoke the installed setter explicitly. No in-game caller is assumed.
            p.put(EVENT, 16384)
            p.run(p.get(effect + 0x28), args=(effect, 9 + 8 * (count - 1), EVENT))
            require(p.get(coeff + 2, 2) == 8192 and p.get(coeff + 0x2C) == 1 and
                    [p.get(coeff + 24 + 2 * i, 2) for i in range(8)] ==
                    [8192 >> i for i in range(8)], "changed coefficient")
        p.put(STACK + 16, OUTPUT)
        end = p.run(p.get(main + 4), args=(main, OFFSET, 16, 0))[0]
        require(end == OUTPUT + 8 * packets and p.get(effect + 0x18) == ring + 32, "delay cursor")
        out = [p.get(pc) for pc in range(OUTPUT, end, 8)]
        require(out[5:7] == [0x0C00DA83, 0x0C005A82] and out[-4] == 0x0A000800, "delay mix")
        if coeff:
            require(0x0E012000 in out and not p.get(coeff + 0x2C), "coefficient command")
        if rate:
            require(out[17] == (0x05017FFF if mode == 3 else 0x05018000) and
                    not p.get(rate + 0x24), "delay rate")
        if mode == 5:
            # Exercise all eight setters on the single section without options.
            for field, value in enumerate((95, 265, 3, 4, 5, 1000, 700, 16384)):
                p.put(EVENT, value)
                require(not p.run(p.get(effect + 0x28), args=(effect, field + 2, EVENT))[0], "setter")
            require(p.get(sections) == 88 and p.get(sections + 4) == 264 and
                    [p.get(sections + i, 2) for i in (8, 10, 12)] == [4, 3, 5], "section update")
            require(p.get(sections + 0x10) and p.get(sections + 0x1C) and
                    not p.get(sections + 0x20) and not p.get(sections + 0x24), "no new options")


def check(p):
    check_delay(p)
    filt, source = setup(p)
    head = p.get(filt + 0x3C)
    out = pull(p, filt, 16)
    require(not p.get(filt + 0x3C) and not p.get(filt + 0x40) and
            p.get(SYNTH + 0x2C) == head, "recycle start")
    require(p.get(WAVE + 4) == 36 and p.get(source + 0x38) == 16 and
            p.get(source + 0x44) == 0x20009 and p.get(filt + 0x48) == 1, "start ADPCM")
    require(len(out) == 17 and out[2:5] == [(0x0B000100, phys(BOOK + 8)),
            (0x08000000, 16), (0x04000000, 0x20200)] and out[8][0] == 0x05018000, "decode")
    require(p.get(p.get(source + 0x18), 32) == int.from_bytes(b"\xAB" * 32, "big"), "loop copy")

    # Command 15 changes the track byte and queues type 12 for the active voice.
    p.put(0x800BCA80, 1)
    p.put(0x800BCA7C, SLOT)
    p.put(0x800BA460, VOICE)
    p.put(SLOT, 0x80000001)
    p.put(TRACK + 1, 1, 1)
    p.put(TRACK + 17, 1, 1)
    p.put(TRACK + 0x34, EVENT)
    p.put(EVENT, 0x0F63, 2)
    p.put(SYNTH + 0x1C, 32)
    mix = p.get(filt + 0x20)
    p.run(0x800874B8, args=(TRACK,))
    require(p.get(TRACK + 12, 1) == 99 and p.get(head + 8, 2) == 12, "driver update")
    pull(p, filt, 8, 16)
    require(p.get(filt + 0x3C) == head and p.get(filt + 0x18, 2) == 40, "defer")
    pull(p, filt, 8, 24)
    require(not p.get(filt + 0x3C) and p.get(filt + 0x18, 2) == 99
            and p.get(filt + 0x20) == mix, "type 12 pan at equality")
    p.run(0x800897B0, args=(SYNTH, VOICE))
    require(len(pull(p, filt, 16, 32)) == 2 and not p.get(filt + 0x48)
            and not p.get(source + 0x38), "stop and rewind")

    filt, source = setup(p, kind=1)
    out = pull(p, filt, 16)
    require(p.get(source + 4) == 0x800907F4 and p.get(source + 0x44) == 0x20020
            and out[2:4] == [(0x08000140, 40), (0x04000000, 0x20200)], "PCM")
    filt, source = setup(p, repeat=0xFFFFFFFF)
    out = pull(p, filt, 55)
    require(p.get(source + 0x38) == 23 and p.get(source + 0x3C) == 7 and
            (0x0F000000, phys(p.get(source + 0x18))) in out, "wrap")
    filt, source = setup(p, length=18)
    require((0x020001A0, 64) in pull(p, filt, 64), "clear missing samples")
    for bypass in (0, 1):
        filt, source = setup(p, rate=0x3FC00000, bypass=bypass)
        out = pull(p, filt, 15)
        require(p.get(source + 0x38) == (15 if bypass else 22)
                and out[7 if bypass else 8][0] == (0x0A000160 if bypass else 0x0501C000), "rate")
        require(p.get(p.get(filt) + 0x20) == (0 if bypass else 0x3F000000), "fraction")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    p = Probe(rom)
    check_exponent(rom, p)
    # Install the stock thread FCSR before exercising a zero duration.
    p.run(0x80096800, args=(0x01000800,))
    check_ramp(p)
    check(p)
    print("Stock voice queue, source pulls, loop, tail, resampling, bypass, delay, exponent and ramp passed")
