#include "actors.h"
typedef struct { int w[16]; } Block40;
#define BLK(a) (*(Block40 *)((byte *)(a) + 0x60))
void func_8005EE94(void)
{
    Controller *t = (Controller *)g_current_controller->args[6];
    while (t->args[3]) {
        BLK(g_current_controller->actor) = BLK(t->actor);
        g_current_controller->actor->fieldFA = 0;
        controller_wait(4);
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
