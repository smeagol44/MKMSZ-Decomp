#include "actors.h"
extern void controller_wait(int), func_80031070(u16);
extern byte *func_8002FE54(u16, short);
extern int animation_advance(byte *);
extern void func_80030378(int);
extern signed char func_80064FA4(void);
extern void func_80064B98(int, int, int, int, int);
extern int func_8004CF3C(Actor *, int);
extern void func_80032734(Controller *, Actor *, int);

void func_80049434(void)
{
    int i, result = 0x4000;
    Actor *actor = g_current_controller->actor;
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_8002FE54(1, 1);
    func_80032734(g_current_controller, actor, 0x10000);
    i = 0;
    do {
        animation_advance((byte *)actor);
        controller_wait(3);
        i++;
    } while (i < 6);
    animation_advance((byte *)actor);
    for (i = 0; i < 3; i++) {
        controller_wait(1);
        if (result == 0x8000) continue;
        result = func_8004CF3C(actor, 0x12) & 0xFFFF;
    }
    func_80030378(0x42);
    func_80031070(4);
}
