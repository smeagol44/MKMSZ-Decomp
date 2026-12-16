#include "actors.h"
extern int func_80074FBC(int n);
extern int field_8011200C;

int func_8004A684(void) {
    if (g_player_controller->field656 < 0xA6) return 0x4000;
    if (func_80074FBC(field_8011200C) < 9) return 0x4000;
    g_player_controller->field656 -= 0xA6;
    return 0x8000;
}
