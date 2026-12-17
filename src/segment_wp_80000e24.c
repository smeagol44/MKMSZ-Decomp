#include "actors.h"
typedef struct { int id; int flag; } PakSlot;
extern void func_80000F4C(void);
extern void func_800011C4(void);
extern int func_8007D3FC(void);
extern int func_8008A850(void);
extern int D_80000300;
extern int field_8009A530;
extern int D_8009A534;
extern int D_8009A538;
extern void (*field_800B43C0)(void);
extern PakSlot field_80111FE0[];
extern int D_802E7298;
extern volatile int D_802ECCC0;

void func_80000E24(void)
{
    int id;
    int slot;

    if (D_8009A534 != 0) {
        D_8009A538 = D_8009A534;
        D_8009A534 = 0;
        func_80000F4C();
    }
    id = func_8008A850();
    if (id == field_80111FE0[0].id)
        slot = 0;
    else
        slot = (id != field_80111FE0[1].id) ? -1 : 1;
    if (slot != D_802ECCC0) {
        if (D_802ECCC0 >= 0)
            field_80111FE0[D_802ECCC0].flag = 1;
        D_802ECCC0 = slot;
        D_802E7298 = -1;
        func_800011C4();
    }
    if (field_8009A530 != 0)
        D_8009A534 = func_8007D3FC();
    if (D_80000300 != 0 && field_800B43C0 != 0)
        field_800B43C0();
}
