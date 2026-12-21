#include "actors.h"
int func_80034C2C(int x, int *r)
{
    int h;
    x >>= 8;
    h = r[3] >> 1;
    if (r[0] + h < x) return 0; if (x < r[0] - h) return 0; return 1;
}
