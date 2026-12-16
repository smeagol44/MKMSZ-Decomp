#include "actors.h"
extern void func_80073CEC(byte *, int, int, int, int);
extern void controller_wait(int ticks);
extern short field_800A5FA0;
extern int field_800A5FD4[];
extern byte field_800B2090[];

void func_80072800(void) {
    int i;
    int y;
    int x = 40;
    for (;;) {
        y = 20;
        for (i = 0; i < 8; i++) {
            if ((field_800A5FA0 >> i) & 1) {
                func_80073CEC(field_800B2090, field_800A5FD4[i], y, x, 0);
                y += 30;
            }
        }
        controller_wait(1);
    }
}
