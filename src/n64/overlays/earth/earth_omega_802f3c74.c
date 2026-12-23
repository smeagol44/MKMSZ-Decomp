#include "action_calls.h"
#include "trigger_switch.h"

extern int view_height_above_floor, view_position[2];
extern int floor_fall_x;
extern int floor_fall_y;
extern void fighter_land_vertical_jump(void);
extern void earth_player_guide_floor_51(void);
extern byte input_map_attached[];
extern short view_limits_locked;
extern int field_802F5E2C;

void earth_reposition_from_floor_pair(void)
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
    if (floor_fall_y) {
        trigger_window.x_mode = 1;
        view_position[0] = player_actor->previous_x = player_actor->x = trigger_window.min_x = trigger_window.max_x = -0x1C8000;
        view_position[1] = trigger_window.min_y = trigger_window.max_y = scene_floors[20].y * 256 - view_height_above_floor;
        player_actor->y = player_actor->previous_y = -100000;
        actor_set_input_map(player_actor, (int)input_map_attached);
        field_802F5E2C = 1;
        player_actor->velocity_y = 0;
        g_current_controller->args[4] = (u32)earth_player_guide_floor_51;
        actor_run_airborne_motion(player_actor, 0xD, 0xD, 0xD, 1, -1);
        if (player_actor->y < scene_floors[51].y + 100000) {
            fighter_land_vertical_jump();
            floor_fall_x = 0;
            action_exit(player_actor);
            return;
        }
    }
    view_position[0] = trigger_window.min_x = trigger_window.max_x = player_actor->previous_x = player_actor->x = 0xC0200;
    view_position[1] = trigger_window.min_y = trigger_window.max_y = scene_floors[13].y * 256 - view_height_above_floor;
    player_actor->previous_y = player_actor->y = 0x120000;
    player_actor->velocity_x = 0;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0xD, 0xD, 0x7851, 4, -1);
    fighter_land_vertical_jump();
    floor_fall_x = 0;
    view_limits_locked = 0;
    field_802F5E2C = 0;
    action_exit(player_actor);
}
