#include "action_calls.h"
#include "scene_trigger.h"
extern void actor_remove_attachments(void), actor_apply_normal_palette(void), pickup_action(void);
extern byte input_map_empty[];
extern int gameplay_hold, trigger_window_fade_step;
extern Trigger *scene_trigger;

void fortress_lock_idle_player(void)
{
    g_player_controller->request = 0;
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    do {
        controller_wait(1);
    } while (g_player_controller->action != 0x303);
    actor_remove_attachments();
    actor_apply_normal_palette();
    g_player_controller->request = 0;
    gameplay_hold = 1;
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    install_action(g_player_controller, pickup_action);
    controller_exit_current();
}

void temple_rearm_trigger_13(void)
{
    do {
        controller_wait(1);
    } while (g_player_controller->airborne_ticks);
    scene_trigger[13].active = 1;
    controller_exit_current();
}

void earth_wait_to_enable_trigger_9(void)
{
    while (player_actor->y <= 0xF0000) controller_wait(2);
    trigger_window_fade_step = 32;
    scene_trigger[9].active = 1;
    controller_exit_current();
}
