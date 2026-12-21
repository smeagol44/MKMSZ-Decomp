#include "animation_frames.h"

/* Frame offsets start at 16. Command 13 consumes one extra word. After a
 * frame the next command is inspected without an unconditional advance. */
int animation_step_bounds_stream(Actor *actor)
{
    Controller *c = g_current_controller;
    byte *cursor = c->stream;
    u16 render = actor->render;
    u32 word;
    c->stream = cursor + 4;
    word = *(u32 *)cursor;
    if (word == 13) {
        c->stream = cursor + 8;
        word = *(u32 *)(cursor + 4);
    }
    if (word >= 16) {
        animation_bind_bounds_frame(1, (Bounds *)(actor->base + word), render);
        word = *(u32 *)g_current_controller->stream;
        if (word >= 16)
            return 0x4000;
    }
    if (word == 0)
        return 0x8000;
    if (word == 1)
        g_current_controller->stream = actor->base + *(u32 *)(g_current_controller->stream + 4);
    return 0x4000;
}
