#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_wait(int ticks);
extern void stage_reload_with_fade(void);
extern short g_stage_selector;
extern short field_800C11F8;
extern int field_802E72C8;
extern short D_801AE4C0;

void fortress_wait_for_guards(void)
{
    while (!controller_find_masked(2, 0xFFFF) && !controller_find_masked(3, 0xFFFF))
        controller_wait(2);
    while (controller_find_masked(2, 0xFFFF) || controller_find_masked(3, 0xFFFF))
        controller_wait(2);
    if (g_stage_selector == 8) {
        g_current_controller->arg0 = 0;
        field_802E72C8 = 0;
        g_stage_selector = 9;
        field_800C11F8 = 1;
        D_801AE4C0 = g_player_controller->field654;
        stage_reload_with_fade();
    }
}
