#include "actors.h"
extern Actor *encounter_actor;
extern Controller *prison_bridge_boss;
void prison_bridge_boss_mirror(void)
{
    Actor *a = encounter_actor;
    a->yaw ^= 0x800;
    a->render ^= 0x10;
    if (a->render & 0x10)
        player_actor->draw_priority = 0x3C;
    else
        player_actor->draw_priority = 0x32;
    prison_bridge_boss->arg0 = -prison_bridge_boss->arg0;
}
