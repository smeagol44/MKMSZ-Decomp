#include "action_calls.h"
extern Actor *encounter_actor;
extern int prison_bridge_boss_active;
#define ABS(x) ((x) < 0 ? -(x) : (x))
void prison_bridge_boss_push_player_out(void)
{
    int dx;
    u16 action;
    while (prison_bridge_boss_active) {
        dx = encounter_actor->x - player_actor->x;
        if (ABS(dx) < 24000) {
            action = g_player_controller->action;
            if ((action != 0x210) & (action != 0x215) && action != 0x503) {
                if (dx > 0)
                    player_actor->x -= 24000 - dx;
                else
                    player_actor->x += 24000 + dx;
                player_actor->velocity_x = 0;
            }
        }
        controller_wait(2);
    }
    controller_exit_current();
}
