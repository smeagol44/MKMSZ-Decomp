#include "trigger_switch.h"


int trigger_contains_y(int y, Trigger *s)
{
    y >>= 8;
    if (s->y >= y)
        return y >= s->y - s->height;
    return 0;
}
