#include "actors.h"

extern void func_80014840(int, void *), func_800155C0(int, void *, int, int);
extern void func_80028564(void);
extern short field_802ECE18;
extern int field_8009A94C;
extern byte field_802C0CF8[];

void func_80014F50(void)
{
    int *p = &field_8009A94C;
    *p -= 8;
    if ((u16)field_802ECE18 == 1) func_80014840(5, field_802C0CF8);
    func_800155C0(5, field_802C0CF8, 1, 1);
    func_80028564();
}
