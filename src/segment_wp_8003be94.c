#include "action_calls.h"
extern void func_80035FC0(void);
extern Controller *controller_find_masked(u16, u16);
void func_8003BE94(void)
{
    Controller *c;
    controller_wait(60);
    while (!(c = controller_find_masked(2, 0xFFFF)))
        controller_wait(2);
    for (;;) {
        if (!c->field654) {
            controller_wait(120);
            controller_wait(120);
            controller_wait(120);
            controller_wait(120);
            controller_wait(120);
            g_current_controller->arg0 = 1;
            controller_wait(300);
            func_80035FC0();
            controller_exit_current();
        }
        controller_wait(2);
    }
}
