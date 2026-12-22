"""The target's 64-bit division helpers: contract, host replacement and a check against the ROM.

Operation Delta X. Recovered C calls two compiler runtime helpers of the target
build that Delta IX identified structurally (experiments/delta9/platform_identities.tsv):

    func_800980A0   signed 64-bit division, by sign folding into an unsigned divide
    func_80098210   unsigned 64-bit division, a front end that picks one of two
                    unsigned routines by the divisor's high word

A host must replace them with its own arithmetic. The obvious replacement, the
C operator on long long, is wrong in two cases: the quotient of INT64_MIN by -1
is undefined in C and raises SIGFPE on x86, and a zero divisor is undefined in
C. This tool states the contract, checks the host implementation in
experiments/delta10/compat/runtime64.c against it, and, with --rom, executes the
original routines from the user's own ROM in a small MIPS interpreter and
compares every result:

    python3 tools/target_arith.py                      # model self-check, media-free
    python3 tools/target_arith.py --rom baserom.z64    # the ROM routines against the model

The interpreter decodes only the integer instructions these routines use and
fails closed on anything else. No ROM byte or instruction is written anywhere:
the output is counts and verdicts.
"""

import argparse
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import platform_identity  # noqa: E402

MASK32, MASK64 = 0xFFFFFFFF, (1 << 64) - 1
SIGNED, UNSIGNED = 0x800980A0, 0x80098210
# The two helpers and the unsigned routines they reach, one contiguous range.
CODE_START, CODE_END = 0x80097ED8, 0x80098228
RETURN = 0x0BAD0000
BREAK_DIVIDE = 7          # break 7: the divide-by-zero trap GCC emits after divu


class Trap(Exception):
    """The routine executed break: the target raises a breakpoint exception."""

    def __init__(self, code):
        super().__init__(f"break {code}")
        self.code = code


class Unsupported(Exception):
    pass


def s32(x):
    return x - (1 << 32) if x & 0x80000000 else x


def run(code, base, entry, args, limit=20000):
    """Execute from entry with a0..a3 = args until it returns to the caller. Returns (v0, v1, steps)."""
    r = [0] * 32
    r[4:8] = [a & MASK32 for a in args]
    r[29], r[31] = 0x80300000, RETURN
    hi = lo = 0
    mem = {}
    pc, steps = entry, 0

    def fetch(addr):
        i = (addr - base) >> 2
        if addr & 3 or not 0 <= i < len(code):
            raise Unsupported(f"fetch outside the routines at {addr:08X}")
        return code[i]

    def step(addr):
        """Execute one instruction. Returns a branch target or None."""
        nonlocal hi, lo
        w = fetch(addr)
        op, rs, rt, rd, sa, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31, w & 63
        imm = w & 0xFFFF
        simm = imm - 0x10000 if imm & 0x8000 else imm
        a, b = r[rs], r[rt]
        target, value, dest = None, None, None
        if op == 0:
            if fn == 0:
                value, dest = (b << sa) & MASK32, rd
            elif fn == 2:
                value, dest = b >> sa, rd
            elif fn == 3:
                value, dest = (s32(b) >> sa) & MASK32, rd
            elif fn == 4:
                value, dest = (b << (a & 31)) & MASK32, rd
            elif fn == 6:
                value, dest = b >> (a & 31), rd
            elif fn == 7:
                value, dest = (s32(b) >> (a & 31)) & MASK32, rd
            elif fn == 8:
                target = a
            elif fn == 9:
                target, value, dest = a, addr + 8, rd
            elif fn == 13:
                raise Trap((w >> 16) & 0x3FF)   # break code, as assemblers write "break 7"
            elif fn == 16:
                value, dest = hi, rd
            elif fn == 17:
                hi = a
            elif fn == 18:
                value, dest = lo, rd
            elif fn == 19:
                lo = a
            elif fn == 24:
                p = s32(a) * s32(b) & MASK64
                hi, lo = p >> 32, p & MASK32
            elif fn == 25:
                p = a * b
                hi, lo = p >> 32, p & MASK32
            elif fn == 26:
                if b:   # with a zero divisor HI and LO are undefined; the code traps first
                    q = abs(s32(a)) // abs(s32(b)) * (1 if (s32(a) < 0) == (s32(b) < 0) else -1)
                    lo, hi = q & MASK32, (s32(a) - q * s32(b)) & MASK32
            elif fn == 27:
                if b:
                    lo, hi = a // b, a % b
            elif fn in (32, 33):
                value, dest = (a + b) & MASK32, rd
            elif fn in (34, 35):
                value, dest = (a - b) & MASK32, rd
            elif fn == 36:
                value, dest = a & b, rd
            elif fn == 37:
                value, dest = a | b, rd
            elif fn == 38:
                value, dest = a ^ b, rd
            elif fn == 39:
                value, dest = ~(a | b) & MASK32, rd
            elif fn == 42:
                value, dest = int(s32(a) < s32(b)), rd
            elif fn == 43:
                value, dest = int(a < b), rd
            else:
                raise Unsupported(f"special function {fn} at {addr:08X}")
        elif op == 1:
            if rt in (0, 1):
                take = (s32(a) < 0) == (rt == 0)
                target = (addr + 4 + (simm << 2)) & MASK32 if take else "skip"
            else:
                raise Unsupported(f"regimm {rt} at {addr:08X}")
        elif op in (2, 3):
            target = ((addr + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
            if op == 3:
                value, dest = addr + 8, 31
        elif op in (4, 5, 6, 7):
            take = {4: a == b, 5: a != b, 6: s32(a) <= 0, 7: s32(a) > 0}[op]
            target = (addr + 4 + (simm << 2)) & MASK32 if take else "skip"
        elif op == 9:
            value, dest = (a + simm) & MASK32, rt
        elif op == 10:
            value, dest = int(s32(a) < simm), rt
        elif op == 11:
            value, dest = int(a < (simm & MASK32)), rt
        elif op == 12:
            value, dest = a & imm, rt
        elif op == 13:
            value, dest = a | imm, rt
        elif op == 14:
            value, dest = a ^ imm, rt
        elif op == 15:
            value, dest = (imm << 16) & MASK32, rt
        elif op == 35:
            value, dest = mem.get((a + simm) & MASK32, 0), rt
        elif op == 43:
            mem[(a + simm) & MASK32] = b
        else:
            raise Unsupported(f"opcode {op} at {addr:08X}")
        if dest:
            r[dest] = value
        return target

    while True:
        steps += 1
        if steps > limit:
            raise Unsupported("step limit")
        target = step(pc)
        if target is None:
            pc += 4
            continue
        steps += 1
        if step(pc + 4) is not None:
            raise Unsupported(f"branch in a delay slot at {pc + 4:08X}")
        if target == "skip":
            pc += 8
        elif target == RETURN:
            return r[2], r[3], steps
        else:
            pc = target


def split(x):
    x &= MASK64
    return x >> 32, x & MASK32


def target_call(code, entry, n, d):
    """The helper at entry on 64-bit operands, as o32 passes them: (a0:a1, a2:a3) -> v0:v1."""
    v0, v1, _ = run(code, CODE_START, entry, (*split(n), *split(d)))
    return (v0 << 32) | v1


# ---------------------------------------------------------------------------
# The contract, and the inputs that exercise it


def model_signed(n, d):
    """func_800980A0: the unsigned routine on the magnitudes, negated when the signs differ.

    Truncates toward zero, modulo 2^64: INT64_MIN / -1 is INT64_MIN (no trap). A zero
    divisor traps (break 7). It inherits the unsigned routine's inexact quotients.
    """
    n &= MASK64
    d &= MASK64
    if d == 0:
        raise Trap(BREAK_DIVIDE)
    neg_n, neg_d = n >> 63, d >> 63
    un = (-n & MASK64) if neg_n else n
    ud = (-d & MASK64) if neg_d else d
    q = model_unsigned(un, ud)
    return (-q & MASK64) if neg_n != neg_d else q


def model_unsigned(n, d):
    """func_80098210: the target's unsigned 64-bit quotient. A zero divisor traps (break 7).

    Divisors below 2^32 take a divu-based routine (80097FD4) that is exact. Larger
    divisors take a shift-and-subtract routine (80097ED8) whose alignment loop stops
    one step early when the dividend is exactly divisor * 2^j for j >= 1: it then
    returns 2^j - 1 instead of 2^j. Every other quotient is exact.
    """
    n &= MASK64
    d &= MASK64
    if d == 0:
        raise Trap(BREAK_DIVIDE)
    q = n // d
    if d >> 32 and n % d == 0 and q > 1 and q & (q - 1) == 0:
        return q - 1
    return q


def exact_unsigned(n, d):
    """Mathematical unsigned quotient, for counting where the target differs."""
    if d & MASK64 == 0:
        raise Trap(BREAK_DIVIDE)
    return (n & MASK64) // (d & MASK64)


EDGES = [0, 1, 2, 3, 7, 10, 1000000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x100000000, 0x100000001,
         0x7FFFFFFFFFFFFFFF, 0x8000000000000000, 0x8000000000000001, 0xFFFFFFFFFFFFFFFF,
         0xFFFFFFFFFFFFFFFE, 0xFFFFFFFF00000000, 0x00000001FFFFFFFF, 0x123456789ABCDEF0]


def xorshift64(seed=0x9E3779B97F4A7C15):
    x = seed
    while True:
        x ^= (x << 13) & MASK64
        x ^= x >> 7
        x ^= (x << 17) & MASK64
        yield x


def vectors(random_count=4000):
    """Every pair of edge values, then pseudo-random pairs with mixed operand widths."""
    out = [(a, b) for a in EDGES for b in EDGES]
    g = xorshift64()
    for i in range(random_count):
        a, b = next(g), next(g)
        shift_a, shift_b = (b >> 58) & 63, (a >> 58) & 63
        out.append((a >> (shift_a % 64), b >> (shift_b % 64)))
    # Typical call sites: the vector root (2 * estimate), the timers (/ 2, / 1000000).
    out += [(a, d) for a in EDGES for d in (2, 1000000, 16666 * 1000000)]
    # Exact power-of-two multiples on both sides of 2^32, where the routines differ,
    # and their neighbours.
    for i in range(400):
        d = next(g) >> (next(g) % 40)
        if not d:
            continue
        for j in range(1, 6):
            if d << j <= MASK64:
                out += [(d << j, d), ((d << j) - 1, d), ((d << j) + 1, d)]
    for i in range(3000):      # divisors below 2^32, the divu-based routine
        out.append((next(g), next(g) >> 32 >> (next(g) % 32)))
    return out


def outcome(fn, n, d):
    try:
        return fn(n, d)
    except Trap as t:
        return f"break {t.code}"


def digest(fn, pairs):
    """FNV-1a over every outcome, the same fold the C check computes."""
    h = 0xCBF29CE484222325
    for n, d in pairs:
        o = outcome(fn, n, d)
        v = 0xDEAD0007 if isinstance(o, str) else o
        for k in range(8):
            h ^= (v >> (8 * k)) & 0xFF
            h = (h * 0x100000001B3) & MASK64
    return h


def check_rom(rom):
    code = platform_identity.rom_words(rom, CODE_START, CODE_END - CODE_START)
    pairs = vectors()
    result = {}
    for name, entry, model in (("signed", SIGNED, model_signed), ("unsigned", UNSIGNED, model_unsigned)):
        mismatches, traps = [], 0
        for n, d in pairs:
            want = outcome(model, n, d)
            try:
                got = target_call(code, entry, n, d)
            except Trap as t:
                got = f"break {t.code}"
            traps += isinstance(got, str)
            if got != want:
                mismatches.append(dict(n=f"{n:016X}", d=f"{d:016X}", rom=str(got), model=str(want)))
        result[name] = dict(entry=f"{entry:08X}", inputs=len(pairs), agree=len(pairs) - len(mismatches),
                            traps=traps, mismatches=mismatches[:8])
    # Where the target differs from exact division, by the ROM itself.
    inexact = [p for p in pairs if outcome(exact_unsigned, *p) != outcome(model_unsigned, *p)]
    result["unsigned"]["inexact"] = len(inexact)
    result["unsigned"]["inexact_example"] = [f"{inexact[0][0]:016X}", f"{inexact[0][1]:016X}"] if inexact else None
    # The obvious host replacement, C's / on long long, disagrees here:
    result["c_operator_undefined"] = dict(int64_min_by_minus_one=f"{model_signed(1 << 63, MASK64):016X}",
                                          zero_divisor=outcome(model_signed, 5, 0))
    return result


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--rom", type=Path)
    args = ap.parse_args(argv)
    pairs = vectors()
    out = dict(inputs=len(pairs), digest_signed=f"{digest(model_signed, pairs):016X}",
               digest_unsigned=f"{digest(model_unsigned, pairs):016X}")
    if args.rom:
        out["rom"] = check_rom(args.rom.read_bytes())
    print(json.dumps(out, indent=1))
    bad = args.rom and any(out["rom"][k]["agree"] != out["rom"][k]["inputs"] for k in ("signed", "unsigned"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
