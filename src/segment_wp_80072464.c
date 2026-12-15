#include "actors.h"
extern int stage_awards;

int func_80072464(void)
{
    if (player_actor->y > -0x151A00) return 0;
    if ((u32)(player_actor->x - 0x233400) > 0x19000) return 0;
    if (((stage_awards >> 3) & 7) != 3) return 0;
    stage_awards |= 0x20;
    return 1;
}
