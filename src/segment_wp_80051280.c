#include "action_calls.h"
extern void func_80053028(int, int, int, int);
extern void func_80064B98(int, int, int, int, int);
extern void player_set_horizontal_velocity(byte *, u32);
extern void animation_play_primary(u16, short);
extern void func_800572C4(Actor *);
extern int stage_id;
void func_80051280(void)
{
    if (stage_id == 8)
        func_80064B00(16, 0, func_80064FA4(), g_current_controller->actor->field78);
    else
        func_80064B98(4, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80053028(0, (int)func_800533C8, 0, 0);
    controller_wait(8);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->arg0 = 0x56666;
    else
        g_current_controller->arg0 = -0x56666;
    func_800572C4(g_current_controller->actor);
    player_set_horizontal_velocity((byte *)g_current_controller->actor, g_current_controller->arg0);
    animation_play_primary(6, 0x20);
    func_800328FC(g_current_controller->actor);
}
