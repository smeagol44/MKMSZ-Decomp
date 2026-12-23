#include "action_calls.h"
extern short g_stage_selector;
extern void prison_toggle_window_triggers(void);
extern void prison_boss_start(void);

void prison_wait_for_late_scene(void)
{
    while (!(player_actor->x > 0x8C7BFF && player_actor->y < -0x2CFF)) {
        if (g_stage_selector == 9)
            break;
        controller_wait(4);
    }
    prison_toggle_window_triggers();
    controller_clone_alloc(0x15, prison_boss_start);
    controller_exit_current();
}
