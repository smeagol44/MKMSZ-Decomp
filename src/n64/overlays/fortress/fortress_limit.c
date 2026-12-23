#include "action_calls.h"

extern byte *player_package;
extern void player_set_horizontal_velocity(byte *, u32);

#define LIMIT 0x55730
#define X player_actor->x

void fortress_back_player_to_limit(void)
{
    short i;
    int offset;

    while (g_player_controller->action != 0x303)
        controller_wait(2);
    offset = *(int *)(player_package + 8);
    g_player_controller->animation_period = 3;
    g_player_controller->timer = 1;
    g_player_controller->stream = player_package + offset;
    if (player_actor->render & 0x10)
        player_set_horizontal_velocity((byte *)player_actor, 0x2ECC0);
    else
        player_set_horizontal_velocity((byte *)player_actor, -0x2ECC0);
    for (i = 0; i < 35; ++i) {
        if (X >= 0) {
            if (X < LIMIT)
                goto wait;
            break;
        }
        if ((int)(0U - X) >= LIMIT)
            break;
    wait:
        controller_wait(2);
    }
    if (X < -LIMIT)
        X = -LIMIT;
    if (X > LIMIT)
        X = LIMIT;
    offset = (int)player_package;
    offset = *(int *)offset;
    g_player_controller->animation_period = 3;
    g_player_controller->timer = 1;
    g_player_controller->stream = player_package + offset;
    player_set_horizontal_velocity((byte *)player_actor, 0);
    controller_exit_current();
}
