/* Wind: camera scenes and view limits. */
#include "action_calls.h"
#include "actors.h"

extern int view_scale;
extern int stage_min_y;
extern int random_uniform(unsigned int n);
extern void controller_exit_current(void);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_world_x(int x);
extern short wind_dust_alpha;
extern int backdrop_hidden;
extern int gameplay_hold;
extern int trigger_window_words[];

void wind_hold_view_near_point(void)
{
    int saved_scale, saved_flag, count, i, mid, v, r;
    Controller *c;

    saved_scale = view_scale;
    saved_flag = backdrop_hidden;
    count = g_current_controller->arg0;
    trigger_window_words[0] = 0;
    trigger_window_words[1] = 0x40;
    player_set_horizontal_velocity((byte *)player_actor, 0);
    do {
        if (wind_dust_alpha > 0) {
            if (!(i++ & 0xF) && wind_dust_alpha >= 25) {
                r = random_uniform(2);
                sfx_play_panned(r + 0x6F, 0, sfx_pan_at_world_x((u32)g_current_controller->arg1 >> 8));
            }
            wind_dust_alpha--;
        }
        c = g_current_controller;
        if (c->args[1])
            view_scale = 750;
        trigger_window_words[4] = 1;
        trigger_window_words[7] = 1;
        mid = ((u32)c->arg1 + player_actor->x) >> 1;
        trigger_window_words[3] = mid;
        trigger_window_words[2] = mid;
        v = c->args[0];
        backdrop_hidden = 0;
        gameplay_hold = 1;
        trigger_window_words[6] = v;
        trigger_window_words[5] = v;
        controller_wait(2);
    } while (count-- > 0);
    backdrop_hidden = saved_flag;
    trigger_window_words[4] = 0;
    trigger_window_words[7] = 0;
    gameplay_hold = 0;
    view_scale = saved_scale;
    controller_exit_current();
}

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
