#include "actors.h"
extern short field_802E8294[];
extern short field_802E7E04[];
extern short field_800C11D0[];
extern short field_800C1240[];
extern short field_800C11EE[];
void combo_clear_presses(void)
{
    g_current_controller->arg0 = player_actor != g_current_controller->actor;
    field_802E8294[g_current_controller->arg0] = 0;
    field_802E7E04[g_current_controller->arg0] = 0;
    field_800C11D0[g_current_controller->arg0] = 0;
    field_800C1240[g_current_controller->arg0] = 0;
    field_800C11EE[g_current_controller->arg0] = 0;
}
