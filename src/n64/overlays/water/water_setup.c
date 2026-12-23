#include "action_calls.h"
#include "triples.h"
#include "event_region.h"
#include "moving_record.h"
#include "pickup.h"
#include "resource_calls.h"
#include "trigger_switch.h"
#include "water_patrol.h"

extern int embedded_image_decode_dispatch(byte *);
extern int palette_acquire(byte *, short, short), texture_acquire(short, short);
extern void rope_run_motion(void), launch_texture_groups(int), watch_player_fall(void), run_particle_emitter(void);
extern void water_setup_stub(void), water_reset_pickups(void), pickup_manager(void);
extern void water_scan_scene_triggers(void), water_draw_spiral(void), water_run_floating_platform(void), water_run_flood(void);
extern void water_run_door_groups(void), water_update_state_objects(void), water_watch_actor_splashes(void), water_update_type_two_contact(void);
extern void water_run_player_orbit(void), water_alternate_music_tracks(void);
extern u32 arena_bump_alloc(u32);
extern int raw_file_load(int, void *);

extern int field_802E72C8, D_801AE43C, D_800BF2E0, field_800C11FC, field_800EEC1C;
extern int *field_802C1790;
extern int field_802F2E60, field_802F2E68, field_802F2E6C, field_802F2E70, field_802F2E74;
extern int field_802F2E7C, field_802F2E80, field_802F2E88, field_802F2E90, field_802F2E98;
extern int field_802F2E9C, field_802F2EA0, field_802F2EAC;
extern Trigger *field_802F2E78;
extern short D_800A5F50, g_stage_selector;
extern u32 stage_awards;
extern byte *pickup_resources, *field_801114C0, *field_802E7268;
extern byte field_800C2458[], field_801AE580[];
extern Pickup water_records[];
extern ParticleEmitter field_802F2B3C;
extern int field_802F2C10[], field_802F2B48, field_802F2B80;

#define START(id, range_x, test) {                                    \
    WaterArgs *args = (WaterArgs *)g_current_controller;               \
    args->trigger = (id);                                             \
    args->range = (range_x);                                          \
    args->animation_trigger = (test);                                 \
    args->texture = texture;                                          \
    controller_clone_alloc(0x4B, water_patrol_contact_hazard);         \
}

void water_setup_stage_processes(void)
{
    int i, j, value, palette, texture;
    byte *p;

    field_802F2EA0 = -1;
    field_802F2E60 = -1;
    field_802F2E6C = -1;
    field_800EEC1C = 0;
    field_800BF308 = 0;
    field_802F2E74 = 0;
    field_802F2E7C = 0;
    field_802F2E9C = 0;
    field_802F2E98 = 0;
    field_802F2E88 = 0;
    field_802F2E80 = 0;
    field_802F2EAC = 0;
    field_802F2E68 = 0;
    field_802F2E78 = 0;
    field_802F2E70 = 0;
    field_802F2E90 = 0;
    field_800C11FC = 0x80010000;
    stage_lower_bound = 0x7FFF0000;
    D_800BF2E0 = 0x80010000;
    D_801AE43C = 0x7FFF0000;
    if (field_802E72C8) {
        water_setup_stub();
    } else {
        stage_awards = 0;
        g_stage_selector++;
        water_reset_pickups();
    }
    field_802E72C8 += 1U;
    if (g_stage_selector == 3)
        stage_awards = 1;

    pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x75));
    raw_file_load(0x75, pickup_resources);
    if (*field_802C1790 > 0)
        launch_texture_groups(0);
    value = 1;
    p = field_800C2458;
    for (i = 255; i >= 0; --i)
        p[i] = value;
    value = 1;
    p = field_801AE580;
    for (i = 255; i >= 0; --i)
        p[i] = value;

    /* Same narrowed width and record copy as 800366B4. */
    if (D_80291C04 > 0) {
        byte *base = field_80291C10;
        int *p = (int *)(base + *(int *)(base + 0xF88));
        int v = embedded_image_decode_dispatch(base + *p++);
        init_texture_8bpp(v, (short)((((u16 *)p)[0] + 3) & ~3), ((short *)p)[1], 0x10);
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
    scene_objects[833].y -= 1000U;
    scene_objects[834].y -= 1000U;
    controller_clone_alloc(0x15, water_scan_scene_triggers);
    controller_clone_alloc(0x15, water_draw_spiral);
    controller_clone_alloc(0x15, water_run_floating_platform);
    controller_clone_alloc(0x15, water_run_flood);
    g_current_controller->arg0 = 9;
    g_current_controller->arg1 = water_records;
    controller_clone_alloc(0x15, pickup_manager);
    g_current_controller->arg0 = (int)field_802F2C10;
    controller_clone_alloc(0x15, water_run_door_groups);
    controller_clone_alloc(0x15, water_update_state_objects);
    g_current_controller->arg0 = (int)player_actor;
    g_current_controller->arg1 = (Pickup *)g_player_controller;
    controller_clone_alloc(0x15, water_watch_actor_splashes);
    g_current_controller->arg0 = 0;
    controller_clone_alloc(0x15, water_watch_actor_splashes);
    controller_clone_alloc(0x15, water_update_type_two_contact);

    palette = palette_acquire(pickup_resources + 0x4208, 256, 0);
    g_current_controller->arg0 = (int)&field_802F2B3C;
    controller_clone_alloc(0x49, run_particle_emitter);
    field_802F2B80 = 0;
    field_802F2B48 = palette;
    texture = texture_acquire(0x75, 0x26);
    if (texture >= 0) {
        START(0x4C, 0x100, 0x4D);
        START(0x4E, 0x154, 0x50);
        START(0x4F, 0x154, 0x51);
        START(0x53, 0x100, 0x55);
        START(0x54, 0x100, 0x56);
        START(0x57, 0x100, 0x5A);
        START(0x58, 0x100, 0x5B);
        START(0x59, 0x100, 0x5C);
    }
    controller_clone_alloc(0x15, water_run_player_orbit);
    controller_clone_alloc(0x15, water_alternate_music_tracks);

    field_801114C0 = (byte *)arena_bump_alloc(file_unpacked_size(0x8C));
    raw_file_load(0x8C, field_801114C0);
    field_802E7268 = (byte *)arena_bump_alloc(file_unpacked_size(0x8D));
    raw_file_load(0x8D, field_802E7268);
    D_800A5F50 = 1;
    controller_clone_alloc(0x15, watch_player_fall);
}
