/* The game's 64-bit division support, which was written in assembly. These
 * are C equivalents for native execution, not matching source. The comparison
 * mode holds them to the original instructions like any recovered function.
 *
 * Two traits are kept because callers could see them. A divisor of 2^32 or
 * more goes through a shift-and-subtract loop that stops one doubling early
 * when the scaled divisor equals the dividend, so an exact power-of-two
 * multiple comes out short. The signed remainder is negated whenever the
 * signs differ, not when the dividend is negative. */
typedef unsigned int u32;
typedef unsigned long long u64;
typedef long long s64;

static inline u64 shift_divide(u64 a, u64 b, int remainder)
{
    u64 quotient = 0;
    u32 bit = 1;
    if (a < b) return remainder ? a : 0;
    if (a == b) return remainder ? 0 : 1;
    while (!(b >> 63)) {
        b <<= 1;
        if (b >= a) {
            b >>= 1;
            break;
        }
        bit <<= 1;
    }
    do {
        if (a >= b) {
            a -= b;
            quotient |= bit;
        }
        b >>= 1;
        bit >>= 1;
    } while (bit);
    return remainder ? a : quotient;
}

static inline u64 divide(u64 a, u64 b)
{
    return b >> 32 ? shift_divide(a, b, 0) : a / b;
}

static inline u64 modulo(u64 a, u64 b)
{
    return b >> 32 ? shift_divide(a, b, 1) : a % b;
}

u64 func_80098210(u64 a, u64 b)
{
    return divide(a, b);
}

u64 func_80098230(u64 a, u64 b)
{
    return modulo(a, b);
}

s64 func_800980A0(s64 a, s64 b)
{
    u64 x = a < 0 ? 0 - (u64)a : (u64)a, y = b < 0 ? 0 - (u64)b : (u64)b;
    u64 q = divide(x, y);
    return (s64)((a < 0) != (b < 0) ? 0 - q : q);
}

s64 func_80098150(s64 a, s64 b)
{
    u64 x = a < 0 ? 0 - (u64)a : (u64)a, y = b < 0 ? 0 - (u64)b : (u64)b;
    u64 r = modulo(x, y);
    return (s64)((a < 0) != (b < 0) ? 0 - r : r);
}
