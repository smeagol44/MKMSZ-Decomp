#include "action_calls.h"
extern Controller *second_fighter;
extern Actor *second_fighter_actor;
extern void fortress_lock_idle_player(void);
extern void fortress_stand_reaction(void);
extern void fortress_run_mirror_attacker(void);

void fortress_watch_quan_chi_health(void)
{
    int i;
    Controller *c;

    for (;;) {
        for (i = 0; i < 4; i++) {
            c = controller_find_masked(i + 2, 0xFFFF);
            if (c && c->actor->kind == 0x1B && c->health < 0x5A) {
                controller_clone_alloc(0x15, fortress_lock_idle_player);
                c->actor->flags |= 0x100;
                do {
                    controller_wait(1);
                } while (c->action == 0x503 || c->action == 0x507 || c->action == 0x50B);
                actor_install_reaction((int)fortress_stand_reaction, c);
                second_fighter = g_current_controller;
                second_fighter_actor = g_current_controller->actor;
                controller_clone_alloc(0x15, fortress_run_mirror_attacker)->field680 = (u32)c;
                controller_exit_current();
            }
        }
        controller_wait(1);
    }
}
