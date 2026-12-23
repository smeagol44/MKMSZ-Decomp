#include "wide_math.h"

LongDivision long_divide(long left, long right)
{
    LongDivision result;
    result.quotient = left / right;
    result.remainder = left - right * result.quotient;
    if (result.quotient < 0 && result.remainder > 0) {
        ++result.quotient;
        result.remainder -= right;
    }
    return result;
}
