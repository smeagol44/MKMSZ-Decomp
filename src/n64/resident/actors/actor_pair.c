#include "action_calls.h"
#include "paired_animation.h"

extern Actor *second_fighter_actor;
extern Controller *second_fighter;
extern short separation_pause;

/* Both sides receive the opposite actor and controller. The signed
 * halfword at +30 read by decisions.c is the high half of Actor.y. */
void actor_link_fighter_pair(void)
{
    g_player_controller->opponent_actor = second_fighter_actor;
    g_player_controller->opponent = second_fighter;
    second_fighter->opponent_actor = player_actor;
    second_fighter->opponent = g_player_controller;
}

void throw_prepare_secondary_pair(Actor *actor, short index, short other)
{
    byte *stream;
    action_begin_special(actor);
    stream = g_current_controller->stream;
    g_current_controller->args[7] = (u32)throw_resolve_target_stream(0, other);
    g_current_controller->stream = stream;
    g_current_controller->args[6] = (u32)g_current_controller->opponent_actor;
    animation_select_stream(1, index);
    throw_hold_partner(ACTION_HELD);
    separation_pause = 0x30;
}
