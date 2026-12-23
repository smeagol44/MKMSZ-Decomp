#include "resource_calls.h"
#include "action_calls.h"
#include "trigger_switch.h"
#include "pickup.h"
#include "fire.h"
#include "moving_record.h"

extern int embedded_image_decode_dispatch(byte *p);
/* Fire passes the rounded width and the palette count as full words. */
extern int palette_acquire(byte *, short, short);
extern void rope_run_motion(void), run_particle_emitter(void), pickup_manager(void);
extern void launch_texture_groups(int), view_blend_process(void);
extern void fire_reset_pickups(void), fire_run_paired_effect_sequence(void), fire_run_bobbing_platform(void);
extern void fire_run_switch_platforms(void), fire_launch_award_motion(void), fire_scan_scene_triggers(void);
extern void fire_animate_jets_and_rods(void), fire_scan_player_walls(void), fire_scan_opponent_walls(void);
extern void fire_scan_player_jets(void), fire_scan_opponent_jets(void), fire_cycle_trigger_effects(void);
extern u32 arena_bump_alloc(u32);
extern int raw_file_load(int, void *);

extern int stage_setup_count, stage_max_x, stage_min_x, stage_min_y, view_divisor_default;
extern int fire_boss_route, *stage_texture_package, D_8009FBEC;
extern int field_802F18D4, field_802F18EC; /* cleared here, no other user in Fire */
extern short field_802F18F8, D_800A5F50;
extern u16 g_stage_selector;
extern u32 stage_awards;
extern byte *pickup_resources, *field_801AE578, *field_800C2560;
extern byte scene_block_active[], scene_floor_active[];
extern Pickup fire_records[];

#define START(id, n, state, data, step, type, slot) \
    g_current_controller->arg0 = (n); \
    g_current_controller->arg1 = (struct Pickup *)&(state); \
    g_current_controller->args[0] = (u32)(data); \
    g_current_controller->args[1] = (step); \
    g_current_controller->args[2] = (type); \
    g_current_controller->args[3] = (slot); \
    controller_clone_alloc(id, fire_run_bobbing_platform)

void fire_setup_stage_processes(void)
{
    int i, j;
    short palette;

    stage_min_y = 0x80100000;
    stage_lower_bound = 0x7FF00000;
    stage_max_x = 0x7FF00000;
    view_divisor_target = 0x100;
    view_divisor_default = 0x100;
    stage_min_x = 0x80100000;
    view_scale_target = 0x200;
    view_scale_default = 0x200;
    view_divisor_override = 0;
    view_divisor_duration = 0;
    view_scale_override = 0;
    view_scale_duration = 0;
    field_802F18F8 = 0;
    fire_boss_route = 0;
    fire_bob_offset_0 = -0x4FE;
    fire_bob_offset_1 = -0x1FE;
    fire_bob_offset_2 = -0x4FE;
    fire_switch_request_0 = 0;
    fire_switch_request_1 = 0;
    fire_switch_request_2 = 0;
    fire_gate_request = 0;
    if (!stage_setup_count) {
        g_stage_selector++;
        fire_reset_pickups();
    }
    stage_awards = 0;
    stage_setup_count++;
    pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x3C));
    raw_file_load(0x3C, pickup_resources);
    if (*stage_texture_package > 0)
        launch_texture_groups(0);
    for (i = 0; i < 256; i++)
        scene_block_active[i] = 1;
    for (i = 0; i < 256; i++)
        scene_floor_active[i] = 1;
    if (moving_record_count > 0) {
        byte *base = player_package;
        int *p = (int *)(base + *(int *)(base + 0xF88));
        int v = embedded_image_decode_dispatch(base + *p++);
        byte *q;

        init_texture_8bpp(v, (((short *)p)[0] + 3) & ~3, ((short *)p)[1], 0x10);
        q = player_package + p[2];
        /* Keep the full-word resource read through i, as in Wind. */
        i = *(volatile int *)q;
        palette_upload(q + 4, i, 0x8F, 0);
    }
    for (i = 0; i < moving_record_count; i++) {
        for (j = 0; j < 8; j++)
            moving_record_starts[i].parts[j] = moving_records[i].parts[j];
        moving_record_starts[i].flags = moving_records[i].flags;
        moving_record_starts[i].w = moving_records[i].w;
        moving_record_starts[i].active = moving_records[i].active;
        if (moving_records[i].active)
            moving_record_starts[i].active = 1;
        g_current_controller->args[6] = i;
        g_current_controller->args[7] = (u32)&moving_record_starts[i];
        controller_clone_alloc((u16)(i + 0x180), rope_run_motion);
    }
    field_802F18EC = 0;
    field_802F18D4 = 0;
    controller_clone_alloc(0x23, fire_run_paired_effect_sequence);
    palette = palette_acquire(pickup_resources + 0x24D4, 0x100, 0);
    fire_emitter_third.palette = palette;
    fire_emitter_second.palette = palette;
    fire_emitter_first.palette = palette;
    D_8009FBEC = 2;
    g_current_controller->arg0 = (int)&fire_emitter_first;
    controller_clone_alloc(0x16, run_particle_emitter);
    g_current_controller->arg0 = (int)&fire_emitter_second;
    controller_clone_alloc(0x17, run_particle_emitter);
    g_current_controller->arg0 = (int)&fire_emitter_third;
    controller_clone_alloc(0x18, run_particle_emitter);
    g_current_controller->arg0 = 19;
    g_current_controller->arg1 = fire_records;
    controller_clone_alloc(0x19, pickup_manager);
    START(0x1A, 15, fire_bob_offset_0, fire_bobbing_objects_0, -4, 0x24, 0);
    START(0x1B, 31, fire_bob_offset_1, fire_bobbing_objects_1,  4, 0x25, 1);
    START(0x1C, 16, fire_bob_offset_2, fire_bobbing_objects_2, -4, 0x26, 2);
    g_current_controller->arg0 = (int)fire_platform_lists;
    controller_clone_alloc(0x1D, fire_run_switch_platforms);
    g_current_controller->arg0 = (int)fire_gate_lists;
    controller_clone_alloc(0x1E, fire_launch_award_motion);
    controller_clone_alloc(0x1F, fire_scan_scene_triggers);
    controller_clone_alloc(0x20, view_blend_process);
    controller_clone_alloc(0x21, fire_animate_jets_and_rods);
    controller_clone_alloc(0x22, fire_scan_player_walls);
    controller_clone_alloc(0x23, fire_scan_opponent_walls);
    controller_clone_alloc(0x24, fire_scan_player_jets);
    controller_clone_alloc(0x25, fire_scan_opponent_jets);
    controller_clone_alloc(0x26, fire_cycle_trigger_effects);
    field_801AE578 = (byte *)arena_bump_alloc(file_unpacked_size(0x25));
    raw_file_load(0x25, field_801AE578);
    field_800C2560 = (byte *)arena_bump_alloc(file_unpacked_size(0x20));
    raw_file_load(0x20, field_800C2560);
    D_800A5F50 = 1;
}
