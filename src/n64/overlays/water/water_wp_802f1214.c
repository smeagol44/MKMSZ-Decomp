#include "action_calls.h"
typedef struct {
    byte pad0[0x2C];
    int x, y;
    byte pad34[4];
    short field38;
    byte pad3A[0xE];
} Region;
extern Region *scene_objects;
extern int D_802F297C;
extern short D_802F2954[];

void water_update_state_objects(void)
{
    int prev = D_802F297C;
    short *list = D_802F2954;
    int j;

    for (;;) {
        if (D_802F297C != prev) {
            if (D_802F297C) {
                for (j = 0; list[j] >= 0; j++) scene_objects[list[j]].field38 = 3;
            } else {
                for (j = 0; list[j] >= 0; j++) scene_objects[list[j]].field38 = 14;
            }
            prev = D_802F297C;
        }
        controller_wait(2);
    }
}
