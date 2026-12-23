#include "actors.h"
extern void controller_wait(int ticks);

void wind_boss_hover(int *vel, int target, int count)
{
    Actor *actor = g_current_controller->actor;
    int i;
    int y;

    y = actor->y;
    if (y < target - 0x1200 || y > target + 0x1200) {
        for (i = 0; i < count; i++) {
            y = actor->y;
            actor->velocity_y = (target - y) << 3;
            controller_wait(1);
        }
    } else {
        for (i = 0; i < count; i++) {
            actor->velocity_y = *vel;
            y = actor->y;
            if (*vel < 0 && y < target - 0x1000) {
                *vel = -*vel;
            }
            if (*vel > 0 && y > target + 0x1000) {
                *vel = -*vel;
            }
            controller_wait(1);
        }
    }
}
