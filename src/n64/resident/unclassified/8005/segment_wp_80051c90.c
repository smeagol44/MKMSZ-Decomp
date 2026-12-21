#include "action_calls.h"
extern void func_80053028(int, int, int, int);
extern void func_800572C4(Actor *), func_80057478(Actor *);
extern byte *func_80031DDC(Controller *);
extern void func_80061FB0(void);
extern void func_80064B98(int, int, int, int, int);
extern void func_80051EB0(void);
extern void func_800533C8(void);
void func_80051C90(void)
{
    func_800572C4(g_current_controller->actor);
    func_80057478(g_current_controller->actor);
    g_current_controller->stream = func_80031DDC(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    func_80061FB0();
    gameplay_sfx_wrapper(20, 0, func_80064FA4());
    func_80064B98(2, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80053028(0, (int)func_800533C8, 2, 0);
    g_current_controller->actor->flags |= 0x800;
    g_current_controller->action = 0x507;
    func_80051EB0();
}
