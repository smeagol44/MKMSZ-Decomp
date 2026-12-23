#include "action_calls.h"
extern void wind_boss_push_answer(u32, u32);

void wind_boss_answer_ice(u32 a, u32 b)
{
    u16 action = g_player_controller->action;
    if ((action == 0x1A) | (action == 0x20)) {
        actor_clear_motion(g_current_controller->actor);
        wind_boss_push_answer(a, b);
    }
}

extern void wind_boss_place_held_player(int, int);

void wind_boss_descend(void)
{
    Actor *a = g_current_controller->actor;
    animation_select_stream(1, 4);
    a->velocity_y = 0x30000;
    do {
        animation_advance((byte *)a);
        controller_wait(3);
    } while ((u32)a->y < 0xfff46900u);
    a->y = -0xb9700;
    actor_clear_motion(a);
    a->acceleration_y = 0;
    g_current_controller->airborne_ticks = 0;
    animation_select_stream(1, 5);
    animation_play_phase(4);
}
void wind_boss_advance_held_player(int a, int b)
{
    Controller *saved = g_current_controller;
    g_current_controller = g_player_controller;
    animation_advance((byte *)g_player_controller->actor);
    g_current_controller = saved;
    wind_boss_place_held_player(a, b);
}
