#include "wide_math.h"

/* The result takes the sign of the divisor. */
Signed64 s64_modulo(Signed64 left, Signed64 right)
{
    Signed64 result = left % right;
    if ((result < 0 && right > 0) || (result > 0 && right < 0))
        result += right;
    return result;
}
