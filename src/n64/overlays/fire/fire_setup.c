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

extern int field_802E72C8, D_801AE43C, D_800BF2E0, field_800C11FC, field_8009FC00;
extern int fire_boss_route, *field_802C1790, D_8009FBEC;
extern int field_802F18D4, field_802F18EC; /* cleared here, no other user in Fire */
extern short field_802F18F8, D_800A5F50;
extern u16 g_stage_selector;
extern u32 stage_awards;
extern byte *pickup_resources, *field_801AE578, *field_800C2560;
extern byte field_800C2458[], field_801AE580[];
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

    field_800C11FC = 0x80100000;
    stage_lower_bound = 0x7FF00000;
    D_801AE43C = 0x7FF00000;
    field_8009FBF4 = 0x100;
    field_8009FC00 = 0x100;
    D_800BF2E0 = 0x80100000;
    field_8009FC04 = 0x200;
    field_8009FC10 = 0x200;
    field_8009FBF8 = 0;
    field_8009FBFC = 0;
    field_8009FC08 = 0;
    field_8009FC0C = 0;
    field_802F18F8 = 0;
    fire_boss_route = 0;
    fire_bob_offset_0 = -0x4FE;
    fire_bob_offset_1 = -0x1FE;
    fire_bob_offset_2 = -0x4FE;
    fire_switch_request_0 = 0;
    fire_switch_request_1 = 0;
    fire_switch_request_2 = 0;
    fire_gate_request = 0;
    if (!field_802E72C8) {
        g_stage_selector++;
        fire_reset_pickups();
    }
    stage_awards = 0;
    field_802E72C8++;
    pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x3C));
    raw_file_load(0x3C, pickup_resources);
    if (*field_802C1790 > 0)
        launch_texture_groups(0);
    for (i = 0; i < 256; i++)
        field_800C2458[i] = 1;
    for (i = 0; i < 256; i++)
        field_801AE580[i] = 1;
    if (D_80291C04 > 0) {
        byte *base = field_80291C10;
        int *p = (int *)(base + *(int *)(base + 0xF88));
        int v = embedded_image_decode_dispatch(base + *p++);
        byte *q;

        init_texture_8bpp(v, (((short *)p)[0] + 3) & ~3, ((short *)p)[1], 0x10);
        q = field_80291C10 + p[2];
        /* Keep the full-word resource read through i, as in Wind. */
        i = *(volatile int *)q;
        palette_upload(q + 4, i, 0x8F, 0);
    }
    for (i = 0; i < D_80291C04; i++) {
        for (j = 0; j < 8; j++)
            D_80111530[i].parts[j] = field_80111FF0[i].parts[j];
        D_80111530[i].flags = field_80111FF0[i].flags;
        D_80111530[i].w = field_80111FF0[i].w;
        D_80111530[i].active = field_80111FF0[i].active;
        if (field_80111FF0[i].active)
            D_80111530[i].active = 1;
        g_current_controller->args[6] = i;
        g_current_controller->args[7] = (u32)&D_80111530[i];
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
