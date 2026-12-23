#include "action_calls.h"
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern byte D_802C0C80;
extern Actor *D_802C19C8;

void bridge_boss_push_player_out(void)
{
    int d;
    while (D_802C0C80) {
        d = D_802C19C8->x - player_actor->x;
        if (ABS(d) < 0x5DC0 &&
            (g_player_controller->action != 0x210) & (g_player_controller->action != 0x503)) {
            if (d > 0) {
                player_actor->x -= 0x7D00;
                player_actor->x += d;
            } else {
                player_actor->x += 0x7D00;
                player_actor->x += d;
            }
            player_actor->velocity_x = 0;
        }
        controller_wait(2);
    }
    controller_exit_current();
}
