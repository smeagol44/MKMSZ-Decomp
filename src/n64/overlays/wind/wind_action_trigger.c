#include "action_calls.h"

extern signed char D_802C11B0, D_802ECE28;
extern void wind_player_hold_pole(void);

void wind_watch_pole_request(void)
{
    for (;;) {
        if (D_802ECE28) {
            D_802C11B0 = 1;
            install_action(g_player_controller, wind_player_hold_pole);
            controller_wait(2);
            controller_wait(2);
            D_802ECE28 = 0;
        }
        controller_wait(2);
    }
}
