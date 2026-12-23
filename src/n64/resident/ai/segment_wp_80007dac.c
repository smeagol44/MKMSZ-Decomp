#include "actors.h"
#include "restart.h"
extern int controller_opponent_side(Controller *);
extern void enemy_restart_jump_away(void), enemy_jump_toward_then_away(void);
void enemy_jump_by_player_side(void)
{
    if (controller_opponent_side(g_current_controller) == 0x8000) {
        RESUME_WITH_TARGET(enemy_jump_toward_then_away);
    } else {
        RESUME_WITH_TARGET(enemy_restart_jump_away);
    }
}
