#include "actors.h"
extern int func_802EF5E4(int);
extern Actor *func_802EF6DC(void);
extern void func_80035FC0(void);
extern void texture_release(int id);
extern void palette_release(short id);
extern void palette_free(short id);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void func_80028564(void);
extern void controller_wait(int ticks);

void func_802EF890(void)
{
    Actor *a;

    for (;;) {
        while (!func_802EF5E4(6))
            controller_wait(0x3C);
        a = func_802EF6DC();
        while ((!func_802EF5E4(1) || g_player_controller->action != 0x308) && func_802EF5E4(6))
            controller_wait(2);
        if (func_802EF5E4(6))
            break;
        if (a != 0) {
            actor_list_remove(a, &active_actors);
            texture_release((short) a->texture_copy);
            palette_free(a->palette + 0x80);
            palette_release(a->palette + 0x80);
        }
    }
    controller_wait(10);
    g_current_controller->arg0 = 0;
    controller_clone_alloc(0x15, func_80035FC0);
    func_80028564();
}
