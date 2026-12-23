#include "action_calls.h"
#include "earth_regions.h"
#include "target_access.h"
#include "trigger_switch.h"
extern int floor_fall_x, floor_fall_y;
/* Same address as field_802F5BF4. The separate label preserves the
 * second rematerialization of the address on the redirect path. */
extern int D_802F5BF4[];
extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);
extern void actor_remove_attachments(void);
extern void controller_remove_masked(u16, u16);
extern short earth_802F5E22;
extern void earth_start_flying_monk_encounter(void), enemy_command_interpret(void);
extern int view_height_above_floor, gameplay_hold;
extern u32 field_8009A8EC;
extern byte input_map_empty[], scene_floor_active[];
extern short view_limits_locked;
extern int camera_origin[2], view_position[3];
extern int front_layer;
extern int field_802F5AC4[], field_802F5BBC[], field_802F5BF4[];
extern int field_802F5E40;
extern void fighter_land_vertical_jump(void);
extern short g_stage_selector;
extern void earth_wait_forever(void), pickup_presentation_spawn(void);
extern Trigger *scene_trigger;

#define SELF g_current_controller
#define PAIR (record == field_802F5BBC || record == field_802F5BF4)
#define SPEED ((int)player_actor->velocity_x)
#define MAGNITUDE(v) ((int)(v) >= 0 ? (int)(v) : (int)(0u - (u32)(v)))
#define DELTA(a, b) ((int)((u32)(a) - (u32)(b)))
#define X (player_actor->x >> 8)
#define DISTANCE(a, b) ((a) - (b) >= 0 ? (a) - (b) : (b) - (a))
#define BOTTOM actor_bottom_fixed(player_actor)
#define HEIGHT (DELTA(SELF->args[0], BOTTOM) < 0 ? DELTA(BOTTOM, SELF->args[0]) : DELTA(SELF->args[0], BOTTOM))

void earth_player_platform_launch(void)
{
    int *record = (int *)SELF->args[6];
    int center, target, limit;
    register int delta __asm__("$4");
    Actor *steered;
    u32 facing;
    Controller *child;
    Actor *player;
    Controller *controller;

    /* Word 11 singles out 802F5A4C among the four player launch records. */
    if (record[11]) {
        controller_remove_masked(0x53, 0xFFFF);
        if (!earth_802F5E22)
            gameplay_hold = 1;
        controller_clone_alloc(0x15, earth_start_flying_monk_encounter);
    }
    if (record == field_802F5AC4)
        scene_trigger[8].arg2 = 0;
    if (record == field_802F5BF4) {
        trigger_window.x_mode = 1;
        view_position[0] = trigger_window.min_x = trigger_window.max_x = -0x228000;
        trigger_window.y_mode = 1;
        view_limits_locked = 1;
        view_position[1] = trigger_window.min_y = trigger_window.max_y =
            scene_floors[20].y * 256 - view_height_above_floor;
    }
    center = scene_objects[record[3]].x;
    camera_origin[0] = record[12];
    actor_set_input_map(SELF->actor, (int)input_map_empty);
    special_lock = 1;
    actor_remove_attachments();
    SELF->actor->held_floor = 0;
    SELF->action = 0x30A;
    animation_select_stream(0, 0x16);
    SELF->stream += 4;
    animation_advance((byte *)SELF->actor);
    SELF->airborne_ticks = 1;
    player_actor->velocity_y = record[13];
    player_actor->acceleration_y = 0x7851;
    animation_rate_init(4);
    if (PAIR)
        player_actor->flags &= ~0x10;
    facing = field_8009A8EC;
    limit = 0x60000;
    for (;;) {
        controller_wait(1);
        /* Handle both bits in order, including both velocity clamps. */
        if (!PAIR) {
            if (facing != field_8009A8EC) {
                facing = field_8009A8EC;
                player_actor->render ^= 0x10;
            }
            if (!gameplay_hold && (*SELF->input & 0x8000)) {
                delta = -0x8000;
                steered = player_actor;
                steered->velocity_x += delta;
                steered->saved_velocity_x += delta;
                if (MAGNITUDE(SPEED) > limit)
                    player_actor->saved_velocity_x = player_actor->velocity_x = -limit;
            }
            if (!gameplay_hold && (*SELF->input & 0x2000)) {
                delta = 0x8000;
                steered = player_actor;
                steered->velocity_x += delta;
                steered->saved_velocity_x += delta;
                if (MAGNITUDE(SPEED) > limit)
                    player_actor->saved_velocity_x = player_actor->velocity_x = limit;
            }
        }
        target = floor_fall_x;
        if (target && (record == field_802F5BBC || record == D_802F5BF4) &&
            player_actor->y < -200000) {
            floor_fall_x = 0;
            trigger_window.y = trigger_window.min_y = trigger_window.max_y = floor_fall_y - view_height_above_floor;
            trigger_window.x = trigger_window.min_x = trigger_window.max_x =
                player_actor->x = player_actor->previous_x = target;
            player_actor->y = player_actor->previous_y = floor_fall_y + 100000;
            player_actor->velocity_y = -1200000;
        }
        if (record[11] && (DISTANCE(X, center) > 50 || field_802F5E40) &&
            player_actor->y > -80000) {
            scene_floor_active[record[1]] = 0;
            player_actor->flags |= 0x8000;
            actor_clear_motion(player_actor);
            SELF->airborne_ticks = 0;
            SELF->action = 0x502;
            SELF->health = 0;
            player_actor->y = -40000;
            gameplay_sfx_wrapper(0x1A, 0, sfx_pan_from_view());
            player_actor->layer = front_layer + 1;
            SELF->args[3] = 18;
            SELF->args[2] = player_actor->z;
            SELF->arg0 = actor_left_fixed(player_actor);
            SELF->arg1 = (struct Pickup *)actor_right_fixed(player_actor);
            SELF->args[0] = actor_top_fixed(player_actor);
            SELF->args[1] = SELF->args[0] + (HEIGHT >> 2);
            child = controller_clone_alloc(0x15, spawn_contact_burst);
            controller = g_player_controller;
            player = player_actor;
            /* 802F3598 is the install_action call delay slot. A zero
             * clone result still issues the store before action reset. */
            TARGET_DELAY_SLOT_AT(Actor *, child, 0x6E0) = player;
            install_action(controller, earth_wait_forever);
            for (;;)
                controller_wait(2);
        }
        animation_rate_advance();
        if (player_actor->y >= SELF->floor_y || !SELF->airborne_ticks)
            break;
    }
    player_actor->acceleration_y = 0;
    actor_clear_motion(player_actor);
    player_actor->y = SELF->floor_y < 30000 ? SELF->floor_y : player_actor->y;
    SELF->airborne_ticks = 0;
    fighter_land_vertical_jump();
    if (PAIR) {
        view_limits_locked = 0;
        if (record == field_802F5BF4) {
            controller_clone_alloc(0x70, enemy_command_interpret);
            g_stage_selector = 8;
            controller_clone_alloc(0x15, pickup_presentation_spawn);
        }
    }
    action_exit(player_actor);
}
