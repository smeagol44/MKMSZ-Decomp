#include "resource_calls.h"
#include "encounter_pose.h"
#include "action_calls.h"
#include "experience.h"
#include "pickup.h"
/* Global code that touches overlay data only for the overlay of the current
 * stage: stage 4 is Prison and stage 8 is Bridge (config/pickups.tsv). */
extern Pickup prison_records[], bridge_records[];
extern byte bridge_802F221E, bridge_802F2224;
extern int bridge_802F1E64;
extern void prison_802ED57C(void), prison_802F1D34(void);
extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32), controller_remove_masked(u16, u16);
extern byte input_map_empty[], decode_memory[], *decode_buffer, field_800A4CF0[];
extern Controller *prison_bridge_boss, *boss_controller;
extern short loading_text_active, view_limits_locked;
/* Indexed views of two words of the 80111E08 block; GCC 2.7.2 then keeps the
 * original store order around the actor loads. */
extern int trigger_window_x_mode[], trigger_window_words[];
extern int gameplay_hold, trigger_window_fade_step, trigger_window_min_x[3], trigger_window_max_x,
    prison_bridge_boss_active, prison_bridge_boss_file, stage_id;
extern void *grunt_shot_file, *bridge_dropped_weapon_file;
extern u32 prison_dropped_weapon_file;
extern signed char field_800A0320;
extern byte field_800C2402;
extern Actor *encounter_actor;
extern u16 g_stage_selector;
extern void draw_load_wait_text(void), camera_shake_single_tick(void);
extern int raw_file_load(int, void *);
extern void scene_select_pose_stream(int, int), enemy_command_interpret(void), pickup_presentation_spawn(void);
extern void sfx_stop_descriptor(int), scene_play_poses_forward(void), run_encounter_effect_sequence(void);

void prison_bridge_boss_defeated(void)
{
    int x;
    void *buffer;
    award_scaled_experience(prison_bridge_boss, 100);
    gameplay_hold = 1;
    actor_set_input_map(player_actor, (int)input_map_empty);
    trigger_window_x_mode[0] = 1;
    x = encounter_actor->x;
    special_lock = 1;
    view_limits_locked = 1;
    trigger_window_fade_step = 8;
    trigger_window_words[0] = 0;
    trigger_window_min_x[0] = x;
    trigger_window_max_x = x;
    if (stage_id == 8) {
        bridge_802F1E64 = 0;
        sfx_stop_descriptor(0x211);
    }
    field_800C2402 = 12;
    prison_bridge_boss->action = 0x503;
    g_current_controller->arg0 = (int)field_800A4CF0;
    controller_clone_alloc(0x15, run_encounter_effect_sequence);
    while (field_800C2402) controller_wait(2);
    g_current_controller->args[6] = 1;
    g_current_controller->args[7] = 3;
    controller_clone_alloc(0x15, camera_shake_single_tick);
    gameplay_sfx_wrapper(0x229, 0, 0x3F);
    scene_select_pose_stream(prison_bridge_boss_file, 7);
    prison_bridge_boss_pose->frame = 0;
    scene_play_poses_forward();
    view_limits_locked = 0;
    trigger_window_x_mode[0] = 0;
    trigger_window_words[0] = 0;
    prison_bridge_boss_active = 0;
    if (stage_id == 4) {
        prison_records[2].parameter &= ~0x8000;
        prison_records[2].x = encounter_actor->x;
    }
    if (stage_id == 8) {
        switch (bridge_802F221E) {
        case 1:
            g_stage_selector = 4;
            bridge_802F2224 |= 1;
            gameplay_sfx_wrapper(0x3B, 0, 0);
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            bridge_records[1].parameter &= ~0x8000;
            bridge_records[1].x = encounter_actor->x;
            break;
        case 2:
            g_stage_selector = 6;
            bridge_802F2224 |= 2;
            gameplay_sfx_wrapper(0x3B, 0, 0);
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            bridge_records[3].parameter &= ~0x8000;
            bridge_records[3].x = encounter_actor->x;
            break;
        case 3:
            g_stage_selector = 8;
            bridge_802F2224 |= 4;
            gameplay_sfx_wrapper(0x3B, 0, 0);
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            bridge_records[2].parameter &= ~0x8000;
            bridge_records[2].x = encounter_actor->x;
            break;
        }
        controller_wait(180);
    }
    encounter_actor->flags |= 0x20;
    if (stage_id == 4) actor_list_remove(encounter_actor, &active_actors);
    scene_select_pose_stream(prison_bridge_boss_file, 0);
    prison_bridge_boss_pose->frame = 0;
    encounter_pose_step_forward();
    boss_controller = 0;
    controller_wait(4);
    controller_wait(60);
    arena_rewind(prison_bridge_boss_file);
    if (stage_id == 4) {
        decode_buffer = decode_memory;
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        prison_dropped_weapon_file = arena_bump_alloc(file_unpacked_size(0x90));
        raw_file_load(0x90, (void *)prison_dropped_weapon_file);
        buffer = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
        grunt_shot_file = buffer;
        raw_file_load(0x8E, buffer);
        prison_802ED57C();
        controller_clone_alloc(0x70, enemy_command_interpret);
        loading_text_active = 0;
        prison_802F1D34();
        g_stage_selector = 10;
    }
    if (stage_id == 8) {
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        buffer = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
        grunt_shot_file = buffer;
        raw_file_load(0x8E, buffer);
        buffer = (void *)arena_bump_alloc(file_unpacked_size(0x91));
        bridge_dropped_weapon_file = buffer;
        raw_file_load(0x91, buffer);
        controller_remove_masked(0x18, 0xFFFF);
        controller_clone_alloc(0x70, enemy_command_interpret);
        loading_text_active = 0;
    }
    field_800A0320 = 0;
    gameplay_hold = 0;
    trigger_window_fade_step = 0x40;
    controller_wait(4);
    controller_exit_current();
}
