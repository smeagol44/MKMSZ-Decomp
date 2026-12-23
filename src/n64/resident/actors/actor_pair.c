#include "action_calls.h"
#include "paired_animation.h"

extern Actor *actor_802E83DC;
extern Controller *field_802ECD90;
extern short field_802E83E0;

/* Both sides receive the opposite actor and controller. The signed
 * halfword at +30 read by decisions.c is the high half of Actor.y. */
void actor_link_fighter_pair(void)
{
    g_player_controller->opponent_actor = actor_802E83DC;
    g_player_controller->opponent = field_802ECD90;
    field_802ECD90->opponent_actor = player_actor;
    field_802ECD90->opponent = g_player_controller;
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
    field_802E83E0 = 0x30;
}
