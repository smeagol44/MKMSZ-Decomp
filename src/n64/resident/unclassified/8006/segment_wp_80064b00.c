#include "actors.h"
extern void sfx_play_panned(int id, int b, int c);
extern short *field_800A3054[];
extern short field_800A2E9C[];
extern short field_800A2E70[];
extern short field_800A2E18[];
extern int D_8009A910;
void sfx_play_kind_sound(int idx, int b, int c, int kind)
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
    if (tbl[idx] != 0) sfx_play_panned(tbl[idx], b, c);
}
