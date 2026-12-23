#include "action_calls.h"
typedef struct {
    byte pad[0x38];
    int field38;
} ActionView38;
extern ActionView38 *field_800AF340[];
extern int func_8002BA04(int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern u16 field_802ECD88;

/* Both Wind callers pass this pair. The action ignores it. */
void wind_boss_diving_kick(int *unused_velocity, int unused_target)
{
    Actor *a = g_current_controller->actor;
    int i;
    u16 r;
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    animation_select_stream(1, 13);
    animation_advance((byte *)a);
    if (a->x < g_player_controller->actor->x)
        player_set_horizontal_velocity((byte *)a, 0x70000);
    else
        player_set_horizontal_velocity((byte *)a, -0x70000);
    i = 0;
    a->phase = 0x3C000;
    do {
        controller_wait(1);
        r = func_8002BA04(field_800AF340[a->field78]->field38, 0);
        if (r == 0x8000) break;
    } while (++i < 14);
    if (r == 0x8000 && !field_802ECD88) {
        a->field14 = (int)a->field14 >> 1;
        a->phase = (int)a->phase >> 1;
        controller_wait(2);
        a->field14 = (int)a->field14 >> 1;
        a->phase = (int)a->phase >> 1;
        controller_wait(2);
        actor_clear_motion(a);
        controller_wait(26);
    }
    actor_clear_motion(a);
    animation_select_stream(1, 3);
    animation_play_phase(3);
    g_current_controller->field6B2 = 0;
    a->phase = -0xC0000;
    a->step = 0x6000;
    for (i = 0; i < 8; i++) controller_wait(1);
    actor_clear_motion(a);
    g_current_controller->field6B2 = 1;
    animation_select_stream(1, 0);
}
