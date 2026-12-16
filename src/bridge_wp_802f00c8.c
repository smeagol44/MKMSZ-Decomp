#include "action_calls.h"
typedef struct {
    byte pad[0x3A];
    short field3A;
    byte pad3C[0xC];
} Region;
typedef struct {
    byte pad[0x1A4];
    int field1A4;
} Stage729C;
extern Region *field_80111FF8;
extern Stage729C *D_802E729C;
extern void func_8003823C(int);

void func_802F00C8(void)
{
    int i;
    gameplay_sfx_wrapper(0x207, 0, 0x40);
    for (i = 0; i < field_80111FF8[552].field3A; i++) {
        func_8003823C(0x228);
        D_802E729C->field1A4 += 8;
        controller_wait(2);
    }
    D_802E729C->field1A4 += 0xA0;
    func_80028564();
}
