#include "action_calls.h"
extern void func_8002F264(void);
extern int trigger_point_is_free(int x, int y);
extern int D_801AE450, D_802ECD7C;

void func_80063388(void)
{
    int i, left;
    D_801AE450 = 0;
    for (;;) {
        controller_wait(30);
        if (!g_player_controller)
            continue;
        /* The loop really tests just one type. */
        for (i = 0; i < 1; i++) {
            if (controller_find_masked(i + 2, 0xFFFF))
                continue;

            left = 0;
            if (g_player_controller->actor->render & 0x10) {
                left = 1;
                g_current_controller->args[6] = g_player_controller->actor->x - 0x30000u;
            } else
                g_current_controller->args[6] = g_player_controller->actor->x + 0x30000u;
            g_current_controller->args[7] = D_802ECD7C;

            if (!trigger_point_is_free(g_current_controller->args[6], g_current_controller->args[7])) {
                if (left)
                    g_current_controller->args[6] = g_player_controller->actor->x + 0x30000u;
                else
                    g_current_controller->args[6] = g_player_controller->actor->x - 0x30000u;
                if (!trigger_point_is_free(g_current_controller->args[6], g_current_controller->args[7]))
                    goto pause;
            }
            /* The actor slot holds a numeric clone argument at this point. */
            g_current_controller->actor = (Actor *)(i + 0x21);
            g_current_controller->stream = 0;
            g_current_controller->records = 0;
            g_current_controller->arg0 = 0;
            controller_clone_alloc((u16)(i + 2), func_8002F264);
            goto pause;
        }
        continue;
pause:
        controller_wait(60);
    }
}
