#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
extern int evaluate_power_tier(int);
extern int field_8011200C;
extern short field_802E7DE8;
int special_can_ice_up(void)
{
    if (g_current_controller->action == 0x1A || controller_find_masked(0x700, 0xFFFF)
        || field_802E7DE8 || evaluate_power_tier(field_8011200C) < 3)
        return 0x4000;
    return 0x8000;
}
