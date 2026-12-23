#include "actors.h"

enum { VELOCITY_STEP = 0x1400, VELOCITY_LIMIT = 0xC800, UPDATE_TICKS = 2 };
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Earth 802EF3F0 passes its file 30 slot 6 actor in the inherited
 * +6E0 word. The parent stops this child when releasing the actor. */
void earth_oscillate_slot6_velocity(void)
{
    g_current_controller->actor->velocity_y = 0;
    g_current_controller->actor->acceleration_y = VELOCITY_STEP;
    for (;;) {
        g_current_controller->actor->velocity_y += g_current_controller->actor->acceleration_y;
        if (ABS((int)g_current_controller->actor->velocity_y) == VELOCITY_LIMIT)
            g_current_controller->actor->acceleration_y = -g_current_controller->actor->acceleration_y;
        controller_wait(UPDATE_TICKS);
    }
}
