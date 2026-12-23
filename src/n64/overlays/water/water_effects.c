/* Water: visual effects and particles. */
#include "action_calls.h"
#include "actors.h"

typedef struct {
    byte pad0[0x2C];
    int x, y;
    byte pad34[4];
    short flags;
    byte pad3A[0xE];
} Region;
extern Region *scene_objects;
extern int D_802F297C;
extern short D_802F2954[];
extern int trigger_contains_actor(Actor *a, int *r);

void water_update_state_objects(void)
{
    int prev = D_802F297C;
    short *list = D_802F2954;
    int j;

    for (;;) {
        if (D_802F297C != prev) {
            if (D_802F297C) {
                for (j = 0; list[j] >= 0; j++) scene_objects[list[j]].flags = 3;
            } else {
                for (j = 0; list[j] >= 0; j++) scene_objects[list[j]].flags = 14;
            }
            prev = D_802F297C;
        }
        controller_wait(2);
    }
}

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
