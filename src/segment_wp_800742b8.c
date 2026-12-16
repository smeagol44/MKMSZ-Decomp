#include "actors.h"
void func_80073E74(byte *text, int x, int y, int spacing, byte *sheet);
int text_width(signed char *text, int spacing);
extern byte D_800B1E44[];
extern int field_800A600C[];
extern byte **field_800A6A74[];
extern byte **field_800A6CA0[];
void func_800742B8(int idx, int mode)
{
    byte **list;
    int i = 0;
    int y = 0x15;
    int x = 0xEB;
    if (mode == 0)
        list = field_800A6A74[field_800A600C[idx]];
    else
        list = field_800A6CA0[idx];
    do {
        if (list[i] == (byte *)1) {
            y += 4;
            i++;
        }
        func_80073E74(list[i], x - text_width((signed char *)list[i], 2) / 2, y, 2, D_800B1E44);
        i++;
        y += 0xB;
    } while (list[i]);
}
