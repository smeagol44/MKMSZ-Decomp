#include "actors.h"
extern void controller_exit_current(void);
extern void controller_wait(int ticks);

void earth_fade_actor_to_full(void)
{
    int i, j;
    int v;

    for (i = 0; i < 0x100; i += 5) {
        v = ((0x100 - (byte)i) * 0x80 + (byte)i * 0xFF) >> 8;
        for (j = 0; j < 4; j++)
            g_current_controller->actor->channels[0][j] = g_current_controller->actor->channels[1][j] =
                g_current_controller->actor->channels[2][j] = v;
        controller_wait(2);
    }
    controller_exit_current();
}
