#include "actors.h"
void controller_wait(int ticks);
extern Actor *player_actor;
void fire_boss_clamp_player(void)
{
    for (;;) {
        if (player_actor->x > 0x35900) player_actor->x = 0x35900;
        if (player_actor->x < -0x2CF00) player_actor->x = -0x2CF00;
        controller_wait(2);
    }
}
