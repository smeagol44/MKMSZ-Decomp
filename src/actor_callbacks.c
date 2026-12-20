#include "action_calls.h"
extern void func_80033880(u16, u16, u16, u16);
extern void func_8005AA28(void), func_80031C10(void), func_800320A4(void);
extern void func_80055F08(void), func_80028D10(void), func_80028D54(void);
extern u32 field_800C11D8;

void func_80028DA8(void)
{
    if (g_current_controller != g_player_controller) func_80028D10();
    else func_80028D54();
}

void func_8002E944(void)
{
    func_8005AA28();
    func_800328FC(g_current_controller->actor);
}

void func_8002FBD4(void)
{
    func_80032880(g_current_controller->actor);
    g_current_controller->field6C2 = 1;
    func_80033880(1, 0x104, 14, 1);
}

void actor_stop_and_wait(Actor *actor, u16 ticks)
{
    actor_clear_motion(actor);
    controller_wait(ticks);
}

void func_8003CEE4(void)
{
    field_800C11D8 ^= 1;
    func_800328FC(g_current_controller->actor);
}

void func_8003CF24(void)
{
    func_80031C10();
    func_800328FC(g_current_controller->actor);
}

void func_8003CF58(void)
{
    func_80031C10();
    func_800328FC(g_current_controller->actor);
}

void func_8004A0AC(void)
{
    func_800320A4();
    func_800328FC(g_current_controller->actor);
}

void func_8004B558(void) { func_800328FC(g_current_controller->actor); }

void func_80055ED4(void)
{
    func_80055F08();
    func_800328FC(g_current_controller->actor);
}
