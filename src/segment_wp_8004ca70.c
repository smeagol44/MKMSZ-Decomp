#include "actors.h"
extern void controller_wait(int ticks);
extern void func_80031070(u16 ticks);
extern void func_8004CDF8(Actor *actor);
extern void func_800303D8(void);
extern int animation_advance(byte *);
extern int func_8004CF3C(Actor *, int);
extern short field_800EEC20;
extern short D_802C19D4;
void func_8004CA70(void)
{
    Actor *a = g_current_controller->actor;
    short limit;
    func_800303D8();
    *(short *)&a->x = *(short *)&g_current_controller->field63C->x + g_current_controller->args[7];
    animation_advance((byte *)a);
    *(short *)&a->y = D_802C19D4 - 0x196;
    controller_wait(8);
    limit = field_800EEC20 - 0xB4;
    a->phase = 0xA570A;
    *(short *)&a->y += 0xF0;
    do {
        controller_wait(1);
        if ((u16)func_8004CF3C(a, 0x12) == 0x8000) {
            a->phase = 0x3C28F;
            func_80031070(3);
            func_8004CDF8(a);
        }
    } while (*(short *)&a->y < limit);
    a->phase = 0;
    a->field14 = 0;
    *(short *)&a->y = limit;
    func_80031070(3);
    func_8004CDF8(a);
}
