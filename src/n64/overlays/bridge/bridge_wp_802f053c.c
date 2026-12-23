#include "actors.h"
extern Actor *bridge_boss_actor;
extern Controller *bridge_boss;
void bridge_boss_mirror(void)
{
    Actor *a = bridge_boss_actor;
    a->yaw ^= 0x800;
    a->render ^= 0x10;
    if (a->render & 0x10)
        player_actor->draw_priority = 0x3C;
    else
        player_actor->draw_priority = 0x32;
    bridge_boss->arg0 = -bridge_boss->arg0;
}
