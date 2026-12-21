#include "action_calls.h"

extern signed char D_802C11B0, D_802ECE28;
extern void func_802EDA98(void);

void func_802EDC70(void)
{
    for (;;) {
        if (D_802ECE28) {
            D_802C11B0 = 1;
            install_action(g_player_controller, func_802EDA98);
            controller_wait(2);
            controller_wait(2);
            D_802ECE28 = 0;
        }
        controller_wait(2);
    }
}
