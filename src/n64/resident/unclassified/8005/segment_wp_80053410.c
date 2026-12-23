#include "actors.h"
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void fighter_land_knockdown(void);

void reaction_knockdown(void)
{
    if ((g_current_controller->trait_flags & 0x200) && g_current_controller->combo_hits >= 4) {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 0x32666, -0xF0A3, 0xF0A3, 5, 0x1E);
    } else {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 0x32666, -0x5A3D7, 0x7851, 5, 0x1E);
    }
    fighter_land_knockdown();
}
