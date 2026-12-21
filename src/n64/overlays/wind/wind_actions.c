#include "action_calls.h"
extern void func_802F5290(u32, u32);

void func_802F3B20(u32 a, u32 b)
{
    u16 action = g_player_controller->action;
    if ((action == 0x1A) | (action == 0x20)) {
        actor_clear_motion(g_current_controller->actor);
        func_802F5290(a, b);
    }
}

extern void func_802F40B4(int, int);

void func_802F37B4(void)
{
    Actor *a = g_current_controller->actor;
    animation_select_stream(1, 4);
    a->phase = 0x30000;
    do {
        animation_advance((byte *)a);
        controller_wait(3);
    } while ((u32)a->y < 0xfff46900u);
    a->y = -0xb9700;
    actor_clear_motion(a);
    a->step = 0;
    g_current_controller->field6B2 = 0;
    animation_select_stream(1, 5);
    animation_play_phase(4);
}
void func_802F4128(int a, int b)
{
    Controller *saved = g_current_controller;
    g_current_controller = g_player_controller;
    animation_advance((byte *)g_player_controller->actor);
    g_current_controller = saved;
    func_802F40B4(a, b);
}
