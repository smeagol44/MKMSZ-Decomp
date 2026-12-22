#include "action_calls.h"
#include "restart.h"
extern void func_80053028(int, int, int, int);
extern void func_80064B98(int, int, int, int, int);
extern void reaction_sweep_fall(void);

void func_8005178C(void)
{
    Actor *actor;

    func_80053028(0, 0, 1, 0);
    func_80064B98(0x13, 2, 0, (int) func_80064FA4(), (int) g_current_controller->field63C->field78);
    func_80064B00(9, 0, func_80064FA4(), g_current_controller->actor->field78);
    actor = g_current_controller->actor;
    actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : actor->y;
    RESUME(reaction_sweep_fall);
}
