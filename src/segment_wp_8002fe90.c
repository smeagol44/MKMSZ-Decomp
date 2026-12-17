#include "actors.h"

int func_8002FE90(Controller *c, u16 flag, short index, short count)
{
    Actor *a = c->actor;
    int *table = (int *)a->base;
    int *list;
    short i;

    if (flag)
        table = (int *)(a->base + 0x104);
    list = (int *)(a->base + table[index]);
    for (i = 0; i < count; i++) {
        if (c->stream == (byte *)&list[i])
            return i;
    }
    return -1;
}
