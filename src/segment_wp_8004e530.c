#include "action_calls.h"
extern void func_80053028(int, int, int, int);
extern byte *func_80031DDC(Controller *);
extern void func_80061FB0(void);
extern void func_80064B98(int, int, int, int, int);
extern void func_80032734(Controller *, Actor *, int);
int abs(int);
#define ABS(x) ((x) < 0 ? -(x) : (x))
void func_8004E530(void)
{
    Actor *a = g_current_controller->actor;
    g_current_controller->stream = func_80031DDC(g_current_controller);
    g_current_controller->args[6] = a->x;
    g_current_controller->args[7] = a->y;
    g_current_controller->arg0 = a->z;
    func_80061FB0();
    gameplay_sfx_wrapper(20, 0, func_80064FA4());
    func_80064B98(2, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80053028(0, (int)func_800533C8, 2, 0);
    func_80032734(g_current_controller, a, 0x4F333);
    animation_select_stream(0, 28);
    animation_advance((byte *)a);
    controller_wait(2);
    animation_advance((byte *)a);
    controller_wait(6);
    g_current_controller->args[6] = 10;
    do {
        controller_wait(1);
        { int v = a->field14; func_80032734(g_current_controller, a, abs(v) - (ABS(v) >> 6)); }
    } while (--g_current_controller->args[6]);
    actor_clear_motion(a);
    func_800328FC(a);
}
