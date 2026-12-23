#ifndef MKMSZ_WIDE_MATH_H
#define MKMSZ_WIDE_MATH_H

/* 64-bit values travel in register pairs, high word first. The C
 * operators expand to the compiler's own sequences or to its division
 * support routines at 80098150-80098270. */
typedef unsigned long long Unsigned64;
typedef long long Signed64;

typedef struct {
    long quotient, remainder;
} LongDivision;
typedef struct {
    Signed64 quotient, remainder;
} WideDivision;

extern Unsigned64 __ull_rshift(Unsigned64 value, Unsigned64 count);
extern Unsigned64 __ull_rem(Unsigned64 left, Unsigned64 right);
extern Unsigned64 __ull_div(Unsigned64 left, Unsigned64 right);
extern Unsigned64 __ll_lshift(Unsigned64 value, Unsigned64 count);
extern Unsigned64 __ll_rem(Unsigned64 left, Signed64 right);
extern Signed64 __ll_div(Signed64 left, Signed64 right);
extern Unsigned64 __ll_mul(Unsigned64 left, Unsigned64 right);
extern void __ull_divremi(Unsigned64 *quotient, Unsigned64 *remainder,
                                Unsigned64 value, unsigned short divisor);
extern Signed64 __ll_mod(Signed64 left, Signed64 right);
extern Signed64 __ll_rshift(Signed64 value, Signed64 count);
extern LongDivision libc_ldiv(long left, long right);
extern WideDivision libc_lldiv(Signed64 left, Signed64 right);

#endif
