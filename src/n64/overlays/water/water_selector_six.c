#include "action_calls.h"
#include "scene_geometry.h"
#include "scene_playback.h"
#include "resource_calls.h"

extern int D_800BF2E0, D_801AE43C;
extern u32 arena_bump_alloc(u32 size);
extern int field_8009A630, field_8009FC00, field_8009FC10;
extern int field_800C11FC, field_800EEC1C;
extern Controller *field_801AE548;
extern int stage_lower_bound;
extern int *field_802C1790;
extern byte field_802C1870[];
extern int field_802E72C8;
extern byte *field_802E82B4;
extern void set_texture_render_mode(int slot, u32 mode);
extern u32 pointer_from_biased_index(short index, u32 base);
extern void launch_texture_groups(int);
extern void scene_play_frames_loop(void);
extern void watch_player_fall(void), boss_wait_for_defeat(void), sfx_stop_all(void), enemy_spawn(void);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern void water_scan_scene_triggers(void);
extern short g_stage_selector;
extern byte *pickup_resources;
extern int raw_file_load(int id, void *dst);
extern int view_divisor, view_scale;
extern byte field_800C2458[], field_801AE580[];
extern byte *field_8010BCF0, *field_802D0E38;

void water_setup_selector_six(void)
{
    Controller *controller;
    int i, value;
    byte *p;
    ScenePlayback *region;
    short index;
    u32 entry;

    field_800EEC1C = 0;
    field_800BF308 = 0;
    field_800C11FC = 0x80010000;
    stage_lower_bound = 0x7FFF0000;
    D_801AE43C = 0x7FFF0000;
    D_800BF2E0 = 0x80010000;
    view_divisor = 0x100;
    field_8009FC00 = 0x100;
    view_scale = 0x258;
    field_8009FC10 = 0x258;
    field_802E72C8 += 1U;
    pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x75));
    raw_file_load(0x75, pickup_resources);
    field_802D0E38 = (byte *)arena_bump_alloc(file_unpacked_size(0x98));
    raw_file_load(0x98, field_802D0E38);
    field_8010BCF0 = (byte *)arena_bump_alloc(file_unpacked_size(0x97));
    raw_file_load(0x97, field_8010BCF0);

    /* 80071B20 interprets +6E0 as a texture selector. */
    g_current_controller->arg1 = 0;
    g_current_controller->args[0] = 0xB;
    g_current_controller->args[2] = 3;
    g_current_controller->actor = (Actor *)0x21;
    g_current_controller->arg0 = 0;
    g_current_controller->args[1] = 0;
    g_current_controller->stream = 0;
    g_current_controller->args[6] = 0x14000;
    g_current_controller->args[7] = 0xC000;
    /* This is the first setup request. The selector transition bounds
     * prior occupancy here only. See docs/campaigns/omega/10/omega10-water.md. */
    controller = controller_clone_alloc(0x71, enemy_spawn);
    field_801AE548 = controller;
    controller->difficulty_bias = 1;
    if (*field_802C1790 > 0) {
        launch_texture_groups(0);
    }
    value = 1;
    p = field_800C2458;
    for (i = 255; i >= 0; --i)
        p[i] = value;
    value = 1;
    p = field_801AE580;
    for (i = 255; i >= 0; --i)
        p[i] = value;

    for (i = 0; i < field_8009A630; i++) {
        /* Keep the stride product first for GCC. Playback supplies the
         * frame count, geometry the first face of the same object. */
        region = (ScenePlayback *)((u32)i * sizeof(*region) + (u32)scene_objects);
        if (region->frame_count > 0) {
            if (g_stage_selector == 6) {
                index = ((SceneObject *)region)->faces[0].corners[0].value;
                entry = pointer_from_biased_index(index, (u32)field_802E82B4);
                set_texture_render_mode(((short *)entry)[1], 2);
            }
            g_current_controller->args[6] = i;
            controller_clone_alloc(0x15, scene_play_frames_loop);
        }
    }
    controller_clone_alloc(0x1E, water_scan_scene_triggers);
    sfx_stop_all();
    *(int *)field_802C1870 = 0x100;
    field_802C1870[11] = 1;
    wess_play_tagged_event_with_params(0x228, 1, (int)field_802C1870);
    controller_clone_alloc(0x15, watch_player_fall);
    controller_clone_alloc(0x50, boss_wait_for_defeat);
}
