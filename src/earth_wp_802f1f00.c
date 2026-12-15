#include "actors.h"
extern void controller_wait(int ticks);
extern byte *func_8002FE54(u16 bank, short index);
extern int animation_advance(byte *);

void func_802F1F00(void)
{
    if (g_current_controller->args[6] == 1) {
        func_8002FE54(0, 4);
        animation_advance((byte *)g_current_controller->actor);
    }
    if (g_current_controller->args[6] == 2) {
        func_8002FE54(0, 4);
        g_current_controller->stream += 8;
        animation_advance((byte *)player_actor);
    }
    if (g_current_controller->args[6] == 3) {
        func_8002FE54(0, 4);
        g_current_controller->stream += 4;
        animation_advance((byte *)player_actor);
    }
    for (;;)
        controller_wait(0x3C);
}
