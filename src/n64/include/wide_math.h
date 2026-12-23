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

extern Unsigned64 u64_shift_right(Unsigned64 value, Unsigned64 count);
extern Unsigned64 u64_remainder(Unsigned64 left, Unsigned64 right);
extern Unsigned64 u64_divide(Unsigned64 left, Unsigned64 right);
extern Unsigned64 u64_shift_left(Unsigned64 value, Unsigned64 count);
extern Unsigned64 s64_remainder(Unsigned64 left, Signed64 right);
extern Signed64 s64_divide(Signed64 left, Signed64 right);
extern Unsigned64 u64_multiply(Unsigned64 left, Unsigned64 right);
extern void u64_divide_by_short(Unsigned64 *quotient, Unsigned64 *remainder,
                                Unsigned64 value, unsigned short divisor);
extern Signed64 s64_modulo(Signed64 left, Signed64 right);
extern Signed64 s64_shift_right(Signed64 value, Signed64 count);
extern LongDivision long_divide(long left, long right);
extern WideDivision wide_divide(Signed64 left, Signed64 right);

#endif
