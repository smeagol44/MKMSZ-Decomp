#include "action_calls.h"
#include "restart.h"
extern void enemy_band_far(void);
extern void enemy_band_mid(void);
extern void enemy_band_near(void);
extern void enemy_band_close(void);
extern void enemy_turn_to_player(void);

#define DISTANCE(a, b) ((a) - (b) < 0 ? (b) - (a) : (a) - (b))

void enemy_select_band(void)
{
    int y;

    g_current_controller->saved_entry = enemy_select_band;
    if (g_player_controller->trait_flags & 0x1000) enemy_idle_random();
    if (!g_player_controller->health) enemy_idle_random();
    if ((g_current_controller->trait_flags & 0x400) &&
        g_current_controller->floor_index != g_player_controller->floor_index) {
        enemy_idle_random();
    }
    y = g_current_controller->actor->y;
    if (DISTANCE(y, g_player_controller->actor->y) > 0x6E00) enemy_idle_random();
    enemy_turn_to_player();
    g_current_controller->args[1] =
        DISTANCE((g_current_controller->actor->x >> 8), (g_player_controller->actor->x >> 8));
    if (g_current_controller->args[1] < 120U) { RESUME_WITH_TARGET(enemy_band_close); }
    if (g_current_controller->args[1] < 140U) { RESUME_WITH_TARGET(enemy_band_near); }
    if (g_current_controller->args[1] < 300U) { RESUME_WITH_TARGET(enemy_band_mid); }
    RESUME_WITH_TARGET(enemy_band_far);
}
