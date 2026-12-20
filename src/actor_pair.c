#include "action_calls.h"

extern Actor *actor_802E83DC;
extern Controller *field_802ECD90;
extern short field_802E83E0;
extern byte *func_8005BF44(int, short);
extern void func_8005BB84(short);

/* Both sides receive the opposite actor and controller. The signed
 * halfword at +30 read by decisions.c is the high half of Actor.y. */
void actor_link_fighter_pair(void)
{
    g_player_controller->field63C = actor_802E83DC;
    g_player_controller->field640 = field_802ECD90;
    field_802ECD90->field63C = player_actor;
    field_802ECD90->field640 = g_player_controller;
}

void func_8005BE14(Actor *actor, short index, short other)
{
    byte *stream;
    func_80049F90(actor);
    stream = g_current_controller->stream;
    g_current_controller->args[7] = (u32)func_8005BF44(0, other);
    g_current_controller->stream = stream;
    g_current_controller->args[6] = (u32)g_current_controller->field63C;
    animation_select_stream(1, index);
    func_8005BB84(0x504);
    field_802E83E0 = 0x30;
}
