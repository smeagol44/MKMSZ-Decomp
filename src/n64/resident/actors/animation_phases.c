#include "animation_frames.h"
#include "actors.h"

extern byte *animation_select_stream(u16, short);

void animation_select_second_phase(short index)
{
    Controller *controller;
    byte *cursor;
    animation_select_stream(ANIMATION_PRIMARY, index);
    controller = g_current_controller;
    while (cursor = controller->stream, controller->stream = cursor + 4, *(u32 *)cursor)
        ;
}

void animation_skip_phase(void)
{
    Controller *controller = g_current_controller;
    byte *cursor;
    do {
        cursor = controller->stream;
        controller->stream = cursor + 4;
    } while (*(u32 *)cursor);
}
