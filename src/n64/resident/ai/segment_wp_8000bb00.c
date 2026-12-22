#include "actors.h"
#include "restart.h"
extern short difficulty;
extern void func_8000BBEC(void);
extern void enemy_run_random_action(u32);
extern void enemy_reappear_near_player(void);
extern byte D_8009A88C[];

void func_8000BB00(void)
{
    Actor *a = g_current_controller->actor;
    if (a->field78 == 10) {
        func_8000BBEC();
    } else if (a->field78 == 11 && (a->flags & 0x20)) {
        a->flags &= ~0x20;
        if (difficulty < 3) RESUME(enemy_reappear_near_player);
        enemy_run_random_action((u32)D_8009A88C);
    }
}
