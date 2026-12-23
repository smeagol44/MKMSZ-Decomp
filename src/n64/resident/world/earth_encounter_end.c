#include "action_calls.h"
#include "encounter_pose.h"
#include "experience.h"
#include "trigger_switch.h"
#include "resource_calls.h"
#include "stage_sound.h"
#include "stage_storage.h"

extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern int field_8009A8D8, field_8009A8E4, field_8009F714;
extern byte field_8009F988[], field_800C2402, field_802C1870[], field_802C1C00[];
extern short field_8009FBE8, field_800C255A;
extern Controller *field_800C11CC, *field_801AE548;
extern int field_800EEC1C, field_80111E08[], field_80111E0C, field_80111E18[];
extern int field_80111E24, field_80111E48;
extern byte *field_801AE470, *field_802E829C;
extern Actor *field_802C1900;
extern int field_802E7270;
extern void draw_load_wait_text(void), camera_shake_single_tick(void);
extern void earth_boss_setup_stub_a(int, int), earth_boss_setup_stub_b(int), sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_play_poses_forward(void), scene_select_pose_stream(byte *, int), func_8006D388(void);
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
    wess_play_tagged_event_with_params(0x220, 1, (int)field_802C1870);
    field_800EEC1C = 1;
    actor_set_input_map(player_actor, (int)field_8009F988);
    field_800C11CC->action = 0x503;
    field_800BF308 = 1;
    sfx_play_panned(0x14, 0, sfx_pan_at_fixed_x(field_802C1900->x));
    sfx_play_panned(0xAE, 6, sfx_pan_at_fixed_x(field_802C1900->x));
    scene_select_pose_stream(field_802E829C, 20);
    field_8009FBE8 = 1;
    field_8010BCA0->frame = 0;
    stream = (u32 *)g_current_controller->stream;
    trigger_window.x_mode = 1;
    trigger_window.max_x = trigger_window.min_x = field_802C1900->x +
        (field_802C1900->render & 0x10 ? 0xC800 : -0xC800);
    if (view_scale != 0x200) {
        field_80111E24 = 1;
        field_80111E48 = 0xE6C00;
        field_80111E20 = 0xE6C00;
        field_80111E1C = 0xE6C00;
        field_8009A8E4 = 0x9400;
        view_scale = 0x200;
    } else {
        field_80111E0C = 8;
        field_80111E08[0] = 0;
    }
    do {
        frame = encounter_pose_step_forward();
        if (frame == 38 && --repeats)
            field_8010BCA0->frame = 10;
        if ((frame == 66) | (frame == 69)) {
            g_current_controller->args[6] = 2;
            g_current_controller->actor = (Actor *)1;
            g_current_controller->args[7] = 3;
            controller_clone_alloc(0x15, camera_shake_single_tick);
            D_802C1188.trigger.flags = TRACK_PARAM_CONTROL15;
            D_802C1188.trigger.control15 = 1;
            sfx_play_tagged(0xBB, 0, sfx_pan_at_fixed_x(field_802C1900->x), &D_802C1188.trigger);
            D_802C1188.trigger.flags = TRACK_PARAM_CONTROL15;
            /* The second write uses the same message byte via a direct address. */
            field_802C1193[0] = 1;
            sfx_play_tagged(0xBA, 0, sfx_pan_at_fixed_x(field_802C1900->x), &D_802C1188.trigger);
            g_current_controller->args[6] = frame;
            g_current_controller->actor = field_802C1900;
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(SWAP32(word) - 1));
    field_800C2402 = 13;
    g_current_controller->arg0 = (int)field_800A4C98;
    controller_clone_alloc(0x15, func_8006D388);
    award_scaled_experience(field_800C11CC, 100);
    field_801AE548 = 0;
    field_8009A8D8 = 0;
    controller_wait(80);
    field_8010BCA0->frame = 0;
    scene_select_pose_stream(field_802E829C, 21);
    scene_play_poses_forward();
    actor_list_remove(field_802C1900, &active_actors);
    field_8009FBE8 = 0;
    field_80111E18[0] = 0;
    field_80111E08[0] = 0;
    while (wess_event_status(0x1D7) == 3)
        controller_wait(2);
    field_8009F714 = 4;
    wess_stop_tag(1);
    wess_play_tagged_event_with_params(0x21E, 1, (int)field_802C1870);
    controller_clone_alloc(0x15, draw_load_wait_text);
    controller_wait(4);
    arena_rewind((u32)field_802E829C);
    earth_boss_setup_stub_b(9);
    earth_boss_setup_stub_a(8, field_802E7270);
    field_801AE470 = (byte *)arena_bump_alloc(file_unpacked_size(0x88));
    raw_file_load(0x88, field_801AE470);
    field_80112014 = field_802C1C00;
    field_800C255A = 0;
    field_800EEC1C = 0;
    overlay_target_802EF0AC();
    field_80111E0C = 0x40;
    controller_exit_current();
}
