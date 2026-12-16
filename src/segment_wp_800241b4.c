#include "actors.h"
void func_80028564(void);
void controller_wait(int ticks);
extern u16 field_800C1F80[];
void func_800241B4(void)
{
    int i;
    for (;;) {
        for (i = 0; i < 0x241; i++) {
            if (field_800C1F80[i] < 0x80)
                field_800C1F80[i] += 8;
            else
                func_80028564();
        }
        controller_wait(2);
    }
}
