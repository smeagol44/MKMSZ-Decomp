#include "action_calls.h"
#include "trigger_switch.h"

extern int view_height_above_floor, view_position[2];
extern int floor_fall_x;
extern int floor_fall_y;
extern void fighter_land_vertical_jump(void);
extern void earth_run_pillar(void), earth_cycle_wall_spikes(void);
extern void controller_remove_masked(u16, u16);
extern short field_802F5C2C[], field_802F5C58[];
extern int field_802F5BF4[];
extern short view_limits_locked;

void earth_reposition_and_restart_platforms(void)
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
    if (floor_fall_x < -0x3BF00) {
        player_actor->x = -0x240000;
        controller_remove_masked(0x53, 0xFFFF);
        g_current_controller->args[6] = (u32)field_802F5C2C;
        g_current_controller->args[7] = 0;
        controller_clone_alloc(0x53, earth_cycle_wall_spikes);
        g_current_controller->args[6] = (u32)field_802F5C58;
        g_current_controller->args[7] = 60;
        controller_clone_alloc(0x53, earth_cycle_wall_spikes);
    } else {
        player_actor->x = -0x228000;
    }
    trigger_window.x_mode = 1;
    floor_fall_x = -0x2FE00;
    view_position[0] = trigger_window.min_x = trigger_window.max_x = player_actor->previous_x = player_actor->x;
    view_position[1] = trigger_window.min_y = trigger_window.max_y = scene_floors[20].y * 256 - view_height_above_floor;
    player_actor->y = player_actor->previous_y = -100000;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(player_actor, 0xD, 0xD, 0xD, 1, -1);
    fighter_land_vertical_jump();
    view_limits_locked = 0;
    g_current_controller->args[6] = (u32)field_802F5BF4;
    controller_clone_alloc(0x15, earth_run_pillar);
    action_exit(player_actor);
}
