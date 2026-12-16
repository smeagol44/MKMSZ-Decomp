#include "actors.h"
extern void controller_remove_masked(u16 type, u16 mask);

void func_8005499C(int a, int b, int c, int d)
{
    Controller *g;
    controller_remove_masked(0, 0x8000);
    *(int *)g->pad690 = a;
    g->field69C = b;
    g->field698 = c;
    g->field694 = d;
}
