#include "paired_animation.h"
extern int animation_advance(byte *);

/* Only the second result drives the paired loop. Use the context live
 * after the second step for the cursor exchange, as the original does. */
u16 animation_step_pair(void)
{
    Controller *owner, *partner, *current;
    byte *saved_stream, *cursor;
    u16 result;

    animation_advance((byte *)g_current_controller->actor);
    owner = g_current_controller;
    partner = owner->field640;
    cursor = PAIR_CURSOR(owner);
    saved_stream = partner->stream;
    partner->stream = cursor;
    g_current_controller = partner;
    result = animation_advance((byte *)PAIR_ACTOR(owner));
    current = g_current_controller;
    cursor = current->stream;
    g_current_controller = owner;
    current->stream = saved_stream;
    owner->args[7] = (u32)cursor;
    return result;
}
