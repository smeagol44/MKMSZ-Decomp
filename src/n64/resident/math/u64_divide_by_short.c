#include "wide_math.h"

void u64_divide_by_short(Unsigned64 *quotient, Unsigned64 *remainder,
                         Unsigned64 value, unsigned short divisor)
{
    *quotient = value / divisor;
    *remainder = value % divisor;
}
