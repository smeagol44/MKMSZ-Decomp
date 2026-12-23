#include "action_calls.h"
typedef struct {
    byte pad0[0xC];
    int fieldC, field10, field14;
    byte pad18[0x14];
    int x, y, field34;
    byte pad38[0xC];
    int field44;
} Region;
typedef struct {
    short index, arg;
} RegionPair;
extern Region *scene_objects;
extern RegionPair D_802F2400[];
extern void scene_advance_from_source(int, int);
#define ABS(x) ((x) < 0 ? -(x) : (x))

void prison_animate_following_objects(void)
{
    int i;
    int found;
    int d;

    scene_objects[334].x += 150;
    scene_objects[337].x += 150;
    found = 0;
    for (i = 0; D_802F2400[i].index != -1; i++) {
        scene_objects[D_802F2400[i].index].field44 = 0;
        scene_objects[D_802F2400[i].index].fieldC = scene_objects[D_802F2400[i].index].x;
        scene_objects[D_802F2400[i].index].field10 = scene_objects[D_802F2400[i].index].y;
        scene_objects[D_802F2400[i].index].field14 = scene_objects[D_802F2400[i].index].field34;
    }
    scene_objects[334].field44 = 30;
    scene_objects[337].field44 = 30;
    for (;;) {
        for (i = 0; D_802F2400[i].index != -1; i++) {
            if (D_802F2400[i].index == 330) {
                d = scene_objects[330].fieldC - (player_actor->x >> 8);
                if (!found) {
                    if (scene_objects[330].field44 == 15 - (d >> 5) || scene_objects[330].field44 == (d >> 5) + 42)
                        found = 1;
                } else if (ABS(d) >= 0x1A0) {
                    found = 0;
                } else {
                    scene_objects[330].field44 = 15 - (d >> 5);
                    scene_objects[336].field44 = 15 - (d >> 5);
                }
            }
            scene_advance_from_source(D_802F2400[i].index, D_802F2400[i].arg);
        }
        controller_wait(6);
    }
}
