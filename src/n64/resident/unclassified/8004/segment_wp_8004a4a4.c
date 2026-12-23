#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
extern int special_any_opponent_frozen(void);
extern int evaluate_power_tier(int n);
extern short floor_ice_active;
extern int player_experience;

int special_can_ice_down(void) {
    if ((special_any_opponent_frozen() & 0xFFFF) == 0x8000) return 0x4000;
    if (controller_find_masked(0x700, 0xFFFF) || floor_ice_active || evaluate_power_tier(player_experience) < 3) return 0x4000;
    return 0x8000;
}
