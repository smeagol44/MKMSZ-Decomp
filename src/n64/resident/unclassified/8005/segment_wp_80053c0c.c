#include "action_calls.h"
extern void reaction_hold_block_frame(int duration);

void reaction_block_shake(short index, u16 count, u16 duration)
{
    Actor *actor;
    byte *stream;

    actor = g_current_controller->actor;
    animation_select_stream(0, index);
    stream = g_current_controller->stream;
    g_current_controller->stream = stream + 4;
    if (g_current_controller->actor->kind == 0x15)
        g_current_controller->stream = stream + 8;
    do {
        reaction_hold_block_frame(duration);
        reaction_hold_block_frame(duration);
        g_current_controller->stream -= 8;
    } while (--count);
    actor_clear_motion(actor);
}
