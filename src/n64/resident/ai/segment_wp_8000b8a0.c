#include "actors.h"
extern Controller *controller_clone_alloc(int type, Process entry);
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void gameplay_sfx_wrapper(int, int, int);
extern void sfx_stop_descriptor(int);
extern signed char sfx_pan_from_view(void);
extern void camera_track_opponent(void);
extern void shinnok_proximity_effect_begin(void);

void enemy_start_kind_cameras(void)
{
    Controller *c;
    int i;
    u16 t;
    if (g_current_controller->actor->kind == 12) {
        sfx_stop_descriptor(0x14A);
        gameplay_sfx_wrapper(0x14A, 0, sfx_pan_from_view());
        c = controller_clone_alloc(0x51, camera_track_opponent);
        c->field680 = 600;
        *(int *)&c->field684 = 750;
    }
    if (g_current_controller->actor->kind == 0x1D) {
        for (i = 0; i < 2; i++) {
            u16 type = i + 2;
            if (!controller_find_masked(type, 0xFFFF) && g_current_controller->type != i + 2) {
                controller_clone_alloc(type, shinnok_proximity_effect_begin)->field694 = (u32)g_current_controller;
                break;
            }
        }
    }
    t = g_current_controller->actor->kind;
    if (t == 11 || t == 27 || t == 29) {
        c = controller_clone_alloc(0x51, camera_track_opponent);
        c->field680 = 0x200;
        *(int *)&c->field684 = 800;
    }
    t = g_current_controller->actor->kind;
    if (t == 13 || t == 28 || t == 19) {
        c = controller_clone_alloc(0x51, camera_track_opponent);
        c->field680 = 0x200;
        *(int *)&c->field684 = 600;
    }
}
