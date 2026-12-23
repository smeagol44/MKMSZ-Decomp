#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
extern int evaluate_power_tier(int);
extern int player_experience;
extern short floor_ice_active;
int special_can_ice_up(void)
{
    if (g_current_controller->action == 0x1A || controller_find_masked(0x700, 0xFFFF)
        || floor_ice_active || evaluate_power_tier(player_experience) < 3)
        return 0x4000;
    return 0x8000;
}
