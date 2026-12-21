#include "actors.h"
extern void func_80064C18(int id, int b, int c);
extern short *field_800A3054[];
extern short field_800A2E9C[];
extern short field_800A2E70[];
extern short field_800A2E18[];
extern int D_8009A910;
void func_80064B00(int idx, int b, int c, int kind)
{
    short *tbl = field_800A3054[kind];
    if (tbl == 0) return;
    if (tbl == (short *)-1) {
        if ((u32)(kind - 14) < 2) {
            tbl = field_800A2E9C;
            if (D_8009A910 == 4) tbl = field_800A2E18;
        } else {
            tbl = field_800A2E70;
            if (D_8009A910 == 4) tbl = field_800A2E18;
        }
    }
    if (tbl[idx] != 0) func_80064C18(tbl[idx], b, c);
}
