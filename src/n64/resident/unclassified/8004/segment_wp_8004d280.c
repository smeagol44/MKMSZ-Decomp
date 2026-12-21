#include "actors.h"
extern int func_8002E978(int, int, int, int, int, int);
extern void func_800338E8(u16 action, u16 ticks);
extern void func_80032880(Actor *actor);
extern void func_8002B74C(void);
extern void func_8004D4C0(int);
extern int field_800A10D8[];
extern short D_802909E6;
void func_8004D280(void)
{
    Actor *a = g_current_controller->actor;
    int r;
    func_80032880(a);
    r = func_8002E978(2, 1, 0x109, 0x13, 1, 0xE);
    if (field_800A10D8[a->field78] && !D_802909E6) {
        func_8002B74C();
        func_8004D4C0(field_800A10D8[a->field78]);
    }
    g_current_controller->action = 0x601;
    if ((u16)r == 0x8000) controller_wait(0xF);
    func_800338E8(0, 6);
}
