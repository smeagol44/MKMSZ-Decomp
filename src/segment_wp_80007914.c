#include "actors.h"
extern int random_uniform(unsigned int n);
extern void action_exit(Actor *actor);
void enemy_run_random_action(u16 *table) {
    ((void (**)(void))table)[random_uniform(table[1]) & 0xFFFF]();
    action_exit(g_current_controller->actor);
}
