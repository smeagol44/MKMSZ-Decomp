#include "action_calls.h"
extern int view_scale;
extern int stage_min_y;

void wind_track_boss_view_scale(void)
{
    Controller *c;
    int i;
    int scale;
    int target;

    controller_wait(0x1E);
    for (i = 0; i < 4; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (c)
            break;
    }
    scale = 0x200;
    for (;;) {
        target = c->actor->x - g_player_controller->actor->x;
        if (target < 0)
            target = g_player_controller->actor->x - c->actor->x;
        target = ((target - 0x16000) >> 8) + 0x208;
        if (c->health == 0) {
            target = 1000;
            stage_min_y = -0xC9900;
        }
        if (target < scale)
            scale -= 2;
        if (scale < target)
            scale += 2;
        if (scale < 0x230)
            scale = 0x230;
        if (scale > 1000)
            scale = 1000;
        view_scale = scale;
        controller_wait(1);
    }
}
