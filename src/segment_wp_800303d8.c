#include "actors.h"
void animation_skip_phase(void)
{
    Controller *controller = g_current_controller;
    byte *cursor;
    do {
        cursor = controller->stream;
        controller->stream = cursor + 4;
    } while (*(u32 *)cursor);
}
