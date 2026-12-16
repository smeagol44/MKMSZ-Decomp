#include "actors.h"
extern void func_80028564(void);
extern void controller_wait(int ticks);
extern void func_80073CEC(byte *, int, int, int, int);
extern byte field_800B1B28[];
extern int field_800A5FAC[];

void func_80062FF0(void)
{
    int i;
    for (i = 0; i < 80; i++) {
        func_80073CEC(field_800B1B28, field_800A5FAC[g_current_controller->field680], 0x90, 0x1E, 0);
        controller_wait(1);
    }
    func_80028564();
}
