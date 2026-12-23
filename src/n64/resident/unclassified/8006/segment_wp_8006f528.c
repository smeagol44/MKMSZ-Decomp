#include "actors.h"
extern Actor *field_802C1900;
extern Controller *field_800C11DC;
void prison_bridge_boss_mirror(void)
{
    Actor *a = field_802C1900;
    a->yaw ^= 0x800;
    a->render ^= 0x10;
    if (a->render & 0x10)
        player_actor->draw_priority = 0x3C;
    else
        player_actor->draw_priority = 0x32;
    field_800C11DC->arg0 = -field_800C11DC->arg0;
}
