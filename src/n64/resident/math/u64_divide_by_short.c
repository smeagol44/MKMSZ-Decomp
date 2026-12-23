#include "wide_math.h"

void __ull_divremi(Unsigned64 *quotient, Unsigned64 *remainder,
                         Unsigned64 value, unsigned short divisor)
{
    *quotient = value / divisor;
    *remainder = value % divisor;
}
