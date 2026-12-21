#include "actors.h"
void animation_seek_before_terminator(void)
{
    Controller *controller = g_current_controller;
    byte *cursor;
    do {
        cursor = controller->stream;
        controller->stream = cursor + 4;
    } while (*(u32 *)cursor);
    /* Back up past the terminator to the preceding word. */
    g_current_controller->stream -= 8;
}
