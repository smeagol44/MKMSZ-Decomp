#include "wide_math.h"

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
