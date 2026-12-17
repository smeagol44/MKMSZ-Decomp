#include "action_calls.h"
extern byte field_8009F988[];

void func_802F2348(void)
{
    func_8002B05C(g_current_controller->actor, (int)field_8009F988);
    player_actor->flags = (player_actor->flags | 0x4000) & ~0x10;
    g_current_controller->action = 0x50A;
    field_800BF308 = 1;
    player_actor->field4C = 0x400;
    if (player_actor->render & 0x10) {
        player_actor->render ^= 0x30;
        player_actor->field54 = -0xD2;
    }
    func_8002FE54(1, 8);
    animation_rate_init(4);
    for (;;) {
        animation_rate_advance();
        controller_wait(1);
    }
}
