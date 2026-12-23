/* Prison: moving parts of the stage. */
#include "action_calls.h"

typedef struct {
    byte pad0[0xC];
    int origin_x, origin_y, origin_z;
    byte pad18[0x14];
    int x, y, z;
    byte pad38[0xC];
    int frame_index;
} Region;
typedef struct {
    short index, arg;
} RegionPair;
extern Region *scene_objects;
extern RegionPair D_802F2400[];
extern void scene_advance_from_source(int, int);
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern int random_uniform(int);
extern short D_802F2448[];
extern int D_802F26E8[];
extern void D_802EEF04(void);

void prison_animate_following_objects(void)
{
    int i;
    int found;
    int d;

    scene_objects[334].x += 150;
    scene_objects[337].x += 150;
    found = 0;
    for (i = 0; D_802F2400[i].index != -1; i++) {
        scene_objects[D_802F2400[i].index].frame_index = 0;
        scene_objects[D_802F2400[i].index].origin_x = scene_objects[D_802F2400[i].index].x;
        scene_objects[D_802F2400[i].index].origin_y = scene_objects[D_802F2400[i].index].y;
        scene_objects[D_802F2400[i].index].origin_z = scene_objects[D_802F2400[i].index].z;
    }
    scene_objects[334].frame_index = 30;
    scene_objects[337].frame_index = 30;
    for (;;) {
        for (i = 0; D_802F2400[i].index != -1; i++) {
            if (D_802F2400[i].index == 330) {
                d = scene_objects[330].origin_x - (player_actor->x >> 8);
                if (!found) {
                    if (scene_objects[330].frame_index == 15 - (d >> 5) || scene_objects[330].frame_index == (d >> 5) + 42)
                        found = 1;
                } else if (ABS(d) >= 0x1A0) {
                    found = 0;
                } else {
                    scene_objects[330].frame_index = 15 - (d >> 5);
                    scene_objects[336].frame_index = 15 - (d >> 5);
                }
            }
            scene_advance_from_source(D_802F2400[i].index, D_802F2400[i].arg);
        }
        controller_wait(6);
    }
}

void prison_schedule_crushers(void)
{
    int i;

    u16 action;


    for (i = 0; i < 7; i++) {
        D_802F26E8[i] = 0;
        scene_objects[D_802F2448[i]].frame_index = 0;
        scene_objects[D_802F2448[i]].origin_x = scene_objects[D_802F2448[i]].x;
        scene_objects[D_802F2448[i]].origin_y = scene_objects[D_802F2448[i]].y;
        scene_objects[D_802F2448[i]].origin_z = scene_objects[D_802F2448[i]].z;
    }
    for (;;) {
        controller_wait(6);
        i = random_uniform(6) - 1;
        g_current_controller->args[6] = i;
        if (D_802F26E8[i]) continue;
        if (ABS(scene_objects[D_802F2448[i]].x - (player_actor->x >> 8)) < 1000) {
            action = g_player_controller->action;
            if ((action != 0x502) & (action != 0x509))
                controller_clone_alloc(0x15, D_802EEF04);
        }
    }
}
