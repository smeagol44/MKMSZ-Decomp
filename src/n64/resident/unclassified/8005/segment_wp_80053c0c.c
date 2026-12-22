#include "action_calls.h"
extern void func_80053CCC(int duration);

void reaction_block_shake(short index, u16 count, u16 duration)
{
    Actor *actor;
    byte *stream;

    actor = g_current_controller->actor;
    animation_select_stream(0, index);
    stream = g_current_controller->stream;
    g_current_controller->stream = stream + 4;
    if (g_current_controller->actor->field78 == 0x15)
        g_current_controller->stream = stream + 8;
    do {
        func_80053CCC(duration);
        func_80053CCC(duration);
        g_current_controller->stream -= 8;
    } while (--count);
    actor_clear_motion(actor);
}
