#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"
#include "earth_regions.h"
#include "scene_block.h"

extern int actor_top_fixed(Actor *);
extern byte earth_802F5520;
extern int view_height_above_floor;
extern byte input_map_empty[];
extern byte scene_block_active[];
extern byte scene_floor_active[];
extern short view_limits_locked;
extern short field_800BF286;
extern short field_801114EC;
extern int gameplay_hold;
extern int view_position[2];
extern void transition_to_mapped_stage(void);
extern void camera_shake_single_tick(void);
extern int scene_advance_frame(int);
extern int scene_reverse_from_source(int, int);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_world_x(int);
extern void wess_stop_tag(int);
extern void pickup_action(void);
extern u16 g_stage_selector;
extern u16 pickup_state;
extern Trigger *scene_trigger;
extern u32 stage_awards;
extern void earth_boss_lift_cycle(void);
extern void earth_cycle_wall_spikes(void);
extern StageSound field_80111EB8;
extern short field_802F5974[];
extern short field_802F5C2C[];
extern short field_802F5C58[];
extern int field_802F5E40;
#define START_PAIR() \
    g_current_controller->args[6] = (u32)field_802F5C2C; \
    g_current_controller->args[7] = 0; \
    controller_clone_alloc(0x53, earth_cycle_wall_spikes); \
    g_current_controller->args[6] = (u32)field_802F5C58; \
    g_current_controller->args[7] = 60; \
    controller_clone_alloc(0x53, earth_cycle_wall_spikes)
#define START_SOUND(n) \
    field_80111EB8.trigger.flags = 0; \
    sfx_play_tagged(0xA7, 10, sfx_pan_at_world_x(scene_objects[n].x), &field_80111EB8.trigger)
#define UPDATE_SOUND(n) \
    field_80111EB8.trigger.pan = sfx_pan_at_world_x(scene_objects[n].x); \
    wess_queue_tag_update(10, &field_80111EB8)
#define END_SOUND(n) \
    wess_stop_tag(10); \
    sfx_play_panned(0xA8, 0, sfx_pan_at_world_x(scene_objects[n].x)); \
    g_current_controller->args[6] = 1; \
    g_current_controller->args[7] = 2; \
    controller_clone_alloc(0x15, camera_shake_single_tick)

void earth_run_later_lift_sequence(void)
{
    int i, j, oldX, oldY, top, raised;

    if ((short)g_stage_selector >= 5) {
        scene_objects[0x40A].frame = 0;
        scene_objects[0x40A].initial_x = scene_objects[0x40A].x;
        scene_objects[0x40A].initial_y = scene_objects[0x40A].y;
        scene_objects[0x40A].initial_z = scene_objects[0x40A].z;
        scene_reverse_from_source(0x40A, 0x390);
        scene_blocks[32].y = 0xDE1;
        scene_trigger[12].active = 1;
        raised = (signed char)earth_802F5520;
        if (!raised)
            controller_clone_alloc(0x15, earth_boss_lift_cycle);
    }
    if ((short)g_stage_selector >= 6) {
        scene_objects[0xD2].y -= 15;
        scene_objects[0xDC].y -= 15;
        START_PAIR();
        for (i = 0; i < 15; i++) {
            for (j = 0; j < 4; j++)
                scene_advance_frame(field_802F5974[j]);
        }
        scene_trigger[11].active = 1;
        scene_block_active[0x13] = 0;
        scene_floor_active[0x29] = 1;
        scene_objects[0x394].y = -0xE80;
        scene_objects[0x395].y = -0xE80;
        scene_objects[0xD2].y -= 5000;
        scene_objects[0xDC].y -= 5000;
        field_802F5E40 = 0;
        scene_blocks[35].y -= 5000;
    } else {
        scene_objects[0xD2].y -= 15;
        scene_objects[0xDC].y -= 15;
        while (!(stage_awards & 2))
            controller_wait(2);
        controller_wait(6);
        pickup_state = 0;
        g_stage_selector = 6;
        START_PAIR();
        gameplay_hold = 1;
        actor_set_input_map(player_actor, (int)input_map_empty);
        special_lock = 1;
        controller_wait(30);
        trigger_window.x_mode = 1;
        oldX = view_position[0];
        view_limits_locked = 1;
        view_position[0] = trigger_window.max_x = trigger_window.min_x = scene_trigger[11].x * 256;
        trigger_window.y_mode = 1;
        oldY = view_position[1];
        view_position[1] = trigger_window.min_y = trigger_window.max_y = scene_floors[14].y * 256 - view_height_above_floor;
        g_player_controller->request = 0;
        install_action(g_player_controller, pickup_action);
        controller_wait(60);
        sfx_play_panned(0xCB, 0, 0x3F);
        for (i = 0; i < 15; i++) {
            for (j = 0; j < 4; j++)
                scene_advance_frame(field_802F5974[j]);
            controller_wait(4);
        }
        controller_wait(60);
        field_800BF286 = 1;
        field_801114EC = 1;
        field_802F5E40 = 0;
        view_limits_locked = 0;
        gameplay_hold = 0;
        scene_trigger[11].active = 1;
        trigger_window.x_mode = 1;
        view_position[0] = trigger_window.max_x = trigger_window.min_x = oldX;
        trigger_window.y_mode = 1;
        view_position[1] = trigger_window.min_y = trigger_window.max_y = oldY;
        controller_wait(120);
        scene_floor_active[0x29] = 1;
        scene_block_active[0x13] = 0;
        scene_objects[0x394].y = -0xE80;
        scene_objects[0x395].y = -0xE80;
        START_SOUND(0xD2);
        for (i = 0; i < 1000; i++) {
            scene_objects[0xD2].y -= 5;
            scene_objects[0xDC].y -= 5;
            scene_blocks[35].y -= 5;
            UPDATE_SOUND(0xD2);
            if (!g_player_controller->rope_attached &&
                player_actor->x < (scene_objects[0xD2].x + 0xAE) * 256 &&
                player_actor->x > (scene_objects[0xD2].x - 0xAE) * 256) {
                top = (actor_top_fixed(player_actor) >> 8) - player_actor->body_height * 2;
                if (top < scene_objects[0xD2].y + 0x67) {
                    int delta = top - 0x67;
                    player_actor->previous_y = player_actor->y;
                    player_actor->y += scene_objects[0xD2].y - delta;
                    if ((int)player_actor->velocity_y < 0)
                        player_actor->velocity_y = 0;
                }
            }
            controller_wait(2);
        }
        END_SOUND(0xD2);
    }
    while (!(stage_awards & 4))
        controller_wait(2);
    controller_wait(6);
    pickup_state = 0;
    sfx_play_panned(0xA9, 0, sfx_pan_at_world_x(scene_objects[0x394].x));
    START_SOUND(0x394);
    for (i = 0; i < 74; i++) {
        scene_objects[0x394].y += 5;
        scene_objects[0x395].y += 5;
        UPDATE_SOUND(0x394);
        controller_wait(1);
    }
    END_SOUND(0x394);
    scene_block_active[0x1E] = 0;
    while (g_player_controller->action != 0x303 ||
           (player_actor->x >> 8) < 0x1933 || (player_actor->y >> 8) != -0xD80)
        controller_wait(2);
    g_current_controller->arg0 = 1;
    transition_to_mapped_stage();
}
