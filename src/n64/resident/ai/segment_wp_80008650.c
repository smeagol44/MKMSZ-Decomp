#include "actors.h"

/* Consumers at 80008EC4, 80009420 and 80009528 all test the sign. */
int decision_store_player_velocity_y(void)
{
    return g_current_controller->arg0 = g_current_controller->opponent_actor->velocity_y;
}
