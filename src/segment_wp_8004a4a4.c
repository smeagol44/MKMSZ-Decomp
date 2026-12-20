#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
extern int func_8004A744(void);
extern int evaluate_power_tier(int n);
extern short field_802E7DE8;
extern int field_8011200C;

int func_8004A4A4(void) {
    if ((func_8004A744() & 0xFFFF) == 0x8000) return 0x4000;
    if (controller_find_masked(0x700, 0xFFFF) || field_802E7DE8 || evaluate_power_tier(field_8011200C) < 3) return 0x4000;
    return 0x8000;
}
