#include "action_calls.h"
extern int func_80031DDC(Controller *);

void func_802F360C(void)
{
    Actor *actor = g_current_controller->actor;
    short desired = 0x10;
    int side = (u16)func_80031DDC(g_current_controller);
    if (side == 0x8000) desired = 0;
    else if (!side) return;
    if ((u16)desired != (actor->render & 0x10)) {
        animation_select_stream(0, 3);
        animation_play_phase(4);
        animation_select_stream(1, 0);
    }
}
