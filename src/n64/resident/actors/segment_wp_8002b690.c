#include "actors.h"
#include "motion_status.h"

int controller_motion_status(void *unused)
{
    if (g_current_controller->airborne_ticks)
        return MOTION_STATUS_ACTIVE;
    return MOTION_STATUS_CLEAR;
}
