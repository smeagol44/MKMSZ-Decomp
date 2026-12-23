#include "action_calls.h"
extern int controller_opponent_side(Controller *);
extern void special_ice_shower(void);

void special_ice_shower_near(void)
{
    if (controller_opponent_side(g_current_controller) == 0x4000)
        g_current_controller->args[7] = 0x56;
    else
        g_current_controller->args[7] = -0x56;
    special_ice_shower();
}
