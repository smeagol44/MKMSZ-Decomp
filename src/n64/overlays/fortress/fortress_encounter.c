#include "actors.h"

extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_wait(int ticks);
extern void stage_reload_with_fade(void);
extern short g_stage_selector;
extern short stage_reload_pending;
extern int stage_setup_count;
extern short saved_player_health;

void fortress_wait_for_guards(void)
{
    while (!controller_find_masked(2, 0xFFFF) && !controller_find_masked(3, 0xFFFF))
        controller_wait(2);
    while (controller_find_masked(2, 0xFFFF) || controller_find_masked(3, 0xFFFF))
        controller_wait(2);
    if (g_stage_selector == 8) {
        g_current_controller->arg0 = 0;
        stage_setup_count = 0;
        g_stage_selector = 9;
        stage_reload_pending = 1;
        saved_player_health = g_player_controller->health;
        stage_reload_with_fade();
    }
}
