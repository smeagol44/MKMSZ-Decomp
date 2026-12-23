#include "actors.h"
extern int decision_store_player_velocity_y(void);

int decision_test_player_landing_106(void)
{
    if (decision_store_player_velocity_y() < 0) return 0x4000;
    if (g_current_controller->opponent->floor_y - (short)(g_current_controller->opponent_actor->y >> 16) >= 0x6A) return 0x4000;
    return 0x8000;
}
