#include "action_calls.h"
extern void player_run_standing_kick(u16, u16, u16, u16);
extern void throw_run_by_kind(void), func_80031C10(void), fighter_land_vertical_jump(void);
extern void func_80055F08(void), func_80028D10(void), func_80028D54(void);
extern u32 field_800C11D8;

void func_80028DA8(void)
{
    if (g_current_controller != g_player_controller) func_80028D10();
    else func_80028D54();
}

void throw_action_process(void)
{
    throw_run_by_kind();
    action_exit(g_current_controller->actor);
}

void func_8002FBD4(void)
{
    action_begin(g_current_controller->actor);
    g_current_controller->field6C2 = 1;
    player_run_standing_kick(1, 0x104, 14, 1);
}

void actor_stop_and_wait(Actor *actor, u16 ticks)
{
    actor_clear_motion(actor);
    controller_wait(ticks);
}

void func_8003CEE4(void)
{
    field_800C11D8 ^= 1;
    action_exit(g_current_controller->actor);
}

void func_8003CF24(void)
{
    func_80031C10();
    action_exit(g_current_controller->actor);
}

void func_8003CF58(void)
{
    func_80031C10();
    action_exit(g_current_controller->actor);
}

void fighter_land_and_exit(void)
{
    fighter_land_vertical_jump();
    action_exit(g_current_controller->actor);
}

void func_8004B558(void) { action_exit(g_current_controller->actor); }

void func_80055ED4(void)
{
    func_80055F08();
    action_exit(g_current_controller->actor);
}
