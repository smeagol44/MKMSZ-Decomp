#include "action_calls.h"
typedef struct {
    byte pad[0x38];
    int strike14;
} ActionView38;
extern ActionView38 *strike_lists_by_kind[];
extern int strike_query(int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern u16 strike_was_blocked;

/* Both Wind callers pass this pair. The action ignores it. */
void wind_boss_diving_kick(int *unused_velocity, int unused_target)
{
    Actor *a = g_current_controller->actor;
    int i;
    u16 r;
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 13);
    animation_advance((byte *)a);
    if (a->x < g_player_controller->actor->x)
        player_set_horizontal_velocity((byte *)a, 0x70000);
    else
        player_set_horizontal_velocity((byte *)a, -0x70000);
    i = 0;
    a->velocity_y = 0x3C000;
    do {
        controller_wait(1);
        r = strike_query(strike_lists_by_kind[a->kind]->strike14, 0);
        if (r == 0x8000) break;
    } while (++i < 14);
    if (r == 0x8000 && !strike_was_blocked) {
        a->velocity_x = (int)a->velocity_x >> 1;
        a->velocity_y = (int)a->velocity_y >> 1;
        controller_wait(2);
        a->velocity_x = (int)a->velocity_x >> 1;
        a->velocity_y = (int)a->velocity_y >> 1;
        controller_wait(2);
        actor_clear_motion(a);
        controller_wait(26);
    }
    actor_clear_motion(a);
    animation_select_stream(1, 3);
    animation_play_phase(3);
    g_current_controller->airborne_ticks = 0;
    a->velocity_y = -0xC0000;
    a->acceleration_y = 0x6000;
    for (i = 0; i < 8; i++) controller_wait(1);
    actor_clear_motion(a);
    g_current_controller->airborne_ticks = 1;
    animation_select_stream(1, 0);
}
