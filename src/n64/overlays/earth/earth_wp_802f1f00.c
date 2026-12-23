#include "actors.h"
extern void controller_wait(int ticks);
extern byte *animation_select_stream(u16 bank, short index);
extern int animation_advance(byte *);

void earth_player_pose_on_pillar(void)
{
    if (g_current_controller->args[6] == 1) {
        animation_select_stream(0, 4);
        animation_advance((byte *)g_current_controller->actor);
    }
    if (g_current_controller->args[6] == 2) {
        animation_select_stream(0, 4);
        g_current_controller->stream += 8;
        animation_advance((byte *)player_actor);
    }
    if (g_current_controller->args[6] == 3) {
        animation_select_stream(0, 4);
        g_current_controller->stream += 4;
        animation_advance((byte *)player_actor);
    }
    for (;;)
        controller_wait(0x3C);
}
