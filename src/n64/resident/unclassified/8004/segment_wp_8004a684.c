#include "actors.h"
extern int evaluate_power_tier(int n);
extern int field_8011200C;

int special_can_spend_full_mana(void) {
    if (g_player_controller->field656 < 0xA6) return 0x4000;
    if (evaluate_power_tier(field_8011200C) < 9) return 0x4000;
    g_player_controller->field656 -= 0xA6;
    return 0x8000;
}
