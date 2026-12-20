#include "actors.h"
extern int evaluate_power_tier(int n);
extern int field_8011200C;

int func_8005A9AC(void) {
    if (g_player_controller->field656 < 0x80 || evaluate_power_tier(field_8011200C) < 8) return 0x4000;
    return 0x8000;
}
