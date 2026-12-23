#include "actors.h"
extern void controller_wait(int ticks);
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_remove(Controller *target);
extern int D_800A1688;
extern int D_800A168C;
void auxiliary_remove_process(void)
{
    int count = 0;
    Controller *c;
    for (;;) {
        controller_wait(15);
        if (!g_player_controller) continue;
        c = controller_find_masked(3, 0xFFFF);
        if (!c) continue;
        if (c->actor->field78 != 7) continue;
        if (!D_800A1688) {
            if (++count > 0x50) D_800A1688 = 1;
            if (!D_800A1688) continue;
        }
        if (!D_800A168C) continue;
        D_800A1688 = 0;
        D_800A168C = 0;
        count = 0;
        actor_list_remove(c->actor, &active_actors);
        controller_remove(c);
    }
}
