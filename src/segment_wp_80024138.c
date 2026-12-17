#include "actors.h"
extern void func_80028564(void);
extern void controller_wait(int ticks);
extern u16 field_800C1F80[];
void func_80024138(void) {
    int i;
    u16 *p;
    u16 *base = field_800C1F80;
    for (;;) {
        i = 0;
        p = base;
        for (; i < 0x241; i++, p++) {
            if (*p) *p -= 8;
            else func_80028564();
        }
        controller_wait(2);
    }
}

