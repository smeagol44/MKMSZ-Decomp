/* Earth: fall triggers and where the player returns. */
#include "actors.h"
#include "stage_fall.h"
#include "scene_trigger.h"
#include "stage_storage.h"
#include "action_calls.h"

extern Trigger *scene_trigger;
extern int earth_802F5DD4;
extern short D_802F5E12;
typedef struct {
    int x, y;
    byte pad8[0xB0];
} Room;
extern Room *scene_floors;
extern short collapsing_floor_ids[];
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

int earth_find_near_collapsing_floor(void)
{
    int best = 0;
    int limit = 0x24A;
    int i, d;
    for (i = 0; collapsing_floor_ids[i] != 0; i++) {
        d = (player_actor->x >> 8) - scene_floors[collapsing_floor_ids[i]].x;
        if (d < 0)
            d = scene_floors[collapsing_floor_ids[i]].x - (player_actor->x >> 8);
        if (d < limit &&
            (((player_actor->y >> 8) - scene_floors[collapsing_floor_ids[i]].y) < 0
                 ? (scene_floors[collapsing_floor_ids[i]].y - (player_actor->y >> 8))
                 : ((player_actor->y >> 8) - scene_floors[collapsing_floor_ids[i]].y)) < 200) {
            best = collapsing_floor_ids[i];
            limit = d;
        }
    }
    return best;
}

void earth_check_fall_trigger(int mode)
{
    if (earth_802F5DD4 == 0)
        earth_802F5DD4 = game_clock - 4;
    if (g_player_controller->rope_attached == 0 && g_player_controller->airborne_ticks != 0 &&
        g_player_controller->saved_entry != player_fall_transition) {
        if (mode >= FALL_ALTERNATE_MODE && D_802F5E12 < FALL_LONG_STREAK) {
            if (game_clock - earth_802F5DD4 < FALL_STREAK_GAP)
                D_802F5E12++;
            else
                D_802F5E12 = 0;
            earth_802F5DD4 = game_clock;
            return;
        }
        if (mode < FALL_ALTERNATE_MODE)
            mode = FALL_ALTERNATE_MODE;
        player_actor->velocity_x = 0;
        g_player_controller->args[6] = mode;
        g_player_controller->saved_entry = player_fall_transition;
        install_action(g_player_controller, player_fall_transition);
        D_802F5E12 = 0;
        earth_802F5DD4 = game_clock - 4;
        scene_trigger[13].active = 0;
        scene_trigger[7].active = 0;
    }
}
