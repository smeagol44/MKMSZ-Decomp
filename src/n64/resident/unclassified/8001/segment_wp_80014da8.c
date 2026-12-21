#include "input_history.h"

extern void func_80014840(int, void *);
extern void controller_exit_current(void);
extern short field_802ECE18;
extern u16 field_8009A8D2;
extern byte field_802C0CF8[];

void func_80014DA8(void)
{
    u16 *p = &field_8009A8D2;
    *p += 12;
    if ((u16)field_802ECE18 == 1) func_80014840(1, field_802C0CF8);
    func_800155C0(1, field_802C0CF8, 1, 1);
    controller_exit_current();
}
