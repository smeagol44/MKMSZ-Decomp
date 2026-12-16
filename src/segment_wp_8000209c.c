#include "actors.h"

extern byte field_802E72A8[], field_802C1888[];
extern void func_8008D160(void *), func_8008CFD0(void *), func_8008D2F0(void *, void *, int);
extern void controller_wait(int ticks);
extern void func_80028564(void);
extern int field_8009A5A4;
extern short field_802C1118, field_802C19F8;
extern u16 field_800EEB88, field_800BF310, field_802909E4, field_800C1330;
extern short field_802C0FF8, field_802E7228;

void func_8000209C(void)
{
    short on = 0;
    short off = 0;

    while (field_802C19F8 > 0) {
        func_8008D160(field_802C1888);
        field_8009A5A4 = 1;
        controller_wait(field_800EEB88);
        field_802C19F8 -= field_800EEB88;
        if (++on >= field_802C0FF8) {
            on = 0;
            field_800EEB88 += field_802909E4;
        }
        func_8008CFD0(field_802C1888);
        field_8009A5A4 = 0;
        controller_wait(field_800BF310);
        field_802C19F8 -= field_800BF310;
        if (++off >= field_802E7228) {
            off = 0;
            field_800BF310 += field_800C1330;
        }
    }
    field_802C1118 = -1;
    func_8008D2F0(field_802E72A8, field_802C1888, 0);
    func_8008CFD0(field_802C1888);
    func_80028564();
}
