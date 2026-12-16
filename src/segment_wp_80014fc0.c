#include "actors.h"

extern void func_80028564(void);
extern Controller *controller_clone_alloc(int type, Process entry);
extern short field_802ECE18;
extern short field_800BF2EE;
extern int stage_id;
extern short g_stage_selector;
extern void func_80073588(void);

void func_80014FC0(void)
{
    Controller *c;

    if ((u16)field_802ECE18 != 2) func_80028564();
    if (!(*(volatile u16 *)&field_800BF2EE & 0x800) && stage_id != -1 && g_stage_selector > 0 &&
        (c = g_player_controller) != 0 && c->field654 != 0 &&
        ((u16)(c->action - 0x302) < 2 || c->action == 0x30F || c->field6B0 != 0))
        controller_clone_alloc(0x100, func_80073588);
    func_80028564();
}
