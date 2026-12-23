/* Prison: camera scenes and view limits. */
#include "actors.h"
#include "action_calls.h"
#include "scene_trigger.h"

extern Controller *controller_clone_alloc(int type, Process entry);
extern void actor_set_input_map(Actor *a, int value);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern byte input_map_empty[];
extern short view_limits_locked;
extern short special_lock;
extern int gameplay_hold;
extern int trigger_window_min_y;
extern int trigger_window_max_y;
extern int trigger_window_y_mode;
extern int view_position_y;
extern void prison_run_urn_sequence(void);
extern Trigger *scene_trigger;
extern volatile byte D_800C2476;
extern volatile byte D_800C2477;
extern short g_stage_selector;
extern void prison_toggle_window_triggers(void);
extern void prison_boss_start(void);

void prison_toggle_window_triggers(void)
{
    volatile byte *p = &D_800C2476;
    byte a = *p;
    byte b = D_800C2477;
    volatile Trigger *triggers = scene_trigger;
    int was_active_18, was_active_19;
    *p = a ^ 1;
    D_800C2477 = b ^ 1;
    was_active_18 = triggers[18].active;
    was_active_19 = triggers[19].active;
    triggers[18].active = was_active_18 ^ 1;
    /* Only the first trigger store is volatile in this reconstruction. */
    ((Trigger *)triggers)[19].active = was_active_19 ^ 1;
}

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

void prison_start_urn_scene(void)
{
    if (!(player_actor->render & 0x10) && player_actor->x > 0xA113FF && g_player_controller->action == 0x200) {
        int *p;
        player_set_horizontal_velocity((byte *)player_actor, 0);
        player_actor->velocity_y = 0;
        controller_clone_alloc(0x15, prison_run_urn_sequence);
        view_limits_locked = 1;
        trigger_window_y_mode = 1;
        gameplay_hold = 1;
        p = &view_position_y;
        *p = trigger_window_max_y = trigger_window_min_y = *p;
        actor_set_input_map(player_actor, (int)input_map_empty);
        special_lock = 1;
    }
}
