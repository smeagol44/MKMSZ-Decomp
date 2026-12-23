/* Earth: moving parts of the stage. */
#include "trigger_switch.h"
#include "actors.h"
#include "action_calls.h"
#include "scene_trigger.h"

enum { VELOCITY_STEP = 0x1400, VELOCITY_LIMIT = 0xC800, UPDATE_TICKS = 2 };
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern void controller_remove_masked(u16, u16);
extern byte input_map_empty[];
extern int gameplay_hold;
extern int trigger_window_words;
extern byte *player_package;
extern int scene_advance_frame(int id);
extern int scene_reverse_frame(int id);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_world_x(int x);
extern void enemy_command_interpret(void);
extern u16 g_stage_selector;
extern void pickup_action(void);
extern void pickup_presentation_spawn(void);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern Trigger *scene_trigger;
extern u32 stage_awards;
typedef struct {
    byte pad0[0x18];
    int frame[8];
    short flags, count;
    int *frames;
    int color_source, index;
} Region;
typedef struct {
    int x, y;
    byte pad8[0x34];
} Record3C;
extern Region *scene_objects;
extern Record3C *scene_blocks;
/* Reusing offset first for the address of the stream word retains the
 * second base read at offset zero. The resulting offset gates motion. */
#define PLAYER_STREAM(pos, rate) \
    offset = (int)(player_package + pos); \
    offset = *(int *)offset; \
    g_player_controller->animation_period = rate; \
    g_player_controller->timer = 1; \
    g_player_controller->stream = player_package + offset
extern int view_height_above_floor;
extern int view_position[2];
extern int floor_fall_x;
extern int floor_fall_y;
extern void fighter_land_vertical_jump(void);
extern void earth_player_guide_floor_51(void);
extern byte input_map_attached[];
extern short view_limits_locked;
extern int field_802F5E2C;
extern void earth_run_pillar(void);
extern void earth_cycle_wall_spikes(void);
extern short field_802F5C2C[];
extern short field_802F5C58[];
extern int field_802F5BF4[];
typedef struct {
    int x, y;
    byte pad8[8];
    short left;
    byte pad12[6];
    short right;
    byte pad1A[0x9E];
} Room;
extern short collapsing_floor_ids[];
extern byte scene_floor_active[];
extern byte field_802F5E20[];
struct Img;
extern void index_texture_frames(struct Img **);
extern void queue_texture_frame(byte *);
extern void camera_shake_single_tick(void);
extern int earth_find_near_collapsing_floor(void);
extern void earth_reposition_from_floor_pair(void);
extern void earth_reposition_and_restart_platforms(void);
extern void earth_reposition_from_floor_24(void);
extern void earth_player_floor_drop(void);
#define SHAKE() \
    g_current_controller->args[6] = 3; \
    g_current_controller->args[7] = 1; \
    controller_clone_alloc(0x15, camera_shake_single_tick)
#define ROOM scene_floors[id]
#define X (player_actor->x >> 8)
#define WAIT_FOR_ACTION() \
    while (floor_fall_x) \
        controller_wait(1)

/* Shared with the resident Earth boss decisions. The slot 6 mechanism
 * moves this floor with the four regions and three solid blocks. */
int earth_player_near_lift_y(void)
{
    int y = player_actor->y >> 8;
    int floor_y = scene_floors[11].y;
    return (y - floor_y < 0 ? floor_y - y : y - floor_y) < 100;
}

/* Earth 802EF3F0 passes its file 30 slot 6 actor in the inherited
 * +6E0 word. The parent stops this child when releasing the actor. */
void earth_oscillate_slot6_velocity(void)
{
    g_current_controller->actor->velocity_y = 0;
    g_current_controller->actor->acceleration_y = VELOCITY_STEP;
    for (;;) {
        g_current_controller->actor->velocity_y += g_current_controller->actor->acceleration_y;
        if (ABS((int)g_current_controller->actor->velocity_y) == VELOCITY_LIMIT)
            g_current_controller->actor->acceleration_y = -g_current_controller->actor->acceleration_y;
        controller_wait(UPDATE_TICKS);
    }
}

void earth_open_first_award_gate(void)
{
    int offset, i, frame, saved4;

    scene_objects[0x390].index = 0;
    scene_advance_frame(0x390);
    while (!(stage_awards & 1))
        controller_wait(2);
    gameplay_hold = 1;
    g_player_controller->request = 0x16;
    install_action(g_player_controller, pickup_action);
    special_lock = 1;
    offset = 0;
    actor_set_input_map(player_actor, (int)input_map_empty);
    controller_remove_masked(0x53, 0xFFFF);
    controller_remove_masked(0x70, 0xFFFF);
    saved4 = scene_blocks[14].y;
    i = 1;
    sfx_play_panned(0xCA, 0, sfx_pan_at_world_x(scene_objects[0x390].frame[5]));
    for (; i < scene_objects[0x390].count - 1; i++) {
        frame = scene_advance_frame(0x390);
        if (frame < 21)
            scene_blocks[14].x += 10;
        if (frame == 21) {
            scene_blocks[14].x -= 200;
            scene_blocks[14].y -= 287;
        }
        if (((frame >= 6) & !offset) && g_player_controller->action == 0x303) {
            if (player_actor->render & 0x10) {
                PLAYER_STREAM(0xC, 1);
                controller_wait(8);
            }
            PLAYER_STREAM(4, 3);
            player_set_horizontal_velocity((byte *)player_actor, 0x2ECC0);
        }
        if (player_actor->x > 0x48DFF) {
            PLAYER_STREAM(0, 3);
            player_set_horizontal_velocity((byte *)player_actor, 0);
        }
        controller_wait(4);
    }
    if (player_actor->velocity_x) {
        while (player_actor->x <= 0x48DFF)
            controller_wait(2);
        PLAYER_STREAM(0, 3);
        player_set_horizontal_velocity((byte *)player_actor, 0);
    }
    scene_blocks[14].x = 0x370;
    scene_blocks[14].y = saved4;
    scene_objects[0x54].flags = scene_objects[0x391].flags + 1;
    sfx_play_panned(0xCA, 0, sfx_pan_at_world_x(scene_objects[0x390].frame[5]));
    for (i = 1; i < scene_objects[0x390].count - 1; i++) {
        scene_reverse_frame(0x390);
        controller_wait(4);
    }
    special_lock = 0;
    gameplay_hold = 0;
    scene_trigger[16].active = 1;
    controller_clone_alloc(0x70, enemy_command_interpret);
    g_stage_selector = 3;
    controller_clone_alloc(0x15, pickup_presentation_spawn);
    trigger_window_words = 0;
    scene_trigger[1].active = 1;
    controller_exit_current();
}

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

void earth_cycle_floor_transition_frames(void)
{
    /* Earth texture group 1 passes exactly six frames. */
    struct Img *frames[6];
    int id, i, left, right;

    index_texture_frames(frames);
    queue_texture_frame((byte *)frames[0]);
    for (;;) {
        while (!*(short *)field_802F5E20 || !(id = earth_find_near_collapsing_floor()) ||
               controller_find_masked(2, 0xFFFF))
            controller_wait(1);
        SHAKE();
        sfx_play_panned(0xA5, 0, sfx_pan_at_world_x(ROOM.x));
        controller_wait(60);
        if ((i = earth_find_near_collapsing_floor()) != 0)
            id = i;
        sfx_play_panned(0xA6, 0, sfx_pan_at_world_x(ROOM.x));
        for (i = 1; i < 5; i++) {
            queue_texture_frame((byte *)frames[i]);
            controller_wait(10);
        }
        queue_texture_frame((byte *)frames[5]);
        if (g_player_controller->action == 0x502)
            controller_exit_current();
        for (i = 0; collapsing_floor_ids[i]; i++)
            scene_floor_active[collapsing_floor_ids[i]] = 0;
        field_802F5E2C = 0;
        for (i = 0; i < 240 || field_802F5E2C; i++) {
            if (g_player_controller->action == 0x502)
                controller_exit_current();
            if (controller_find_masked(2, 0xFFFF))
                break;
            id = earth_find_near_collapsing_floor();
            if (id) {
                left = ROOM.x + ROOM.left;
                right = ROOM.x + ROOM.right;
                if (ROOM.y < (player_actor->y >> 8) &&
                    ((ROOM.y < (player_actor->previous_y >> 8) && X > left - 10 && X < right + 10) ||
                     (X > left && X < right))) {
                    if ((actor_left_fixed(player_actor) >> 8) < left) {
                        if ((int)player_actor->velocity_x <= 0x2ECC0)
                            player_actor->velocity_x = 0x2ECC0;
                    } else if ((actor_right_fixed(player_actor) >> 8) > right) {
                        if ((int)player_actor->velocity_x >= -0x2ECC0)
                            player_actor->velocity_x = -0x2ECC0;
                    } else {
                        player_actor->velocity_x = 0;
                    }
                    trigger_window.y_mode = 1;
                    view_limits_locked = 1;
                    trigger_window.y = trigger_window.min_y = trigger_window.max_y = ROOM.y * 256 - view_height_above_floor;
                    floor_fall_x = (left + right) * 128;
                    floor_fall_y = ROOM.y * 256;
                    actor_set_input_map(player_actor, (int)input_map_empty);
                    special_lock = 1;
                    if ((id == 30) | (id == 51)) {
                        install_action(g_player_controller, earth_reposition_from_floor_pair);
                        WAIT_FOR_ACTION();
                        i = 240;
                    } else if (id == 45 || id == 46) {
                        install_action(g_player_controller, earth_reposition_and_restart_platforms);
                        WAIT_FOR_ACTION();
                        controller_wait(30);
                        i = 240;
                    } else if (id == 24) {
                        install_action(g_player_controller, earth_reposition_from_floor_24);
                        WAIT_FOR_ACTION();
                        controller_wait(30);
                        i = 240;
                    } else {
                        install_action(g_player_controller, earth_player_floor_drop);
                        controller_exit_current();
                    }
                }
            }
            controller_wait(1);
        }
        if (ABS(X - scene_floors[30].x) < 210) {
            SHAKE();
            sfx_play_panned(0xA6, 0, sfx_pan_at_world_x(scene_floors[30].x));
        } else if ((id = earth_find_near_collapsing_floor()) != 0) {
            SHAKE();
            sfx_play_panned(0xA6, 0, sfx_pan_at_world_x(ROOM.x));
        }
        for (i = 0; collapsing_floor_ids[i]; i++)
            scene_floor_active[collapsing_floor_ids[i]] = 1;
        for (i = 5; i >= 0; i--) {
            queue_texture_frame((byte *)frames[i]);
            controller_wait(10);
        }
        controller_wait(180);
    }
}
