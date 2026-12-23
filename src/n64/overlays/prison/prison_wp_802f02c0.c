#include "actors.h"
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
