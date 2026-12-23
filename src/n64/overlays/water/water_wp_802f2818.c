#include "actors.h"
extern int trigger_contains_actor(Actor *a, int *r);
int water_distance_volume(Actor *a, int *r) {
    int x = a->x >> 8;
    int y = a->y >> 8;
    int left, right, top, d, v;
    if (trigger_contains_actor(a, r))
        return 0x7F;
    left = r[0] - (r[3] >> 1);
    right = r[0] + (r[3] >> 1);
    top = r[1] - r[4];
    if ((x < left - 0x3F8 || x > right + 0x3F8) && (y < top - 0x3F8 || y > top))
        return 0;
    if (y > top)
        return 0;
    if ((x < left || x > right) && y > top - 0x3F8) {
        if (x < left)
            d = left - x;
        else
            d = x - right;
    } else if (y < top)
        d = top - y;
    else
        return 0;
    v = 0x7F - (d >> 3);
    if (v < 0)
        v = 0;
    return v;
}
