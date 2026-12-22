#include "actors.h"
extern void func_800008D4(void);
extern void func_800008DC(void);
extern u16 strike_test_volumes(int, u16);
extern void gameplay_sfx_wrapper(int, int, int);
extern int field_8009A8D8;
extern int field_8009A8DC;
extern byte field_802C0C80;
extern short field_8010BCE8;
extern u16 field_80111EA6;
u16 func_8002BA04(int a, u16 b)
{
    field_8010BCE8 = -1;
    if (field_8009A8D8 || field_8009A8DC || field_802C0C80)
        return field_80111EA6 = strike_test_volumes(a, b);
    func_800008D4();
    func_800008DC();
    field_80111EA6 = strike_test_volumes(a, b);
    func_800008D4();
    func_800008DC();
    if (field_8010BCE8 >= 0) gameplay_sfx_wrapper(field_8010BCE8, 0, 0x40);
    return field_80111EA6;
}
