/* Delta X: host replacement for the target's 64-bit division helpers.
 *
 * func_800980A0 (signed) and func_80098210 (unsigned) are runtime helpers of the
 * target build, identified by Delta IX. Recovered C calls them by these labels:
 * vector_root.c, io_8008B430.c and display_setup.c. They are not libgcc and not
 * exact division:
 *
 *   - a zero divisor executes break 7, the divide-by-zero trap;
 *   - INT64_MIN / -1 is INT64_MIN (the sign is folded into an unsigned divide),
 *     where the C operator on long long is undefined and traps on x86;
 *   - for divisors of 2^32 or more the routine aligns the divisor one step short
 *     when the dividend is exactly divisor * 2^j (j >= 1) and returns 2^j - 1.
 *
 * This file follows the two routines step by step with 32-bit operations, as the
 * target executes them, so a host build computes the same quotients. The C
 * operator would change three results the game can observe. tools/target_arith.py
 * states the contract, checks this file on every host ABI and, with --rom, runs the
 * original routines on the same inputs. Synthetic only: nothing in src/ includes it.
 */
#include "compat.h"

void (*compat_trap_handler)(int code);

static uint64_t trap(int code)
{
    if (compat_trap_handler) {
        compat_trap_handler(code);
        return 0;
    }
    __builtin_trap();
}

/* 80097ED8: divisor of 2^32 or more. Shift-and-subtract with a 32-bit quotient. */
static uint64_t udiv_wide(uint32_t nh, uint32_t nl, uint32_t dh, uint32_t dl)
{
    uint32_t q = 0, bit, b;
    if (!(dh < nh)) {
        if (nh != dh)
            return 0;
        if (!(dl < nl))
            return nl == dl ? 1 : 0;
    }
    bit = 1;
    while (!(dh & 0x80000000u)) {
        dh = (dh << 1) | (dl >> 31);            /* align the divisor */
        dl <<= 1;
        if (dh < nh || (nh == dh && dl < nl)) {
            bit <<= 1;
            continue;
        }
        dl = (dl >> 1) | (dh << 31);            /* one step too far: undo */
        dh >>= 1;
        break;
    }
    do {
        if (dh < nh || (nh == dh && !(nl < dl))) {
            b = nl < dl;                        /* subtract with borrow */
            nl -= dl;
            nh = nh - dh - b;
            q |= bit;
        }
        dl = (dl >> 1) | (dh << 31);
        dh >>= 1;
        bit >>= 1;
    } while (bit);
    return q;
}

/* 80097FD4: divisor below 2^32. divu on the high word, then approximations. */
static uint64_t udiv_narrow(uint32_t nh, uint32_t nl, uint32_t d)
{
    uint32_t qh, ql = 0, sh, sl, t, approx, c, ph, pl, b;
    uint64_t p;
    if (!d)
        return trap(7);
    qh = nh / d;
    nh = nh % d;
    while (nh) {
        sh = nh;
        sl = nl;
        t = d;
        do {
            sl = (sl >> 1) | (sh << 31);
            sh >>= 1;
            t >>= 1;
        } while (sh);
        t += 1;
        approx = sl / t;                        /* an underestimate of the next digit */
        ql += approx;
        c = ql < approx;
        qh += c;
        p = (uint64_t)approx * d;
        ph = (uint32_t)(p >> 32);
        pl = (uint32_t)p;
        b = nl < pl;
        nl -= pl;
        nh = nh - ph - b;
    }
    t = nl / d;
    ql += t;
    c = ql < t;
    return ((uint64_t)(qh + c) << 32) | ql;
}

static uint64_t udiv(uint64_t n, uint64_t d)
{
    uint32_t dh = (uint32_t)(d >> 32);
    return dh ? udiv_wide((uint32_t)(n >> 32), (uint32_t)n, dh, (uint32_t)d)
              : udiv_narrow((uint32_t)(n >> 32), (uint32_t)n, (uint32_t)d);
}

uint64_t func_80098210(uint64_t n, uint64_t d) { return udiv(n, d); }

int64_t func_800980A0(int64_t n, int64_t d)
{
    uint64_t un = (uint64_t)n, ud = (uint64_t)d, q;
    int negate = (n < 0) != (d < 0);
    if (n < 0)
        un = 0 - un;
    if (d < 0)
        ud = 0 - ud;
    q = udiv(un, ud);
    return (int64_t)(negate ? 0 - q : q);
}
