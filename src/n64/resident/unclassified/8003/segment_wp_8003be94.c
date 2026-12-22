#include "action_calls.h"
extern void transition_to_mapped_stage(void);
extern Controller *controller_find_masked(u16, u16);
void boss_wait_for_defeat(void)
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
            transition_to_mapped_stage();
            controller_exit_current();
        }
        controller_wait(2);
    }
}
