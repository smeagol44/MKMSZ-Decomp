#include "actors.h"
extern Actor *D_802C19C8;
extern Controller *bridge_802F2228;
void bridge_boss_mirror(void)
{
    Actor *a = D_802C19C8;
    a->yaw ^= 0x800;
    a->render ^= 0x10;
    if (a->render & 0x10)
        player_actor->draw_priority = 0x3C;
    else
        player_actor->draw_priority = 0x32;
    bridge_802F2228->arg0 = -bridge_802F2228->arg0;
}
