#include "action_calls.h"

extern int stage_id, wind_802F60AC;
extern void player_fall_transition(void);
extern short field_8009FC58, field_8009FC5A;

/* Keep both paths local to let GCC reuse the player pointer at the join. */
#define TRANSITION() { \
    player_actor->velocity_x = 0; \
    g_player_controller->args[6] = -1; \
    g_player_controller->saved_entry = player_fall_transition; \
    g_player_controller->airborne_ticks = 1; \
    actor_install_reaction((int)player_fall_transition, g_player_controller); \
    field_8009FC5A = 0; \
    field_8009FC58 = 0; \
    controller_exit_current(); \
}

/* Test the signed motion phase at +18, independently of the current Y. */
void watch_player_fall(void)
{
    for (;;) {
        if (stage_id == 1) {
            if ((int)player_actor->velocity_y > 0x180000 && !wind_802F60AC) {
                TRANSITION();
            }
        } else if ((int)player_actor->velocity_y > 0x180000) {
            TRANSITION();
        }
        controller_wait(2);
    }
}
