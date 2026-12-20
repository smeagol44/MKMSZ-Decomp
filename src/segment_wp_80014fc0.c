#include "actors.h"

extern void controller_exit_current(void);
extern Controller *controller_clone_alloc(int type, Process entry);
extern short field_802ECE18;
extern short field_800BF2EE;
extern int stage_id;
extern short g_stage_selector;
extern void func_80073588(void);

void func_80014FC0(void)
{
    Controller *c;

    if ((u16)field_802ECE18 != 2) controller_exit_current();
    if (!(*(volatile u16 *)&field_800BF2EE & 0x800) && stage_id != -1 && g_stage_selector > 0 &&
        (c = g_player_controller) != 0 && c->field654 != 0 &&
        ((u16)(c->action - 0x302) < 2 || c->action == 0x30F || c->field6B0 != 0))
        controller_clone_alloc(0x100, func_80073588);
    controller_exit_current();
}
