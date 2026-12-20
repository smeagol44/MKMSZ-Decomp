#include "actors.h"

int project_y_from_x(int *base, int *scale, int x)
{
    int p;
    x = (u32)x - base[0];
    p = (u32)x * scale[1];
    x = p >> 12;
    return (u32)x + base[1];
}
