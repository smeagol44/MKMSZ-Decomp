#include "actors.h"
extern void controller_wait(int ticks);
extern Controller *controller_find_masked(u16 type, u16 mask);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void func_80071B20(void);
extern int D_801AE450;
extern int D_800A1684;
extern int D_800A1680;
extern int *D_800BF378;

void auxiliary_spawn_process(void)
{
    Controller *c;
    int *p;
    int t;
    D_801AE450 = 0;
    for (;;) {
    controller_wait(60);
    if (!g_player_controller) continue;
    if (!D_800A1684) continue;
    if (controller_find_masked(3, 0xFFFF)) continue;
    c = g_current_controller;
    c->args[6] = player_actor->x;
    c->args[7] = player_actor->y;
    c->arg0 = player_actor->z + 0x200000;
    p = D_800BF378;
    c->args[6] = p[0] << 8;
    c->args[7] = (p[1] - p[4]) << 8;
    c->arg0 = p[2] << 8;
    t = p[7];
    c->records = 0;
    c->args[0] = 7;
    c->actor = (Actor *)0x22;
    c->stream = 0;
    D_800A1680 = t;
    controller_clone_alloc(3, func_80071B20);
    controller_wait(60);
    return;
    }
}
