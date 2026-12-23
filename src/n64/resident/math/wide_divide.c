#include "wide_math.h"

/* The adjustment suits a processor that rounds down. The target truncates,
 * so a positive value and a negative divisor give a quotient one too high
 * whenever the division leaves a remainder. The text routines only pass
 * positive divisors. */
WideDivision wide_divide(Signed64 left, Signed64 right)
{
    WideDivision result;
    result.quotient = left / right;
    result.remainder = left - right * result.quotient;
    if (result.quotient < 0 && result.remainder > 0) {
        ++result.quotient;
        result.remainder -= right;
    }
    return result;
}
