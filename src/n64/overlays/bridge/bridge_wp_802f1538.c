#include "actors.h"
extern Actor *D_802C19C8;
extern Controller *bridge_802F2228;
extern byte D_802F2172;
extern byte D_802F220C;
extern int random_uniform(int);
extern void func_802F02F8(void), func_802F0E84(void), func_802F1270(void), func_802F13BC(void);
void func_802F1538(void)
{
    int d, dist, r;
    if (g_player_controller->action == 0x502)
        return;
    d = player_actor->x - D_802C19C8->x;
    if (d < 0)
        d = D_802C19C8->x - player_actor->x;
    dist = d >> 8;
    r = random_uniform(1000);
    if (dist > 0x50 && (short)bridge_802F2228->field654 < 25 && ++D_802F2172 >= 4) {
        D_802F2172 = 0;
        bridge_802F2228->args[2] = 1;
        func_802F02F8();
        func_802F1538();
    }
    if (dist > 0xBE && !D_802F220C)
        func_802F0E84();
    else if (r >= 0x1F5)
        func_802F1270();
    else
        func_802F13BC();
    D_802F220C = 0;
}
