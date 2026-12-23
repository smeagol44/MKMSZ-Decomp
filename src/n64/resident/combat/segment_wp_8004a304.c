#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
extern int evaluate_power_tier(int);
extern int player_experience;
extern short floor_ice_active;
int can_launch_ice_blast(void)
{
    Controller *g;
    Actor *a;

    if ((int)player_actor->velocity_y <= 0xB4782) {
        g = g_player_controller;
        if (!g->rope_attached) {
            a = g->actor;
            if (!a->path_id && g->mana >= 0x20) {
                if (a->y < g->floor_y) {
                    if (g_current_controller->action != 0x1A && !controller_find_masked(0x700, 0xFFFF)
                        && !floor_ice_active && evaluate_power_tier(player_experience) >= 4)
                        return 0x8000;
                } else {
                    if (g_current_controller->action != 0x1A && !controller_find_masked(0x700, 0xFFFF)
                        && !floor_ice_active && evaluate_power_tier(player_experience) > 0)
                        return 0x8000;
                }
            }
        }
    }
    return 0x4000;
}
