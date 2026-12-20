#include "action_calls.h"
extern void func_8003FC04(void);

void func_8003FDD0(void)
{
    Actor *a = g_current_controller->field684->actor;
    int x = a->x;
    int y = a->y + *(int *)g_current_controller->pad688;
    int z = a->z;
    u32 i;
    for (i = 0; i < g_current_controller->field680; i++) {
        Controller *child = controller_clone_alloc(0x28, func_8003FC04);
        if (child) {
            child->arg0 = x;
            child->records = (struct Pickup *)y;
            child->args[0] = z;
        }
        controller_wait(9);
    }
    controller_exit_current();
}
