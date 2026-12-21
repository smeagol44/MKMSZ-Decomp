#include "actors.h"
void controller_wait(int ticks);
extern Actor *player_actor;
void func_800653B0(void)
{
    for (;;) {
        if (player_actor->x > 0x35900) player_actor->x = 0x35900;
        if (player_actor->x < -0x2CF00) player_actor->x = -0x2CF00;
        controller_wait(2);
    }
}
