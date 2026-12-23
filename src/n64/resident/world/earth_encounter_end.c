#include "action_calls.h"
#include "encounter_pose.h"
#include "experience.h"
#include "trigger_switch.h"
#include "resource_calls.h"
#include "stage_sound.h"
#include "stage_storage.h"

extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern int earth_boss_active, view_height_above_floor, field_8009F714;
extern byte input_map_empty[], field_800C2402, music_track_params[], decode_memory[];
extern short view_limits_locked, loading_text_active;
extern Controller *earth_boss, *boss_controller;
extern int gameplay_hold, trigger_window_words[], trigger_window_fade_step, trigger_window_x_mode[];
extern int trigger_window_y_mode, view_position_y;
extern byte *field_801AE470, *earth_boss_file;
extern Actor *encounter_actor;
extern int field_802E7270;
extern void draw_load_wait_text(void), camera_shake_single_tick(void);
extern void earth_boss_setup_stub_a(int, int), earth_boss_setup_stub_b(int), sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_play_poses_forward(void), scene_select_pose_stream(byte *, int), run_encounter_effect_sequence(void);
extern int wess_event_status(int);
extern void wess_play_tagged_event_with_params(int, int, int), wess_stop_tag(int);
extern void overlay_target_802EF0AC(void);
extern int raw_file_load(int, void *);
extern int view_scale;
extern byte field_800A4C98[], field_802C1193[];

#define SWAP32(x) (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | ((x) << 24))

void finish_earth_encounter(void)
{
    int repeats = 2;
    int frame;
    u32 *stream, word;
    wess_stop_tag(1);
    wess_play_tagged_event_with_params(0x220, 1, (int)music_track_params);
    gameplay_hold = 1;
    actor_set_input_map(player_actor, (int)input_map_empty);
    earth_boss->action = 0x503;
    special_lock = 1;
    sfx_play_panned(0x14, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    sfx_play_panned(0xAE, 6, sfx_pan_at_fixed_x(encounter_actor->x));
    scene_select_pose_stream(earth_boss_file, 20);
    view_limits_locked = 1;
    earth_boss_pose->frame = 0;
    stream = (u32 *)g_current_controller->stream;
    trigger_window.x_mode = 1;
    trigger_window.max_x = trigger_window.min_x = encounter_actor->x +
        (encounter_actor->render & 0x10 ? 0xC800 : -0xC800);
    if (view_scale != 0x200) {
        trigger_window_y_mode = 1;
        view_position_y = 0xE6C00;
        trigger_window_max_y = 0xE6C00;
        trigger_window_min_y = 0xE6C00;
        view_height_above_floor = 0x9400;
        view_scale = 0x200;
    } else {
        trigger_window_fade_step = 8;
        trigger_window_words[0] = 0;
    }
    do {
        frame = encounter_pose_step_forward();
        if (frame == 38 && --repeats)
            earth_boss_pose->frame = 10;
        if ((frame == 66) | (frame == 69)) {
            g_current_controller->args[6] = 2;
            g_current_controller->actor = (Actor *)1;
            g_current_controller->args[7] = 3;
            controller_clone_alloc(0x15, camera_shake_single_tick);
            D_802C1188.trigger.flags = TRACK_PARAM_CONTROL15;
            D_802C1188.trigger.control15 = 1;
            sfx_play_tagged(0xBB, 0, sfx_pan_at_fixed_x(encounter_actor->x), &D_802C1188.trigger);
            D_802C1188.trigger.flags = TRACK_PARAM_CONTROL15;
            /* The second write uses the same message byte via a direct address. */
            field_802C1193[0] = 1;
            sfx_play_tagged(0xBA, 0, sfx_pan_at_fixed_x(encounter_actor->x), &D_802C1188.trigger);
            g_current_controller->args[6] = frame;
            g_current_controller->actor = encounter_actor;
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(SWAP32(word) - 1));
    field_800C2402 = 13;
    g_current_controller->arg0 = (int)field_800A4C98;
    controller_clone_alloc(0x15, run_encounter_effect_sequence);
    award_scaled_experience(earth_boss, 100);
    boss_controller = 0;
    earth_boss_active = 0;
    controller_wait(80);
    earth_boss_pose->frame = 0;
    scene_select_pose_stream(earth_boss_file, 21);
    scene_play_poses_forward();
    actor_list_remove(encounter_actor, &active_actors);
    view_limits_locked = 0;
    trigger_window_x_mode[0] = 0;
    trigger_window_words[0] = 0;
    while (wess_event_status(0x1D7) == 3)
        controller_wait(2);
    field_8009F714 = 4;
    wess_stop_tag(1);
    wess_play_tagged_event_with_params(0x21E, 1, (int)music_track_params);
    controller_clone_alloc(0x15, draw_load_wait_text);
    controller_wait(4);
    arena_rewind((u32)earth_boss_file);
    earth_boss_setup_stub_b(9);
    earth_boss_setup_stub_a(8, field_802E7270);
    field_801AE470 = (byte *)arena_bump_alloc(file_unpacked_size(0x88));
    raw_file_load(0x88, field_801AE470);
    decode_buffer = decode_memory;
    loading_text_active = 0;
    gameplay_hold = 0;
    overlay_target_802EF0AC();
    trigger_window_fade_step = 0x40;
    controller_exit_current();
}
