#include "action_calls.h"
#include "trigger_switch.h"

extern int field_8009A8E4, field_80111E44[2];
extern int D_802F5E30;
extern int D_802F5E34;
extern void fighter_land_vertical_jump(void);
extern void earth_player_guide_floor_51(void);
extern byte field_8009F9B8[];
extern short field_8009FBE8;
extern int field_802F5E2C;

void earth_reposition_from_floor_pair(void)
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
    if (D_802F5E34) {
        trigger_window.x_mode = 1;
        field_80111E44[0] = player_actor->previous_x = player_actor->x = trigger_window.min_x = trigger_window.max_x = -0x1C8000;
        field_80111E44[1] = trigger_window.min_y = trigger_window.max_y = scene_floors[20].y * 256 - field_8009A8E4;
        player_actor->y = player_actor->previous_y = -100000;
        actor_set_input_map(player_actor, (int)field_8009F9B8);
        field_802F5E2C = 1;
        player_actor->velocity_y = 0;
        g_current_controller->args[4] = (u32)earth_player_guide_floor_51;
        actor_run_airborne_motion(player_actor, 0xD, 0xD, 0xD, 1, -1);
        if (player_actor->y < scene_floors[51].y + 100000) {
            fighter_land_vertical_jump();
            D_802F5E30 = 0;
            action_exit(player_actor);
            return;
        }
    }
    field_80111E44[0] = trigger_window.min_x = trigger_window.max_x = player_actor->previous_x = player_actor->x = 0xC0200;
    field_80111E44[1] = trigger_window.min_y = trigger_window.max_y = scene_floors[13].y * 256 - field_8009A8E4;
    player_actor->previous_y = player_actor->y = 0x120000;
    player_actor->velocity_x = 0;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0xD, 0xD, 0x7851, 4, -1);
    fighter_land_vertical_jump();
    D_802F5E30 = 0;
    field_8009FBE8 = 0;
    field_802F5E2C = 0;
    action_exit(player_actor);
}
