#include "actors.h"
extern void controller_wait(int ticks);
extern void actor_clear_motion(Actor *a);
extern void animation_rate_advance(void);
extern void fighter_loop_idle(void);

void func_802EECAC(void)
{
    actor_clear_motion(g_current_controller->actor);
    fighter_loop_idle();
    for (;;) {
        controller_wait(1);
        animation_rate_advance();
    }
}
