#include "actors.h"
extern int stage_awards;

int func_80072400(void)
{
    if (player_actor->y > -0x151A00) return 0;
    if ((u32)(player_actor->x - 0x3B3800) > 0x19000) return 0;
    stage_awards |= 0x10;
    return 1;
}
