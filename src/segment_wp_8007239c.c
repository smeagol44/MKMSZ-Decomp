#include "actors.h"
extern int stage_awards;

int func_8007239C(void)
{
    if (player_actor->y > -0x151A00) return 0;
    if ((u32)(player_actor->x - 0x9B800) > 0x19000) return 0;
    stage_awards |= 8;
    return 1;
}
