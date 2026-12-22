#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
int special_any_opponent_frozen(void)
{
    int i;
    Controller *c;
    for (i = 0; i < 4; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (c && c->action == 0x610)
            return 0x8000;
    }
    return 0x4000;
}
