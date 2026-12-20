#include "actors.h"

static __inline__ int rounded(int d, int *scale)
{
    int product;
    if (d < 0)
        d = -(u32)d;
    d = (u32)d * *scale;
    product = d;
    d >>= 12;
    if (d < 0)
        d -= (((int)-(u32)product & 0xFFF) >= 0x800);
    else
        d += ((product & 0xFFF) >= 0x800);
    return d;
}

int projected_y_in_range(int *base, int *scale, int x, int min, int max)
{
    int y = rounded((u32)base[0] - x, &scale[1]) + (u32)base[1];
    return (y >= min) & (y <= max);
}

int projected_x_in_range(int *base, int *scale, int y, int min, int max)
{
    int x = rounded((u32)base[1] - y, scale) + (u32)base[0];
    return (x >= min) & (x <= max);
}
