#include "actors.h"
#include "restart.h"
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void func_8004A0AC(void);
void func_80049FF4(void)
{
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, 0, 0x7851, 0xFFF, -1);
    RESUME(func_8004A0AC);
}
