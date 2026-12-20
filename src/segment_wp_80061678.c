#include "actors.h"
void controller_exit_current(void);
void controller_wait(int ticks);
void func_800615D8(short v);
extern u16 field_800C1F80[];
void func_80061678(void)
{
    int i;
    func_800615D8(0);
    for (;;) {
        for (i = 0; i < 0x241; i++) {
            if (field_800C1F80[i] < 0x80)
                field_800C1F80[i] += 8;
            else
                controller_exit_current();
        }
        controller_wait(2);
    }
}
