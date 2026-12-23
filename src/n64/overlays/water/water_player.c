#include "action_calls.h"

extern byte input_map_empty[];

void water_player_drown(void)
{
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    player_actor->flags = (player_actor->flags | 0x4000) & ~0x10;
    g_current_controller->action = 0x50A;
    special_lock = 1;
    player_actor->roll = 0x400;
    if (player_actor->render & 0x10) {
        player_actor->render ^= 0x30;
        player_actor->draw_offset_y = -0xD2;
    }
    animation_select_stream(1, 8);
    animation_rate_init(4);
    for (;;) {
        animation_rate_advance();
        controller_wait(1);
    }
}
