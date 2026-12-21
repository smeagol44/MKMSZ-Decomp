#include "actors.h"
extern int func_80031DDC(Controller *);
extern void func_80034C8C(Actor *, int *, int *);

int func_80052810(Controller *c, int limit, int unused)
{
    int value1;
    int value2;

    func_80034C8C(g_current_controller->actor, &value1, &value2);
    if (func_80031DDC(c) == 0x8000) {
        value1 = value2;
    }
    g_current_controller->arg0 = 0x40000;
    if (value1 < limit) {
        return 0x8000;
    }
    return 0x4000;
}
