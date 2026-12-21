#include "actors.h"
extern void controller_wait(int ticks);
extern void actor_clear_motion(Actor *a);
extern void animation_rate_advance(void);
extern void func_8002FF50(void);

void func_802EECAC(void)
{
    actor_clear_motion(g_current_controller->actor);
    func_8002FF50();
    for (;;) {
        controller_wait(1);
        animation_rate_advance();
    }
}
