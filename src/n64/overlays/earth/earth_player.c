/* Earth: player poses and movement special to this stage. */
#include "action_calls.h"
#include "actors.h"

extern void fighter_land_vertical_jump(void);
extern void fighter_land_directional_jump(void);
extern void controller_wait(int ticks);
extern byte *animation_select_stream(u16 bank, short index);
extern int animation_advance(byte *);
extern void actor_clear_motion(Actor *a);
extern void animation_rate_advance(void);
extern void fighter_loop_idle(void);
typedef struct {
    int x, y;
    byte pad8[8];
    short left;
    byte pad12[6];
    short right;
    byte pad1A[0x9E];
} Room;
extern Room *scene_floors;
extern int floor_fall_x;
extern byte input_map_empty[];
extern void actor_set_input_map(Actor *, int);

void earth_player_hold_idle(void)
{
    actor_clear_motion(g_current_controller->actor);
    fighter_loop_idle();
    for (;;) {
        controller_wait(1);
        animation_rate_advance();
    }
}

void earth_player_pose_on_pillar(void)
{
    if (g_current_controller->args[6] == 1) {
        animation_select_stream(0, 4);
        animation_advance((byte *)g_current_controller->actor);
    }
    if (g_current_controller->args[6] == 2) {
        animation_select_stream(0, 4);
        g_current_controller->stream += 8;
        animation_advance((byte *)player_actor);
    }
    if (g_current_controller->args[6] == 3) {
        animation_select_stream(0, 4);
        g_current_controller->stream += 4;
        animation_advance((byte *)player_actor);
    }
    for (;;)
        controller_wait(0x3C);
}

void earth_player_land_on_pillar(void)
{
    g_player_controller->airborne_ticks = 0;
    if (g_player_controller->action == 0x308)
{
        fighter_land_directional_jump();
    } else {
        fighter_land_vertical_jump();
    }
    action_exit(player_actor);
}

void earth_player_guide_floor_51(void)
{
    int left = scene_floors[51].x + scene_floors[51].left;
    int right = scene_floors[51].x + scene_floors[51].right;
    if (scene_floors[51].y < player_actor->y >> 8)
        floor_fall_x = 0;
    if (player_actor->y >= scene_floors[51].y + 100000)
        g_player_controller->airborne_ticks = 0;
    if (player_actor->y >= scene_floors[51].y + 30000) {
        actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
        if (actor_left_fixed(player_actor) >> 8 < left) {
            if ((int)player_actor->velocity_x <= 0xBB300)
                player_actor->velocity_x = 0xBB300;
        } else if (actor_right_fixed(player_actor) >> 8 > right) {
            if ((int)player_actor->velocity_x >= -0xBB300)
                player_actor->velocity_x = -0xBB300;
        } else
            player_actor->velocity_x = 0;
    }
}
