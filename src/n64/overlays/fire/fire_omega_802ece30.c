#include "resource_calls.h"
#include "action_calls.h"
#include "trigger_switch.h"
#include "pickup.h"
#include "fire_particle.h"

typedef struct {
    byte pad0[0x10];
    u16 w;
    short h;
    int f14;
    int f18[8];
    byte pad38[0xB8 - 0x38];
} Rec;

extern int embedded_image_decode_dispatch(byte *p);
/* Fire passes the rounded width and the palette count as full words. */
extern int palette_acquire(byte *, short, short);
extern void func_80036964(void), run_particle_emitter(void), pickup_manager(void);
extern void launch_texture_groups(int), view_blend_process(void);
extern void fire_reset_pickups(void), fire_run_paired_effect_sequence(void), func_802EDA64(void);
extern void func_802EDCE0(void), fire_launch_award_motion(void), fire_scan_scene_triggers(void);
extern void func_802EF930(void), func_802EEF98(void), fire_scan_opponent_walls(void);
extern void fire_scan_player_jets(void), fire_scan_opponent_jets(void), fire_cycle_trigger_effects(void);
extern u32 arena_bump_alloc(u32);
extern int raw_file_load(int, void *);

extern int field_802E72C8, D_801AE43C, D_800BF2E0, field_800C11FC, field_8009FC00;
extern int field_800C2564, *field_802C1790, D_80291C04, D_8009FBEC;
extern int field_802F18F4, field_802F18E8, field_802F18D0, field_802F18D4, field_802F18EC;
extern int fire_802F18FC, fire_802F1920, fire_802F1904, fire_802F191C;
extern short field_802F18F8, D_800A5F50;
extern u16 g_stage_selector;
extern u32 stage_awards;
extern byte *pickup_resources, *field_80291C10, *field_801AE578, *field_800C2560;
extern byte field_800C2458[], field_801AE580[];
extern byte field_802F1738[], field_802F1768[], field_802F1780[], field_802F1790[], field_802F17A0[];
extern Rec D_80111530[], *field_80111FF0;
extern Pickup fire_records[];

#define START(id, n, state, data, step, type, slot) \
    g_current_controller->arg0 = (n); \
    g_current_controller->records = (struct Pickup *)&(state); \
    g_current_controller->args[0] = (u32)(data); \
    g_current_controller->args[1] = (step); \
    g_current_controller->args[2] = (type); \
    g_current_controller->args[3] = (slot); \
    controller_clone_alloc(id, func_802EDA64)

void fire_setup_stage_processes(void)
{
    int i, j;
    short palette;

    field_800C11FC = 0x80100000;
    field_802909EC = 0x7FF00000;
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
    field_800C2564 = 0;
    field_802F18F4 = -0x4FE;
    field_802F18E8 = -0x1FE;
    field_802F18D0 = -0x4FE;
    fire_802F18FC = 0;
    fire_802F1920 = 0;
    fire_802F1904 = 0;
    fire_802F191C = 0;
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
            D_80111530[i].f18[j] = field_80111FF0[i].f18[j];
        D_80111530[i].f14 = field_80111FF0[i].f14;
        D_80111530[i].w = field_80111FF0[i].w;
        D_80111530[i].h = field_80111FF0[i].h;
        if (field_80111FF0[i].h)
            D_80111530[i].h = 1;
        g_current_controller->args[6] = i;
        g_current_controller->args[7] = (u32)&D_80111530[i];
        controller_clone_alloc((u16)(i + 0x180), func_80036964);
    }
    field_802F18EC = 0;
    field_802F18D4 = 0;
    controller_clone_alloc(0x23, fire_run_paired_effect_sequence);
    palette = palette_acquire(pickup_resources + 0x24D4, 0x100, 0);
    field_802F1248.palette = palette;
    field_802F11C8.palette = palette;
    field_802F1148.palette = palette;
    D_8009FBEC = 2;
    g_current_controller->arg0 = (int)&field_802F1148;
    controller_clone_alloc(0x16, run_particle_emitter);
    g_current_controller->arg0 = (int)&field_802F11C8;
    controller_clone_alloc(0x17, run_particle_emitter);
    g_current_controller->arg0 = (int)&field_802F1248;
    controller_clone_alloc(0x18, run_particle_emitter);
    g_current_controller->arg0 = 19;
    g_current_controller->records = fire_records;
    controller_clone_alloc(0x19, pickup_manager);
    START(0x1A, 15, field_802F18F4, field_802F1780, -4, 0x24, 0);
    START(0x1B, 31, field_802F18E8, field_802F1790,  4, 0x25, 1);
    START(0x1C, 16, field_802F18D0, field_802F17A0, -4, 0x26, 2);
    g_current_controller->arg0 = (int)field_802F1738;
    controller_clone_alloc(0x1D, func_802EDCE0);
    g_current_controller->arg0 = (int)field_802F1768;
    controller_clone_alloc(0x1E, fire_launch_award_motion);
    controller_clone_alloc(0x1F, fire_scan_scene_triggers);
    controller_clone_alloc(0x20, view_blend_process);
    controller_clone_alloc(0x21, func_802EF930);
    controller_clone_alloc(0x22, func_802EEF98);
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
