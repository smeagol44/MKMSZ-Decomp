#include "actors.h"
#include "inventory.h"
extern u32 stage_awards;

int use_fortress_crystal_2(void)
{
    if (player_actor->y > -0x151A00) return KEEP_ITEM;
    if ((u32)(player_actor->x - 0x3B3800) > 0x19000) return KEEP_ITEM;
    stage_awards |= 0x10;
    return CONSUME_ITEM;
}
