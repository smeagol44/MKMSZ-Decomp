#include "actors.h"

int decision_test_player_falling(void)
{
    if ((int)g_current_controller->opponent_actor->velocity_y > 0) return 0x8000;
    return 0x4000;
}
