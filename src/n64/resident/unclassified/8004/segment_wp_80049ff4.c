#include "actors.h"
#include "restart.h"
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void fighter_land_and_exit(void);
void special_fall_after_air_special(void)
{
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, 0, 0x7851, 0xFFF, -1);
    RESUME(fighter_land_and_exit);
}
