#include "actors.h"
extern void controller_wait(int);
extern byte *func_8002FE54(u16, short);
extern void func_8003044C(void);
extern int animation_advance(byte *);


void func_8003278C(void)
{
    byte *stream, *later;
    g_current_controller->action = 0;
    func_8002FE54(0, 12);
    func_8003044C();
    stream = g_current_controller->stream;
    later = stream - 8;
    g_current_controller->stream = stream - 4;
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    g_current_controller->stream = later;
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
}
