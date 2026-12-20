#include "action_calls.h"
extern void func_80053028(int, int, int, int), func_80032734(Controller *, Actor *, int),
    animation_play_primary(u16, short), func_80052D30(void), func_80061FB0(void);
extern int func_80031DDC(Controller *);
extern void func_800328FC(Actor *);
void func_800592D8(void)
{
    Actor *actor = g_current_controller->actor;
    func_80053028(0, 0, 0, (int)func_80052D30);
    g_current_controller->stream = (byte *)func_80031DDC(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    func_80061FB0();
    func_80032734(g_current_controller, actor, 0x1CCCC);
    animation_play_primary(4, 0x1C);
    func_800328FC(actor);
}
