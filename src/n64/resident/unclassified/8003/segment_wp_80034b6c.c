#include "actors.h"
int trigger_contains_actor(Actor *a, int *box)
{
    int x = a->x >> 8;
    int y = a->y >> 8;
    int hw = box[3] >> 1;
    if (x < box[0] - hw) return 0;
    if (box[0] + hw < x) return 0;
    if (box[1] < y) return 0;
    if (y < box[1] - box[4]) return 0;
    return 1;
}
