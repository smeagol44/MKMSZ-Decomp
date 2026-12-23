#include "actors.h"
int trigger_test_x(int x, int *r)
{
    int h;
    x >>= 8;
    h = r[3] >> 1;
    if (r[0] + h < x) return 0; if (x < r[0] - h) return 0; return 1;
}
