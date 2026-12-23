#include "action_calls.h"
extern Controller *field_802ECD90;
extern Actor *actor_802E83DC;
extern void func_802F112C(void);
extern void fortress_stand_reaction(void);
extern void fortress_run_mirror_attacker(void);

void fortress_watch_kind_1b_health(void)
{
    int i;
    Controller *c;

    for (;;) {
        for (i = 0; i < 4; i++) {
            c = controller_find_masked(i + 2, 0xFFFF);
            if (c && c->actor->field78 == 0x1B && c->field654 < 0x5A) {
                controller_clone_alloc(0x15, func_802F112C);
                c->actor->flags |= 0x100;
                do {
                    controller_wait(1);
                } while (c->action == 0x503 || c->action == 0x507 || c->action == 0x50B);
                actor_install_reaction((int)fortress_stand_reaction, c);
                field_802ECD90 = g_current_controller;
                actor_802E83DC = g_current_controller->actor;
                controller_clone_alloc(0x15, fortress_run_mirror_attacker)->field680 = (u32)c;
                controller_exit_current();
            }
        }
        controller_wait(1);
    }
}
