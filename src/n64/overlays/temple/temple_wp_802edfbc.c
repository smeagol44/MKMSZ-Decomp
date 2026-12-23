#include "actors.h"
extern byte field_801AE581;
extern byte field_801AE589;
extern int temple_player_overlaps_trigger_13(void);
extern void temple_run_trigger_13_action(void);
void temple_wait_for_trigger_13_action(void) {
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
            if ((int)player_actor->velocity_x > 0 && temple_player_overlaps_trigger_13())
                break;
        }
    wait:
        controller_wait(1);
    }
    player_actor->acceleration_y = 0;
    actor_clear_motion(player_actor);
    g_player_controller->saved_entry = temple_run_trigger_13_action;
    install_action(g_player_controller, temple_run_trigger_13_action);
    controller_exit_current();
}
