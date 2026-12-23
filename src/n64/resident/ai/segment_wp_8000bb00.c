#include "actors.h"
#include "restart.h"
extern short difficulty;
extern void fast_monk_sprint_or_clear(void);
extern void enemy_run_random_action(u32);
extern void enemy_reappear_near_player(void);
extern byte D_8009A88C[];

void enemy_run_kind_preamble(void)
{
    Actor *a = g_current_controller->actor;
    if (a->kind == 10) {
        fast_monk_sprint_or_clear();
    } else if (a->kind == 11 && (a->flags & 0x20)) {
        a->flags &= ~0x20;
        if (difficulty < 3) RESUME(enemy_reappear_near_player);
        enemy_run_random_action((u32)D_8009A88C);
    }
}
