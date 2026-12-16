#include "actors.h"
extern byte field_801AE581;
extern byte field_801AE589;
extern int func_802EE0A0(void);
extern void temple_802EE1BC(void);
void func_802EDFBC(void) {
    u16 action;
    field_801AE589 = 0;
    field_801AE581 = 0;
    for (;;) {
        if (player_actor->x > 0x4DF97) {
            action = g_player_controller->action;
            if ((action != 0x308) & (action != 0x30A)) {
                if (action != 0x200 && action != 0x201)
                    goto wait;
            }
            if ((int)player_actor->field14 > 0 && func_802EE0A0())
                break;
        }
    wait:
        controller_wait(1);
    }
    player_actor->step = 0;
    actor_clear_motion(player_actor);
    g_player_controller->saved_entry = temple_802EE1BC;
    install_action(g_player_controller, temple_802EE1BC);
    func_80028564();
}
