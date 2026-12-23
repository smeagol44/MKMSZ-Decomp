#include "actors.h"
extern int decision_always_no_as_player(void);
extern void enemy_block(void);
extern void enemy_block_or_jump_on_landing_strike(void);
#include "restart.h"

void enemy_restart_block_or_jump(void)
{
    if ((u16)decision_always_no_as_player() == 0x8000)
        RESUME_WITH_TARGET(enemy_block)
    else
        RESUME_WITH_TARGET(enemy_block_or_jump_on_landing_strike)
}
