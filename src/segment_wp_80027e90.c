#include "actors.h"

/* Counterpart of 80027E60. Keep the low word before the signed shift. */
int project_x_from_y(int *base, int *scale, int y)
{
    int product;
    y = (u32)y - base[1];
    product = (u32)y * scale[0];
    y = product >> 12;
    return (u32)y + base[0];
}
