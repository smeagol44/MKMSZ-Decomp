#include "action_calls.h"
#include "trigger_switch.h"

extern int field_8009A8E4, field_80111E44[2];
extern int D_802F5E30;
extern int D_802F5E34;
extern void fighter_land_vertical_jump(void);
extern void earth_run_pillar(void), earth_cycle_wall_spikes(void);
extern void controller_remove_masked(u16, u16);
extern short field_802F5C2C[], field_802F5C58[];
extern int field_802F5BF4[];
extern short field_8009FBE8;

void earth_reposition_and_restart_platforms(void)
{
    int d;
    while (player_actor->y < D_802F5E34 + 100000) {
        d = ((int)player_actor->velocity_x >> 7) + ((int)player_actor->velocity_x >> 8);
        if ((d > 0 && player_actor->x + d > D_802F5E30) || (d < 0 && player_actor->x + d < D_802F5E30)) {
            player_actor->x = D_802F5E30;
            player_actor->velocity_x = 0;
        }
        animation_rate_advance();
        controller_wait(1);
    }
    if (D_802F5E30 < -0x3BF00) {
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
    D_802F5E30 = -0x2FE00;
    field_80111E44[0] = trigger_window.min_x = trigger_window.max_x = player_actor->previous_x = player_actor->x;
    field_80111E44[1] = trigger_window.min_y = trigger_window.max_y = scene_floors[20].y * 256 - field_8009A8E4;
    player_actor->y = player_actor->previous_y = -100000;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(player_actor, 0xD, 0xD, 0xD, 1, -1);
    fighter_land_vertical_jump();
    field_8009FBE8 = 0;
    g_current_controller->args[6] = (u32)field_802F5BF4;
    controller_clone_alloc(0x15, earth_run_pillar);
    action_exit(player_actor);
}
