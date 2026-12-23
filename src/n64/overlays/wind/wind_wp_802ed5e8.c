#include "actors.h"
extern int random_uniform(unsigned int n);
extern void controller_exit_current(void);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_world_x(int x);
extern short field_8009F71C;
extern int field_8009FBF0;
extern int field_800EEC1C;
extern int field_80111E08[];
extern int view_scale;

void wind_hold_view_near_point(void)
{
    int saved_scale, saved_flag, count, i, mid, v, r;
    Controller *c;

    saved_scale = view_scale;
    saved_flag = field_8009FBF0;
    count = g_current_controller->arg0;
    field_80111E08[0] = 0;
    field_80111E08[1] = 0x40;
    player_set_horizontal_velocity((byte *)player_actor, 0);
    do {
        if (field_8009F71C > 0) {
            if (!(i++ & 0xF) && field_8009F71C >= 25) {
                r = random_uniform(2);
                sfx_play_panned(r + 0x6F, 0, sfx_pan_at_world_x((u32)g_current_controller->records >> 8));
            }
            field_8009F71C--;
        }
        c = g_current_controller;
        if (c->args[1])
            view_scale = 750;
        field_80111E08[4] = 1;
        field_80111E08[7] = 1;
        mid = ((u32)c->records + player_actor->x) >> 1;
        field_80111E08[3] = mid;
        field_80111E08[2] = mid;
        v = c->args[0];
        field_8009FBF0 = 0;
        field_800EEC1C = 1;
        field_80111E08[6] = v;
        field_80111E08[5] = v;
        controller_wait(2);
    } while (count-- > 0);
    field_8009FBF0 = saved_flag;
    field_80111E08[4] = 0;
    field_80111E08[7] = 0;
    field_800EEC1C = 0;
    view_scale = saved_scale;
    controller_exit_current();
}
