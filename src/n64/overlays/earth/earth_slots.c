#include "action_calls.h"
extern void func_8002F264(void);

void earth_try_first_free_controller_class(void)
{
    int i;
    for (i = 0; i < 3; i++) {
        u16 type = i + 2;
        if (!controller_find_masked(type, 0xFFFF)) {
            /* The actor slot holds a number here, as in 80063388. */
            g_current_controller->actor = (Actor *)(i + 0x21);
            g_current_controller->stream = 0;
            g_current_controller->args[6] = 0xFFDCC000;
            g_current_controller->args[7] = 0;
            g_current_controller->records = 0;
            controller_clone_alloc(type, func_8002F264);
            controller_exit_current();
        }
    }
    controller_exit_current();
}
