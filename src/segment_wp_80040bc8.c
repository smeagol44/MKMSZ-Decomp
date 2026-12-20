#include "action_calls.h"
extern void func_80040A4C(void);
void func_80040BC8(void)
{
    int i;
    Controller *c;
    for (i = 0; i < 10; i++) {
        c = controller_clone_alloc(21, func_80040A4C);
        c->field680 = -1;
        c->actor = g_current_controller->actor;
        controller_wait(2);
        c = controller_clone_alloc(21, func_80040A4C);
        c->field680 = 1;
        c->actor = g_current_controller->actor;
        controller_wait(2);
    }
    controller_exit_current();
}
