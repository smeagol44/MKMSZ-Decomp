#include "actors.h"

int func_80008690(void)
{
    if ((int)g_current_controller->opponent_actor->velocity_y > 0) return 0x8000;
    return 0x4000;
}
