#include "action_calls.h"
extern int field_800C25BC;
extern short D_802F1778;
extern void func_800447BC(void);

void func_80044874(void)
{
    Actor *a = g_current_controller->actor;
    int i;
    field_800C25BC = 0;
    D_802F1778 = 1;
    a->flags |= 0x100;
    controller_clone_alloc(0x15, func_800447BC);
    if (g_current_controller->action != 0x303) {
        animation_select_stream(0, 0x21);
        animation_play_phase(4);
    }
    g_current_controller->action = 0x303;
    animation_select_stream(0, 0);
    animation_rate_init(4);
    i = 0;
    for (;;) {
        animation_rate_advance();
        i++;
        controller_wait(1);
        if (i & 0x3F) continue;
        if (field_800C25BC) continue;
        controller_clone_alloc(0x15, func_800447BC);
    }
}
