#include "actors.h"

extern void controller_wait(int);
extern byte *animation_select_stream(u16, short);
extern void animation_seek_before_terminator(void);
extern int animation_advance(byte *);

void player_leave_block(void)
{
    byte *stream, *later;
    g_current_controller->action = 0;
    animation_select_stream(0, 12);
    animation_seek_before_terminator();
    stream = g_current_controller->stream;
    later = stream - 8;
    g_current_controller->stream = stream - 4;
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    g_current_controller->stream = later;
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
}
