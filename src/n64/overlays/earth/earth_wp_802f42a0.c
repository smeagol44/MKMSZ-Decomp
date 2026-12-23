#include "stage_storage.h"
#include "action_calls.h"
typedef struct {
    int x, y;
    byte pad8[0xB0];
} Room;
extern Room *scene_floors;
extern int view_height_above_floor;
extern int trigger_window_x_mode[];
extern int view_position[];
extern int view_position_y[];
extern int floor_fall_x;
extern int floor_fall_y;
extern void fighter_land_vertical_jump(void);
extern void earth_run_pillar(void);
extern byte D_802F5BBC[];

void earth_reposition_from_floor_24(void)
{
    int d;
    while (player_actor->y < floor_fall_y + 100000) {
        d = ((int)player_actor->velocity_x >> 7) + ((int)player_actor->velocity_x >> 8);
        if ((d > 0 && player_actor->x + d > floor_fall_x) || (d < 0 && player_actor->x + d < floor_fall_x)) {
            player_actor->x = floor_fall_x;
            player_actor->velocity_x = 0;
        }
        animation_rate_advance();
        controller_wait(1);
    }
    trigger_window_x_mode[0] = 1;
    view_position[0] = player_actor->previous_x = player_actor->x = trigger_window_min_x[0] = trigger_window_max_x = -0x1F8000;
    view_position_y[0] = trigger_window_min_y = trigger_window_max_y = (scene_floors[20].y << 8) - view_height_above_floor;
    player_actor->y = player_actor->previous_y = -100000;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(player_actor, 0xD, 0xD, 0xD, 1, -1);
    fighter_land_vertical_jump();
    g_current_controller->args[6] = (u32)D_802F5BBC;
    controller_clone_alloc(0x15, earth_run_pillar);
    action_exit(player_actor);
}
