#include "actors.h"
extern int decision_always_no_b(void);
extern void enemy_block_low(void);
extern void enemy_restart_jump_away(void);
#include "restart.h"

void enemy_restart_jump_away_always(void)
{
    if ((u16)decision_always_no_b() == 0x8000)
        RESUME_WITH_TARGET(enemy_block_low)
    else
        RESUME_WITH_TARGET(enemy_restart_jump_away)
}
