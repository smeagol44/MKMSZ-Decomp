#include "actors.h"
extern int D_8009F740;
int func_8002E1FC(Controller *c, u16 *damage)
{
    Actor *a = c->actor;
    if (D_8009F740 != 0 && c == g_player_controller)
        *damage = 0;
    if (c->action == 0x504)
        *damage = 0;
    if (a->flags & 0x800)
        *damage >>= 1;
    if (c->field6BC & 0x2000)
        *damage >>= 1;
    if (c->field6BC & 0x4000)
        *damage = 0;
    if (c->actor->field78 == 0x1D)
        *damage = 0;
    c->field654 -= *damage;
    if ((short)c->field654 <= 0) {
        c->field654 = 0;
        return 0x8000;
    }
    return 0x4000;
}
