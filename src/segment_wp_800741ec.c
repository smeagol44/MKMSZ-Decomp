#include "actors.h"
void func_80073E74(byte *text, int x, int y, int spacing, byte *sheet);
extern int field_800A600C[];
extern byte *field_800A633C[];
extern byte field_800B1E20[];

void func_800741EC(void)
{
    int x = 0x11;
    int y = 0x2D;
    int count = 0;
    int i;
    for (i = 0; i < 10; i++) {
        if (field_800A600C[i] != -1) {
            func_80073E74(field_800A633C[field_800A600C[i]], x, y, 2, field_800B1E20);
            y += 0xB;
            count++;
        }
        if (count >= 10)
            break;
    }
}
