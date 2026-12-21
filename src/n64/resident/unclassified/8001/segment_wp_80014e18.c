#include "input_history.h"

extern void func_80014840(int, void *);
extern void controller_exit_current(void);
extern short field_802ECE18;
extern int field_8009A94C;
extern byte field_802C0CF8[];

void func_80014E18(void)
{
    int *p = &field_8009A94C;
    *p += 8;
    if ((u16)field_802ECE18 == 1) func_80014840(2, field_802C0CF8);
    func_800155C0(2, field_802C0CF8, 1, 1);
    controller_exit_current();
}
