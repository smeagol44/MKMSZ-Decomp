#include "trigger_switch.h"

int func_80034C00(int y, Trigger *s)
{
    y >>= 8;
    if (s->y >= y)
        return y >= s->y - s->height;
    return 0;
}
