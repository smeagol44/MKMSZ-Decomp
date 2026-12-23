#include "actors.h"
extern Actor *bridge_boss_actor;
extern Controller *bridge_boss;
extern byte D_802F2172;
extern byte D_802F220C;
extern int random_uniform(int);
extern void bridge_boss_approach(void), bridge_boss_beam(void), bridge_boss_uppercut(void), bridge_boss_shove(void);
void bridge_boss_choose_attack(void)
{
    int d, dist, r;
    if (g_player_controller->action == 0x502)
        return;
    d = player_actor->x - bridge_boss_actor->x;
    if (d < 0)
        d = bridge_boss_actor->x - player_actor->x;
    dist = d >> 8;
    r = random_uniform(1000);
    if (dist > 0x50 && (short)bridge_boss->health < 25 && ++D_802F2172 >= 4) {
        D_802F2172 = 0;
        bridge_boss->args[2] = 1;
        bridge_boss_approach();
        bridge_boss_choose_attack();
    }
    if (dist > 0xBE && !D_802F220C)
        bridge_boss_beam();
    else if (r >= 0x1F5)
        bridge_boss_uppercut();
    else
        bridge_boss_shove();
    D_802F220C = 0;
}
