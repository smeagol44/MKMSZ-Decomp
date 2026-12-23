/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern void temple_run_opening_leap();
extern short field_802F1A80;
extern byte input_map_empty[];

void temple_place_opening_player(void)
{
    field_802F1A80 = -0x9E;
    player_actor->previous_y = -0x5000;
    player_actor->y = -0x5000;
    player_actor->x = -0x1FFB00;
    player_actor->flags = (player_actor->flags & ~0x20) | 0x8000;
    g_player_controller->airborne_ticks = 1;
    controller_wait(0x3C);
    g_player_controller->saved_entry = temple_run_opening_leap;
    install_action(g_player_controller, temple_run_opening_leap);
    controller_exit_current();
}

void func_802EEED0(void)
{
    g_current_controller->field69C = -0x21524111;
    actor_set_input_map(g_current_controller->actor, (int) input_map_empty);
    actor_clear_motion(g_current_controller->actor);
    controller_wait(0x2710);
}
