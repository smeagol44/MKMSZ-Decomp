/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern u16 field_800C2406;
extern void func_800320A4(void);
extern void func_80032B48(void);

void func_802EFFDC(void)
{
    field_800C2406 = 1;
}

void func_802EFFF0(void)
{
    field_800C2406 = 2;
}

void func_802F0004(void)
{
    field_800C2406 = 4;
}

void func_802F1FDC(void)
{
    g_player_controller->field6B2 = 0;
    if (g_player_controller->action == 0x308)
{
        func_80032B48();
    } else {
        func_800320A4();
    }
    func_800328FC(player_actor);
}
