#include "action_calls.h"

void shinnok_hover_step(int *speed, int target, int count)
{
    Actor *a = g_current_controller->actor;
    int i, y;
    y = a->y;
    if (y < target - 0x600 || target + 0x600 < y) {
        for (i = 0; i < count; i++) {
            y = a->y;
            a->velocity_y = (target - y) << 3;
            controller_wait(1);
        }
    } else {
        for (i = 0; i < count; i++) {
            a->velocity_y = *speed;
            y = a->y;
            if (*speed < 0 && y < target - 0x400) *speed = -*speed;
            if (*speed > 0 && target + 0x400 < y) *speed = -*speed;
            controller_wait(1);
        }
    }
}
