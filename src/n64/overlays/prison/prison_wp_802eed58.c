#include "action_calls.h"
typedef struct {
    byte pad0[0xC];
    int origin_x, origin_y, origin_z;
    byte pad18[0x14];
    int x, y, z;
    byte pad38[0xC];
    int frame_index;
} Region;
extern Region *scene_objects;
extern int random_uniform(int);
extern short D_802F2448[];
extern int D_802F26E8[];
extern void D_802EEF04(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))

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
