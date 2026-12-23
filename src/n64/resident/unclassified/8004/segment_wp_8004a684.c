#include "actors.h"
extern int evaluate_power_tier(int n);
extern int player_experience;

int special_can_spend_full_mana(void) {
    if (g_player_controller->mana < 0xA6) return 0x4000;
    if (evaluate_power_tier(player_experience) < 9) return 0x4000;
    g_player_controller->mana -= 0xA6;
    return 0x8000;
}
