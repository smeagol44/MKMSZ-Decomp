#include "frame_camera.h"
#include "encounter_pose.h"
#include "resource_calls.h"
#include "action_calls.h"
#include "bridge_floor.h"
#include "pickup.h"
#include "actor_slots.h"

typedef struct {
    byte pad0[0x10];
    u16 w;
    short h;
    int f14;
    int f18[8];
    byte pad38[0xB8 - 0x38];
} Rec;

extern int embedded_image_decode_dispatch(byte *p);
extern int palette_acquire(byte *, short, short);
extern void rope_run_motion(void), run_particle_emitter(void), pickup_manager(void);
extern void launch_texture_groups(int), view_blend_process(void);
extern u32 arena_bump_alloc(u32);
extern int raw_file_load(int, void *);
extern void bridge_reset_pickups(void), bridge_start_enemies(void);
extern void bridge_start_delayed_track(void), bridge_scan_scene_triggers(void), bridge_scan_contact_zones(void);
extern void bridge_scan_frame_hazards(void), bridge_animate_region_groups(void), bridge_hazard_regions(void), bridge_run_lift_cycle(void);

extern int field_802E72C8, D_801AE43C, D_800BF2E0, field_800C11FC;
extern int *field_802C1790, D_80291C04, D_8009FBEC;
extern int bridge_802F1E64, field_8009A8D8, field_8009FBF0, field_800EEB74;
extern void *field_80111ED0, *field_80111528;
extern byte *field_800C11E4, field_800B3A7C[], bridge_802F2224, field_802C0C80;
extern u16 g_stage_selector;
extern u32 stage_awards;
extern byte *pickup_resources, *field_80291C10;
extern byte field_800C2458[], field_801AE580[];
extern Rec D_80111530[], *field_80111FF0;
extern Pickup bridge_records[];
extern Trigger *scene_trigger;
extern Actor *field_802C1900, *field_802C19C8;
extern short field_802F2208[], field_802F220A[], field_802F2220[], field_802F2222[];
extern short field_802F220E[], field_802F2210[], field_802F2218[], field_802F221A[];
extern short field_802F2088[], field_802F208C[], field_802F2090[], field_802F2094[];
extern short field_802F2098[], field_802F209C[], field_802F20A0[], field_802F20A4[];
extern byte field_802F1E00[];
extern struct { byte pad[0xC]; int palette; byte *data; } field_802F1E28;

#define START_PAIR(modes, regions, triggers, slot) { \
    g_current_controller->arg0 = (int)(modes); \
    g_current_controller->arg1 = (struct Pickup *)(regions); \
    g_current_controller->args[0] = (u32)(triggers); \
    g_current_controller->args[1] = (slot); \
    controller_clone_alloc(0x15, bridge_hazard_regions); \
}

void bridge_setup_stage_processes(void)
{
    int i, j, value;
    byte *p;
    short palette;

    bridge_802F1E64 = 0;
    field_8009A8D8 = 0;
    stage_awards = 0;
    field_80111ED0 = 0;
    field_80111528 = 0;
    PLATFORM.flags |= 0x800;
    field_802F2208[0] = 2;
    field_802F220A[0] = 0;
    field_802F2220[0] = 2;
    field_802F2222[0] = 0;
    field_802F220E[0] = 0;
    field_802F2210[0] = 0;
    field_802F2218[0] = 0;
    field_802F221A[0] = 2;
    if (g_stage_selector < 5 || g_stage_selector > 6)
        bridge_swap_encounter_parts();

    view_scale = 0x285;
    field_8009FC10 = 0x285;
    field_80111DF0.width = 0x40;
    field_800C11FC = 0x80100000;
    stage_lower_bound = 0x7FF00000;
    D_800BF2E0 = 0x80100000;
    D_801AE43C = 0x7FF00000;
    if (field_802E72C8) {
        field_800C11E4 = field_800B3A7C;
        for (i = 399; i >= 0; --i)
            field_801AE720[i].value = -1;
    } else {
        field_800C11E4 = field_800B3A7C;
        for (i = 399; i >= 0; --i)
            field_801AE720[i].value = -1;
        bridge_reset_pickups();
        stage_awards = 0;
        bridge_802F2224 = 0;
        g_stage_selector++;
    }
    field_802E72C8++;
    if (bridge_802F2224 & 1) {
        scene_trigger[18].active = 0;
        field_802F220A[0] = 2;
    }
    if (bridge_802F2224 & 2) {
        scene_trigger[20].active = 0;
        field_802F2222[0] = 2;
    }
    if (bridge_802F2224 & 4) {
        scene_trigger[31].active = 0;
        field_802F2210[0] = 2;
    }
    if (bridge_802F2224 & 8) {
        field_802C0C80 = 0;
        scene_trigger[33].active = 0;
        actor_list_remove(field_802C19C8, &active_actors);
        field_802F221A[0] = 2;
    }
    field_8009FBF0 = 0;
    field_800EEB74 = 0;
    field_802C1900->x = 0x154A79;
    field_802C1900->y = -0x500;
    pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x27));
    raw_file_load(0x27, pickup_resources);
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

    if (D_80291C04 > 0) {
        byte *base = field_80291C10;
        int *p = (int *)(base + *(int *)(base + 0xF88));
        int v = embedded_image_decode_dispatch(base + *p++);
        byte *q;

        init_texture_8bpp(v, (((short *)p)[0] + 3) & ~3, ((short *)p)[1], 0x10);
        q = field_80291C10 + p[2];
        i = *(volatile int *)q;
        palette_upload(q + 4, i, 0x8F, 0);
    }
    for (i = 0; i < D_80291C04; i++) {
        for (j = 0; j < 8; j++)
            D_80111530[i].f18[j] = field_80111FF0[i].f18[j];
        D_80111530[i].f14 = field_80111FF0[i].f14;
        D_80111530[i].w = field_80111FF0[i].w;
        D_80111530[i].h = field_80111FF0[i].h;
        if (field_80111FF0[i].h)
            D_80111530[i].h = 1;
        g_current_controller->args[6] = i;
        g_current_controller->args[7] = (u32)&D_80111530[i];
        controller_clone_alloc((u16)(i + 0x180), rope_run_motion);
    }

    controller_clone_alloc(0x15, bridge_start_delayed_track);
    controller_clone_alloc(0x15, bridge_scan_scene_triggers);
    controller_clone_alloc(0x15, bridge_scan_contact_zones);
    controller_clone_alloc(0x15, bridge_scan_frame_hazards);
    controller_clone_alloc(0x15, bridge_animate_region_groups);
    g_current_controller->arg0 = 10;
    g_current_controller->arg1 = bridge_records;
    controller_clone_alloc(0x15, pickup_manager);
    START_PAIR(field_802F2208, field_802F2088, field_802F208C, 0);
    START_PAIR(field_802F2220, field_802F2090, field_802F2094, 1);
    START_PAIR(field_802F220E, field_802F2098, field_802F209C, 2);
    START_PAIR(field_802F2218, field_802F20A0, field_802F20A4, 3);

    palette = palette_acquire(pickup_resources + 0x42B0, 0x100, 0);
    field_802F1E28.data = field_802F1E00;
    D_8009FBEC = 2;
    field_802F1E28.palette = palette;
    g_current_controller->arg0 = (int)&field_802F1E28;
    controller_clone_alloc(0x16, run_particle_emitter);
    controller_clone_alloc(0x15, bridge_run_lift_cycle);
    controller_clone_alloc(0x50, bridge_start_enemies);
    controller_clone_alloc(0x4D, view_blend_process);
}
