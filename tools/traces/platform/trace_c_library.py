"""Run the text formatter and the 64-bit helpers against Python's results.

The stock routines at 8008E880 and 8008E550-8008E810 run with the stock
library below them. Inputs are synthetic. The formatter is compared on
ordinary conversions only: at most 15 significant digits, no value halfway
between two decimal results, and `#o`, `%p` and `%n` against the rules read
from the code. One difference from standard C is expected and checked: a fixed
conversion whose first digit falls just behind the last printed place prints
zero instead of rounding up, so %.2f of 0.006 gives 0.00. This is evidence for the names and the ledger rows, not a
claim of full conformance.
"""
from argparse import ArgumentParser
from math import copysign
import struct

from unicorn.mips_const import (
    UC_MIPS_REG_F0, UC_MIPS_REG_F1, UC_MIPS_REG_F12, UC_MIPS_REG_F13, UC_MIPS_REG_V0, UC_MIPS_REG_V1,
)

from engine_contracts import ARGS, OBJECT, PARENT, STACK, Probe
from layout import read_rom, require

FORMAT = 0x8008E880
OUT, TEXT, STRINGS = OBJECT, PARENT, PARENT + 0x400
MASK32, MASK64 = 0xFFFFFFFF, 0xFFFFFFFFFFFFFFFF


def signed(value, bits):
    value &= (1 << bits) - 1
    return value - (value >> bits - 1 << bits)


def place(p, words):
    """O32 arguments from the first word on. The stack starts at word four."""
    for i, value in enumerate(words):
        if i < 4:
            p.reg(ARGS[i], value & MASK32)
        else:
            p.put(STACK + 4 * i, value & MASK32)


def pair(value):
    value &= MASK64
    return [value >> 32, value & MASK32]


def text(p, template, *values):
    """string_format's output for one format string."""
    p.cpu.mem_write(TEXT & 0x1FFFFFFF, template.encode() + b"\0")
    words, at = [OUT, TEXT], STRINGS
    for value in values:
        if isinstance(value, str):
            p.cpu.mem_write(at & 0x1FFFFFFF, value.encode() + b"\0")
            words.append(at)
            at += 0x100
        elif isinstance(value, float):
            words += [0] * (len(words) % 2) + list(struct.unpack(">2I", struct.pack(">d", value)))
        elif isinstance(value, tuple):          # a 64-bit integer
            words += [0] * (len(words) % 2) + pair(value[0])
        else:
            words.append(value)
    place(p, words)
    length = signed(p.run(FORMAT, count=400000)[0], 32)
    data = bytes(p.cpu.mem_read(OUT & 0x1FFFFFFF, length + 1))
    require(length >= 0 and data[-1] == 0 and 0 not in data[:-1], ("terminated", template, data))
    return data[:-1].decode()


def places(spec):
    """Digits after the point that a fixed conversion asks for."""
    return int(spec[:-1].partition(".")[2]) if "." in spec else 6


def decimal_exponent(value):
    return int(f"{value:e}".partition("e")[2])


def formats(rom):
    p, count = Probe(rom), 0

    def same(template, want, *values):
        nonlocal count
        got = text(p, template, *values)
        require(got == want, (template, values, got, want))
        count += 1

    for flags in ("", "-", "0", "+", " ", "-+", "+0"):
        for size in ("", "1", "9"):
            for precision in ("", ".0", ".4"):
                spec = flags + size + precision
                for value in (0, 1, -1, 12345, 0x7FFFFFFF, -0x80000000):
                    want = (f"%{spec}d" % value)
                    if value == 0 and precision == ".0":
                        continue                # C prints no digit, Python prints one
                    if precision and "0" in flags:
                        continue                # C ignores the flag then, Python does not
                    same(f"<%{spec}d>", f"<{want}>", value)
    for value in (0, 7, 0xBEEF, 0xFFFFFFFF):
        for spec in ("u", "x", "X", "o", "08x", "-12o"):
            same(f"%{spec}|", (f"%{spec}|" % value), value)
    same("[%.0d]", "[]", 0)
    same("%#x %#X %#o", "0x1f 0X1F 037", 31, 31, 31)
    same("%hd %hu %ld", "-1 65535 -65537", 0xFFFFFFFF, 0xFFFFFFFF, -65537)
    same("%lld %llu %Lx", "-1099511627776 18446744073709551615 123456789abcdef0",
         (-1 << 40,), (-1,), (0x123456789ABCDEF0,))
    same("%s/%.2s/%5s/%-5s/%c%%", "sub/ze/   ro/ice  /k%", "sub", "zero", "ro", "ice", ord("k"))
    same("%*d%-*d%.*s", "    78   ab", 5, 7, 4, 8, 2, "abc")
    same("%p %q", "beef q", 0xBEEF)
    for value in (0.0, 1.0, -1.0, 0.1, 2.0 / 3, 123456.789, 1e-5, -4.2e-9, 9.999999, 1e20, 6.02e23, 3.5e-100, 1e200):
        for spec in ("f", ".0f", ".2f", "12.3f", "-12.1f", "e", ".3e", ".0e", "E", "g", ".3g", ".10g", "G", "+g", "012.4f"):
            shown = value
            if spec.endswith("f") and value and decimal_exponent(value) + 1 + places(spec) <= 0:
                shown = copysign(0.0, value)    # no digit is kept, so none is rounded up
            want = f"%{spec}" % shown
            if sum(c.isdigit() for c in want.split("e")[0].split("E")[0].strip(" 0-+.")) > 15:
                continue                        # beyond the digits the routine produces
            same(f"%{spec}", want, value)
    same("%.2f %.0f %.0f", "0.00 0 2", .006, .9, 1.5)
    same("%f %e", "Inf NaN", float("inf"), float("nan"))
    same("%f", "-Inf", float("-inf"))
    return count


def divide(a, b):
    """Unsigned division as the stock helpers do it.

    With a divisor above 32 bits they stop shifting it up one step early when
    it meets the dividend exactly. A dividend that is the divisor times two,
    four and so on gets a quotient one too low and the divisor as remainder.
    """
    q, rest = divmod(a, b)
    if b >> 32 and not rest and q > 1 and not q & q - 1:
        return q - 1, b
    return q, rest


def quotient(a, b):
    """Signed division truncates toward zero."""
    q = divide(abs(a), abs(b))[0]
    return -q if (a < 0) != (b < 0) else q


def remainder(a, b):
    """The sign follows the dividend."""
    rest = divide(abs(a), abs(b))[1]
    return -rest if a < 0 else rest


def corrected(a, b):
    """The adjustment both division records apply to a truncated result.

    It fits a processor that rounds down. This one truncates, so a positive
    remainder with a negative quotient is adjusted although it was right.
    """
    q = quotient(a, b)
    rest = a - q * b
    return (q + 1, rest - b) if q < 0 < rest else (q, rest)


SAMPLES = (0, 1, 2, 10, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x100000000, 0x123456789ABCDEF,
           0x7FFFFFFFFFFFFFFF, 0x8000000000000000, 0xFFFFFFFFFFFFFFFE, 0xFFFFFFFFFFFFFFFF)


def wide(rom):
    p, count = Probe(rom), 0
    s = lambda v: signed(v, 64)
    modulo = lambda a, b: (r + b if (r := remainder(a, b)) and (r < 0) != (b < 0) else r)
    table = {
        0x8008E588: lambda a, b: divide(a, b)[1], 0x8008E5A4: lambda a, b: divide(a, b)[0],
        0x8008E5F8: lambda a, b: divide(a, b)[1], 0x8008E614: lambda a, b: quotient(s(a), s(b)),
        0x8008E708: lambda a, b: modulo(s(a), s(b)),
        0x8008E630: lambda a, b: a * b,
    }
    shifts = {0x8008E550: lambda a, n: a >> n, 0x8008E5C0: lambda a, n: a << n, 0x8008E7B0: lambda a, n: s(a) >> n}

    def run(start, a, b, want):
        nonlocal count
        place(p, pair(a) + pair(b))
        p.run(start)
        got = p.reg(UC_MIPS_REG_V0) << 32 & MASK64 | p.reg(UC_MIPS_REG_V1) & MASK32
        require(got == want & MASK64, (hex(start), hex(a), hex(b), hex(got), hex(want & MASK64)))
        count += 1

    for a in SAMPLES:
        for b in SAMPLES:
            for start, rule in table.items():
                if b or start == 0x8008E630:
                    run(start, a, b, rule(a, b))
        for n in (0, 1, 31, 32, 33, 63):
            for start, rule in shifts.items():
                run(start, a, n, rule(a, n))
        for divisor in (1, 10, 0xFFFF):         # two result pointers, a pair and a short
            place(p, [OUT, OUT + 8, *pair(a), divisor])
            p.run(0x8008E670)
            require((p.get(OUT, 8), p.get(OUT + 8, 8)) == divmod(a, divisor), "short divisor")
            count += 1
        for b in (1, 10, -10, 0x100000000):     # hidden result pointer, then two pairs
            place(p, [OUT, 0, *pair(a), *pair(b)])
            p.run(0x80097D64)
            q, rest = corrected(s(a), b)
            require((p.get(OUT, 8), p.get(OUT + 8, 8)) == (q & MASK64, rest & MASK64),
                    ("wide division", hex(a), b, hex(p.get(OUT, 8)), hex(p.get(OUT + 8, 8))))
            count += 1
    for a in (0, 7, -7, 0x7FFFFFFF, -0x80000000):
        for b in (1, 2, -3, 10):
            place(p, [OUT, a, b])
            p.run(0x80097CE0)
            q, rest = corrected(a, b)
            require((p.get(OUT), p.get(OUT + 4)) == (q & MASK32, rest & MASK32), "word division")
            count += 1
    return count


def scale(rom):
    p, count = Probe(rom), 0
    for value in (1.5, -0.25, 0.0):
        for power in (0, 1, 8, 30, 31, 32):
            high, low = struct.unpack(">2I", struct.pack(">d", value))
            p.reg(UC_MIPS_REG_F12, low)
            p.reg(UC_MIPS_REG_F13, high)
            p.reg(ARGS[2], power)
            p.run(0x800919D0)
            words = p.reg(UC_MIPS_REG_F1) & MASK32, p.reg(UC_MIPS_REG_F0) & MASK32
            got, = struct.unpack(">d", struct.pack(">2I", *words))
            # The factor is a signed word, so 31 changes the sign and 32 wraps to one.
            require(got == value * signed(1 << (power & 31), 32), ("scale", value, power, got))
            count += 1
    return count


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    print(f"{formats(image)} text, {wide(image)} integer and {scale(image)} scale cases passed")
