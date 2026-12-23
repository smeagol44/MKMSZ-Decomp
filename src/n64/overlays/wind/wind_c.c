#include "stage_sound.h"
#include "damage.h"
#include "resource_calls.h"
#include "stage_path.h"
/* Task 8B single-worker round 2: overlay_wind functions, in ROM order. */
#include "action_calls.h"
#include "scene_trigger.h"
/* 0x48-byte records addressed through scene_objects (layout as in
 * prison_wp_802ee048.c). +3C points to rows of eight words; words 5..7 of a
 * row line up with x, y and z. The short at byte +0xB8BA of the same block is
 * read as a loop bound. */
typedef struct {
    byte pad0[0xC];
    int fieldC, field10, field14;
    int field18, field1C, field20, field24, field28;
    int x, y, z;
    u16 field38;
    byte pad3A[2];
    int *rows;
    int field40, field44;
} Region;
/* Five words at g_current_controller->args[6]; trigger_contains_actor takes it. */
typedef struct {
    int x, field4, field8, fieldC, field10;
} Box;
typedef struct {
    short index, arg;
} RegionPair;
/* 0xB8-byte records addressed through scene_floors (as in earth_b.c). */
typedef struct {
    int field0, field4, field8;
    byte padC[0xAC];
} RecordB8;
/* 0xB8-byte records (layout as in segment_wp_800366b4.c). */
typedef struct {
    byte pad0[0x10];
    u16 w;
    short h;
    int f14;
    int f18[8];
    byte pad38[0xB8 - 0x38];
} Rec;
/* 0x80-byte records whose addresses are passed to run_particle_emitter; +0xC takes
 * a palette id. */
typedef struct {
    byte pad0[0xC];
    int fieldC;
    byte pad10[8];
    short field18;
    byte pad1A[0x2A];
    int field44, field48, field4C, field50, field54;
    byte pad58[0x28];
} Record80;
/* 0x3C-byte records addressed through scene_blocks (as in earth_b.c). */
typedef struct {
    int field0, field4;
    byte pad8[0x34];
} Record3C;
extern Region *scene_objects;
extern Record3C *scene_blocks;
extern Trigger *scene_trigger;
extern int scene_trigger_count;
extern RecordB8 *scene_floors;
extern u16 field_800C2406;
extern int field_802F6860, stage_lower_bound;
extern int D_801AE43C, D_800BF2E0, D_800C11FC, D_800A1684;
extern int field_8009FBF8, field_8009FC08, field_8009FBF0, field_802F60A4, field_802F60A8;
extern short field_802F6870;
extern void func_80035D34(int);
/* wind_dispatch_trigger_event and wind_apply_window_trigger read the trigger from a0; the empty
 * wind_trigger_stub shows no argument use. */
extern void wind_trigger_stub(void), wind_dispatch_trigger_event(Trigger *), wind_apply_window_trigger(Trigger *);
extern u32 stage_awards;
extern u16 field_8009F71C;
extern short field_802F5FEC[];
extern RegionPair field_802F6088[], field_802F6090[];
extern void scene_advance_from_source(int, int);
extern void sfx_play_panned(int, int, int);
extern short field_802F5C58[], field_802F5C60[];
extern byte field_802F69A8[];
extern byte field_800A132A;
extern short g_stage_selector;
extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern int random_uniform(int);
extern int trigger_contains_actor(Actor *, Box *);
extern void reaction_uppercut_launch(void), reaction_grid_launch(void);

extern int field_8009FBF4, field_8009FBFC, field_8009FC00, field_8009FC04;
extern int field_8009FC0C, field_8009FC10, view_divisor, field_802E72C8;
extern signed char D_800EED7A, D_802C11B0, D_802ECE28, field_802F688A, wind_802F60A0;
extern int field_802F6210, field_802F62E8;
extern u32 field_802E7DF0;
extern byte *pickup_resources;
extern int *field_802C1790;
extern byte D_800C2458[], D_801AE580[];
extern RegionPair field_802F5F4C[];
extern int D_80291C04;
extern byte *field_80291C10;
extern Rec D_80111530[];
extern Rec *field_80111FF0;
extern byte field_800B19D8[];
extern Record80 field_802F62A4, field_802F6324, field_802F63A4, field_802F6424, field_802F64A4, field_802F6524, field_802F65A4;
extern int D_8009FBEC;
extern byte field_802C1870[];
extern signed char field_802C187B;
extern short field_802F664C[];
extern short D_800A5F50;
extern int wind_records[];
extern int raw_file_load(int, void *);
extern void wind_restore_selector_triggers(void), wind_reset_pickups(void), inventory_remove_all(int), launch_texture_groups(int);
extern int embedded_image_decode_dispatch(byte *p);
extern short palette_acquire(byte *, short, short);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern void rope_run_motion(void), run_particle_emitter(void), pickup_manager(void);
extern void wind_run_gusts(void), bridge_place_lowered_floor(void), wind_update_trigger_sound(void), wind_pull_and_tear_actors(void);
extern void wind_check_trigger_27_contact(void), wind_run_plate_door(void), wind_start_boss_arena(void);
extern void wind_flash_layer_pieces(void), scene_update_layer_origins(void), view_blend_process(void), watch_player_fall(void);
extern void wind_scan_scene_triggers(void), wind_run_award_doors(void);

#define REGION_COUNT (*(short *)((byte *)scene_objects + 0xB8BA))
#define REGION(i) scene_objects[i]

void wind_setup_stage_processes(void)
{
    int i, j;
    short palette;

    /* Statement order of this opening block was found by tools/order_search.py;
     * each global keeps the ROM's final value and no call intervenes. */
    D_800EED7A = 0;
    D_802C11B0 = 0;
    D_802ECE28 = 0;
    field_802F688A = 0;
    D_800C11FC = 0x80010000;
    stage_lower_bound = 0x7F000000;
    D_801AE43C = 0x7FFF0000;
    field_8009FBF4 = 0xC8;
    field_8009FC00 = 0xC8;
    D_800BF2E0 = 0x80010000;
    field_8009FC00 = view_divisor;
    field_8009FBF8 = 0;
    field_8009FBFC = 0;
    field_8009FC08 = 0;
    field_8009FC04 = 0x200;
    field_8009FC10 = 0x200;
    field_8009FC0C = 0;
    field_8009FC10 = 0x190;
    if (field_802E72C8 != 0) {
        wind_restore_selector_triggers();
    } else {
        wind_reset_pickups();
        g_stage_selector = 1;
    }
    field_802E72C8++;
    if (wind_802F60A0 && g_stage_selector < 6) {
        wind_802F60A0 = 0;
        inventory_remove_all(0xF);
        field_802F6210 = 0;
    }
    pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x81));
    raw_file_load(0x81, pickup_resources);
    if (*field_802C1790 > 0)
        launch_texture_groups(0);
    for (i = 0; i < 0x100; i++) {
        D_800C2458[i] = 1;
        D_801AE580[i] = 1;
    }
    if (g_stage_selector >= 3 && g_stage_selector < 9) {
        REGION(field_802F5F4C[0].index).y += 0x4E20;
        REGION(field_802F5F4C[1].index).y += 0x4E20;
        REGION(field_802F5F4C[2].index).y += 0x4E20;
        REGION(field_802F5F4C[3].index).y += 0x4E20;
        field_8009FC10 = 0x28A;
        scene_floors[14].field4 -= 0x9858;
        scene_trigger[22].active = 0;
        field_802C0FA8[1].active = 0;
    }
    if (g_stage_selector < 9) {
        if (D_80291C04 > 0) {
            byte *base = field_80291C10;
            int *p = (int *)(base + *(int *)(base + 0xF88));
            int v = embedded_image_decode_dispatch(base + *p++);
            byte *q;

            init_texture_8bpp(v, (short)((((u16 *)p)[0] + 3) & ~3), ((short *)p)[1], 0x10);
            q = field_80291C10 + p[2];
            /* The volatile read keeps the ROM's full-word load into i; a plain
             * read is narrowed to lh. */
            i = *(volatile int *)q;
            palette_upload(q + 4, (short)i, 0x8F, 0);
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
        controller_clone_alloc(0x16, wind_run_gusts);
        controller_clone_alloc(0x4C, bridge_place_lowered_floor);
        controller_clone_alloc(0x15, wind_run_award_doors);
        if (difficulty <= 0)
            g_current_controller->arg0 = 9;
        else
            g_current_controller->arg0 = 6;
        g_current_controller->records = (struct Pickup *)wind_records;
        controller_clone_alloc(0x15, pickup_manager);
        controller_clone_alloc(0x15, wind_check_trigger_27_contact);
        controller_clone_alloc(0x15, wind_run_plate_door);
        controller_clone_alloc(0x15, wind_update_trigger_sound);
        controller_clone_alloc(0x15, wind_pull_and_tear_actors);
        palette = palette_acquire(field_800B19D8, 0x100, 0);
        field_802F6324.fieldC = palette;
        field_802F63A4.fieldC = palette;
        field_802F6424.fieldC = palette;
        field_802F64A4.fieldC = palette;
        field_802F6524.fieldC = palette;
        field_802F65A4.fieldC = palette;
        field_802F62A4.fieldC = palette;
        field_802F62A4.field18 = 0x12C;
        D_8009FBEC = 2;
        g_current_controller->arg0 = (int)&field_802F6324;
        controller_clone_alloc(0x49, run_particle_emitter);
        g_current_controller->arg0 = (int)&field_802F63A4;
        controller_clone_alloc(0x49, run_particle_emitter);
        g_current_controller->arg0 = (int)&field_802F6424;
        controller_clone_alloc(0x49, run_particle_emitter);
        g_current_controller->arg0 = (int)&field_802F64A4;
        controller_clone_alloc(0x49, run_particle_emitter);
        g_current_controller->arg0 = (int)&field_802F6524;
        controller_clone_alloc(0x49, run_particle_emitter);
        g_current_controller->arg0 = (int)&field_802F65A4;
        controller_clone_alloc(0x49, run_particle_emitter);
        g_current_controller->arg0 = (int)&field_802F62A4;
        controller_clone_alloc(0x49, run_particle_emitter);
        field_802F62E8 = 0;
        field_802E7DF0 = arena_bump_alloc(file_unpacked_size(0x8B));
        raw_file_load(0x8B, (void *)field_802E7DF0);
        if (g_stage_selector >= 2) {
            *(int *)field_802C1870 = 0x100;
            field_802C187B = 1;
            wess_play_tagged_event_with_params(0x216, 1, (int)field_802C1870);
        }
    } else {
        controller_clone_alloc(0x15, wind_start_boss_arena);
    }
    controller_clone_alloc(0x15, wind_scan_scene_triggers);
    controller_clone_alloc(0x15, wind_flash_layer_pieces);
    controller_clone_alloc(0x15, scene_update_layer_origins);
    controller_clone_alloc(0x4D, view_blend_process);
    controller_clone_alloc(0x15, watch_player_fall);
    if (g_stage_selector == 9) {
        field_8009F71C = 4;
        /* Reusing i and j here gives the ROM register choice in both loops. */
        i = 0;
        while ((j = field_802F664C[i++]) >= 0)
            REGION(j).field38 |= 0x100;
    }
    D_800A5F50 = 2;
}

/* Copies x, y, z of a scene_objects record into the first three words of a
 * scene_floors record. */
#define COPY_POS(dst, src)                                   \
    scene_floors[dst].field0 = scene_objects[src].x;      \
    scene_floors[dst].field4 = scene_objects[src].y;      \
    scene_floors[dst].field8 = scene_objects[src].z

void wind_scan_scene_triggers(void)
{
    int i;
    int old_x_mode, old_y_mode;

    field_802F6860 = 0;
    for (;;) {
        controller_wait(2);
        if (player_actor != 0
            && ((player_actor->y > stage_lower_bound + 0x40000 && field_802F6860 == 0)
                || (player_actor->y > -0x7AF00 && field_802F6860 != 0)))
            func_80035D34(0x11);
        trigger_window.min_x = D_800BF2E0;
        trigger_window.max_x = D_801AE43C;
        trigger_window.min_y = D_800C11FC;
        trigger_window.max_y = stage_lower_bound;
        COPY_POS(29, 523);
        COPY_POS(30, 530);
        COPY_POS(31, 537);
        COPY_POS(32, 544);
        COPY_POS(57, 768);
        COPY_POS(58, 775);
        COPY_POS(59, 782);
        COPY_POS(60, 789);
        COPY_POS(61, 796);
        COPY_POS(70, 906);
        old_x_mode = trigger_window.x_mode;
        old_y_mode = trigger_window.y_mode;
        field_800C2406 = 0;
        field_8009FBF8 = 0;
        field_8009FC08 = 0;
        D_800A1684 = 0;
        field_8009FBF0 = 0;
        field_802F60A4 = 0;
        field_802F60A8 = 0;
        field_802F6870 = 0;
        trigger_window.x_mode = 0;
        trigger_window.y_mode = 0;
        g_player_controller->field6D4 = 0;
        for (i = 0; i < scene_trigger_count; i++) {
            if (scene_trigger[i].active && scene_trigger[i].flags && g_player_controller != 0) {
                int x = g_player_controller->actor->x >> 8;
                int y = g_player_controller->actor->y >> 8;
                int limit, z;

                if (scene_trigger[i].height < scene_trigger[i].width)
                    limit = scene_trigger[i].height >> 1;
                else
                    limit = scene_trigger[i].width >> 1;
                z = g_player_controller->actor->z >> 8;
                if (((z - scene_trigger[i].z) < 0 ? scene_trigger[i].z - z : z - scene_trigger[i].z) > limit)
                    continue;
                if (scene_trigger[i].y >= y && y >= scene_trigger[i].y - scene_trigger[i].height) {
                    int half_width;
                    /* limit is reused for the trigger x; a separate local changes the registers. */
                    limit = scene_trigger[i].x;
                    half_width = scene_trigger[i].width >> 1;
                    if (x >= limit - half_width && limit + half_width >= x) {
                        switch ((u32)scene_trigger[i].flags & TRIGGER_ROUTE_MASK) {
                        case TRIGGER_ROUTE_STUB:
                            wind_trigger_stub();
                            break;
                        case TRIGGER_ROUTE_SKIP:
                            break;
                        case TRIGGER_ROUTE_EVENT:
                            wind_dispatch_trigger_event(&scene_trigger[i]);
                            break;
                        case TRIGGER_ROUTE_WINDOW:
                            wind_apply_window_trigger(&scene_trigger[i]);
                            break;
                        }
                    }
                }
            }
        }
        if ((old_x_mode == 1 && trigger_window.x_mode != 1) || (old_y_mode == 1 && trigger_window.y_mode != 1))
            trigger_window.field0 = 0;
    }
}

void wind_run_avalanche(void)
{
    u16 damage;
    int *ticks, *choice, *dx, *dy, *dz;
    Box *box;
    int *p, *tp;
    Region *r;
    int limit;
    int i, n, k, t, count;

    damage = 0x20;
    ticks = (int *)arena_bump_alloc(0x124);
    choice = (int *)arena_bump_alloc(0x124);
    count = 0;
    dx = (int *)arena_bump_alloc(0x124);
    dy = (int *)arena_bump_alloc(0x124);
    dz = (int *)arena_bump_alloc(0x124);
    box = (Box *)g_current_controller->args[6];
    limit = box->x + 0x316;
    for (i = 0; i < 0x49; i++) {
        REGION(field_802F5C60[i]).fieldC = REGION(field_802F5C60[i]).x;
        REGION(field_802F5C60[i]).field10 = REGION(field_802F5C60[i]).y;
        REGION(field_802F5C60[i]).field14 = REGION(field_802F5C60[i]).z;
    }
    sfx_play_tagged(0x6C, 0xC, 0, field_802F69A8);
    sfx_play_tagged(0x6C, 0xC, 0, field_802F69A8);
    sfx_play_tagged(0x6C, 0xC, 0, field_802F69A8);
    sfx_play_tagged(0x6C, 0xC, 0, field_802F69A8);
    sfx_play_panned(0x6A, 0, 0x40);
    n = 0;
    box->x -= 0xAC;
    for (;;) {
        for (i = 0; i < n; i++) {
            tp = &ticks[i];
            t = *tp;
            t += 2;
            k = choice[i];
            if (t >= 0x1F) {
                t = 0x1E;
                *tp = t;
                REGION(field_802F5C60[i]).y += 0x20;
            } else {
                *tp = t;
                p = REGION(field_802F5C58[k]).rows + t * 8;
                r = &REGION(field_802F5C60[i]);
                r->field18 = *p++;
                r->field1C = *p++;
                r->field20 = *p++;
                r->field24 = *p++;
                r->field28 = *p++;
                r->x = *p++;
                r->y = *p++;
                r->z = *p;
                REGION(field_802F5C60[i]).x -= dx[i];
                REGION(field_802F5C60[i]).y -= dy[i];
                REGION(field_802F5C60[i]).z -= dz[i];
            }
        }
        if (g_stage_selector < 5)
            controller_wait(2);
        ticks[n] = 1;
        i = random_uniform(0x10);
        i = i & 3;
        if (i >= 3)
            i = 2;
        choice[n] = i;
        dx[n] = REGION(field_802F5C58[i]).rows[13] - REGION(field_802F5C60[n]).x;
        dy[n] = REGION(field_802F5C58[i]).rows[14] - REGION(field_802F5C60[n]).y;
        dz[n] = REGION(field_802F5C58[i]).rows[15] - REGION(field_802F5C60[n]).z;
        n++;
        if (n == 0x1E && g_stage_selector < 5)
            sfx_play_panned(0x6A, 0, 0x40);
        if (n >= 0x4A)
            n = 0x49;
        if (count++ > 0x100) {
            arena_rewind((u32)ticks);
            controller_exit_current();
        }
        field_802C0FA8[2].minimum += 0x3C0;
        box->fieldC = 0x40;
        box->field10 = 0x40;
        box->x += 0xE;
        if (g_stage_selector < 5 && trigger_contains_actor(player_actor, box) && box->x < limit) {
            controller_apply_damage(g_player_controller, &damage);
            field_800A132A = 1;
            g_player_controller->saved_entry = reaction_grid_launch;
            actor_install_reaction((int)reaction_uppercut_launch, g_player_controller);
        }
    }
}

void wind_run_award_doors(void)
{
    int i, j;
    int first, second;

    first = 0;
    second = 0;
    for (i = 0; field_802F5FEC[i] != -1; i++)
        scene_objects[field_802F5FEC[i]].field38 |= 0x100;
    ((int *)scene_trigger)[0x8C0 / 4] = 0;
    field_8009F71C = 0;
    for (i = 0; field_802F6088[i].index != -1; i++) {
        scene_objects[field_802F6088[i].index].field44 = 1;
        scene_objects[field_802F6088[i].index].fieldC = scene_objects[field_802F6088[i].index].x;
        scene_objects[field_802F6088[i].index].field10 = scene_objects[field_802F6088[i].index].y;
        scene_objects[field_802F6088[i].index].field14 = scene_objects[field_802F6088[i].index].z;
    }
    for (i = 0; field_802F6090[i].index != -1; i++) {
        scene_objects[field_802F6090[i].index].field44 = 1;
        scene_objects[field_802F6090[i].index].fieldC = scene_objects[field_802F6090[i].index].x;
        scene_objects[field_802F6090[i].index].field10 = scene_objects[field_802F6090[i].index].y;
        scene_objects[field_802F6090[i].index].field14 = scene_objects[field_802F6090[i].index].z;
    }
    for (;;) {
        controller_wait(6);
        if (first & second)
            controller_exit_current();
        if ((stage_awards >> 1) & 1 & (first == 0)) {
            sfx_play_panned(0x7A, 0, 0x40);
            first = 1;
            for (i = 1; i < REGION_COUNT - 1; i++) {
                if (i < 0x15)
                    scene_blocks[19].field0 += 0xA;
                if (i == 0x15) {
                    scene_blocks[19].field0 -= 0xC8;
                    scene_blocks[19].field4 -= 0x11F;
                }
                for (j = 0; field_802F6088[j].index != -1; j++)
                    scene_advance_from_source(field_802F6088[j].index, field_802F6088[j].arg);
                controller_wait(4);
            }
        }
        if ((stage_awards >> 2) & 1 & (second == 0)) {
            sfx_play_panned(0x7A, 0, 0x40);
            second = 1;
            for (i = 1; i < REGION_COUNT - 1; i++) {
                if (i < 0x15)
                    scene_blocks[20].field0 += 0xA;
                if (i == 0x15) {
                    scene_blocks[20].field0 -= 0xC8;
                    scene_blocks[20].field4 -= 0x11F;
                }
                for (j = 0; field_802F6090[j].index != -1; j++)
                    scene_advance_from_source(field_802F6090[j].index, field_802F6090[j].arg);
                controller_wait(4);
            }
        }
    }
}

extern void wind_boss_hover(int *, int, int), wind_boss_dash(int *, int), wind_player_held_by_boss(void);
extern int strike_test_contact_by_index(Actor *, int);

extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);
extern void controller_remove_masked(u16, u16);
extern byte field_8009F988[];
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
extern void fighter_show_in_front(void), camera_shake_single_tick(void), func_8005DF48(void);
extern void func_8005E530(void), func_8005E7F4(void);
extern void wess_stop_tag(int), transition_to_mapped_stage(void), wind_hold_view_near_point(void);
extern signed char sfx_pan_at_world_x(int);
extern int field_800C11A0, field_802F60AC, field_802F69DC;
extern short field_802F60A2;

void func_802F2DA8(void)
{
    int local20;
    int saved_y;
    u16 condition_met;
    Actor *a;
    int fixed;
    int half;
    int x0, x1;
    int dx1, dx0;
    int ticks;
    short flag;
    /* At 802F3120 the first test consumes incoming s7. No earlier
     * assignment in this function. Capture s7 without emitting code. */
    register unsigned counter __asm__("$23");
    __asm__("" : "=r"(counter));

    a = g_current_controller->actor;
    field_802F60A2 = 0;
    condition_met = 0;
    local20 = -0x4000;
    a->flags |= 4;
    fighter_show_in_front();
    flag = 0;
    g_current_controller->field6BE |= 0x10;
    actor_set_input_map(g_current_controller->actor, (int)field_8009F988);
    g_current_controller->action = 0x117;
    g_current_controller->floor_y = a->y;
    animation_select_stream(1, 3);
    animation_play_phase(3);
    a->step = 0x6000;
    a->phase = 0xFFEC0000u - ((a->y + 0xB9700u) * 4);
    do {
        controller_wait(1);
    } while ((u32)a->y > 0xFFF23900u);
    actor_clear_motion(a);
    g_current_controller->field6B2 = 1;
    a->x = 0x9B4200;
    controller_wait(0x3C);
    animation_select_stream(1, 4);
    a->phase = 0x20000;
    do {
        animation_advance((byte *)a);
        controller_wait(3);
    } while ((u32)a->y < 0xFFF39700u);
    actor_clear_motion(a);
    saved_y = a->y;
    animation_select_stream(1, 0x10);
    x0 = x1 = a->x >> 8;
    /* Keep the y and z stores in both arms. GCC merges the tails but
     * schedules the flag separately from the coordinate calculation. */
    if (a->x < player_actor->x) {
        field_802F62A4.field18 = -0x1F4;
        field_802F62A4.field4C = (a->x >> 8) + 0x960;
        field_802F62A4.field50 = (a->y >> 8) + 0x32;
        field_802F62A4.field54 = 0;
    } else {
        field_802F62A4.field18 = 0x1F4;
        field_802F62A4.field4C = (a->x >> 8) - 0x960;
        field_802F62A4.field50 = (a->y >> 8) + 0x32;
        field_802F62A4.field54 = 0;
    }
    field_802F62A4.field44 = 7;
    field_802F6324.field50 = (a->y >> 8) + 0xC8;
    field_802F6324.field54 = a->z >> 8;
    field_802F6324.field44 = 7;
    field_802F63A4.field50 = (a->y >> 8) + 0xC8;
    dx1 = 0xE;
    field_802F63A4.field54 = a->z >> 8;
    field_802F63A4.field44 = 7;
    field_802F6424.field50 = (a->y >> 8) + 0xC8;
    field_802F6424.field54 = a->z >> 8;
    field_802F6424.field44 = 7;
    field_802F64A4.field50 = (a->y >> 8) + 0xC8;
    field_802F64A4.field54 = a->z >> 8;
    field_802F64A4.field44 = 7;
    field_802F6524.field50 = (a->y >> 8) + 0xC8;
    field_802F6524.field54 = a->z >> 8;
    field_802F6524.field44 = 7;
    field_802F65A4.field50 = (a->y >> 8) + 0xC8;
    field_802F65A4.field54 = a->z >> 8;
    dx0 = -0xE;
    field_802F65A4.field44 = 7;
    g_current_controller->args[6] = 0x2000;
    g_current_controller->args[7] = 1;
    controller_clone_alloc(0x103, camera_shake_single_tick);
    g_current_controller->actor = a;
    ticks = 0x78;
    pad_schedule_pulses(0x19, 0xF0, 0xA, 4, 0, 0, 0xA, 0xA);
    do {
        if (!(counter++ & 0xF)) {
            int n = random_uniform(2);
            gameplay_sfx_wrapper(n + 0x6F, 0, sfx_pan_at_world_x(REGION(field_802F664C[0]).x));
        }
        field_8009F71C += 4;
        if ((short)field_8009F71C > 0x80) {
            if (!flag) {
                field_802F60A2 = 0;
                flag = 1;
            }
            D_800EED7A = 1;
            field_8009F71C = 0x80;
        }
        x1 += dx1;
        x0 += dx0;
        if ((a->x >> 8) + 0x96 < x1)
            dx1 = -dx1;
        if (x1 < (a->x >> 8) - 0x96)
            dx1 = -dx1;
        if ((a->x >> 8) + 0x96 < x0)
            dx0 = -dx0;
        if (x0 < (a->x >> 8) - 0x96)
            dx0 = -dx0;
        field_802F6324.field4C = x1;
        field_802F63A4.field4C = x1;
        field_802F6424.field4C = x1;
        field_802F64A4.field4C = x0;
        field_802F6524.field4C = x0;
        field_802F65A4.field4C = x0;
        animation_advance((byte *)a);
        wind_boss_hover(&local20, saved_y, 2);
        if (field_802F60A2 && player_actor->y < (int)0xFFEF4AE0) {
            condition_met = 1;
            break;
        }
    } while ((saved_y && ticks-- > 0) || field_802F60A2);
    pad_schedule_pulses(0x1E, 0x3C, 0xA, 4, 0, 6, 5, 2);
    field_802F60AC = 0;
    D_800EED7A = 0;
    field_802F6324.field44 = 0;
    field_802F63A4.field44 = 0;
    field_802F6424.field44 = 0;
    field_802F64A4.field44 = 0;
    field_802F6524.field44 = 0;
    field_802F65A4.field44 = 0;
    field_802F62A4.field44 = 0;
    if ((D_802C11B0 != 0) | ((condition_met ^ 1) != 0)) {
        wess_stop_tag(1);
        controller_wait(2);
        *(int *)field_802C1870 = 0x100;
        field_802C187B = 1;
        wess_play_tagged_event_with_params(0x219, 1, (int)field_802C1870);
        controller_remove_masked(0x103, 0xFFFF);
        g_current_controller->arg0 = 0x12C;
        g_current_controller->records = (struct Pickup *)a->x;
        g_current_controller->args[0] = a->y;
        g_current_controller->args[1] = 0;
        controller_clone_alloc(0x15, wind_hold_view_near_point);
        controller_wait(0x1E);
        gameplay_sfx_wrapper(0x9F, 0, 0x40);
        controller_wait(0x12C);
        gameplay_sfx_wrapper(0xA1, 0, 0x40);
        g_current_controller->args[2] = a->z;
        g_current_controller->args[3] = 0xF;
        g_current_controller->arg0 = actor_left_fixed(a);
        g_current_controller->records = (struct Pickup *)actor_right_fixed(a);
        g_current_controller->args[0] = actor_top_fixed(a);
        g_current_controller->args[1] = actor_bottom_fixed(a);
        controller_clone_alloc(0x15, spawn_contact_burst)->actor = a;
        fixed = actor_top_fixed(a) + actor_bottom_fixed(a);
        half = fixed >> 1;
        g_current_controller->arg0 = 0;
        g_current_controller->args[7] = half + (fixed >> 2);
        field_800C11A0 = field_802F69DC;
        g_current_controller->args[6] = a->x - 0x1400;
        controller_clone_alloc(0x15, func_8005DF48);
        g_current_controller->args[6] = a->x + 0x1400;
        controller_clone_alloc(0x15, func_8005DF48);
        g_current_controller->args[7] -= half;
        g_current_controller->args[6] = a->x - 0x1400;
        controller_clone_alloc(0x15, func_8005E7F4);
        g_current_controller->args[6] = a->x + 0x1400;
        controller_clone_alloc(0x15, func_8005E7F4);
        g_current_controller->args[6] = a->x;
        g_current_controller->args[7] = actor_top_fixed(a);
        controller_clone_alloc(0x15, func_8005E530);
        actor_list_remove(a, &active_actors);
        controller_wait(0xB4);
        controller_wait(0x12C);
        g_current_controller->arg0 = 1;
        controller_clone_alloc(0x15, transition_to_mapped_stage);
        controller_exit_current();
    }
    for (;;) {
        animation_advance((byte *)a);
        wind_boss_hover(&local20, saved_y + 0x6400, 2);
        controller_wait(2);
    }
}

/* Fills one 0x80 record from the actor: x with an offset, y + 0xC8, z, then
 * the flag word. */
#define PLACE(rec, dx)                          \
    rec.field4C = (a->x >> 8) + off + (dx);     \
    rec.field50 = (a->y >> 8) + 0xC8;           \
    rec.field54 = a->z >> 8;                    \
    rec.field44 = 7

void wind_boss_suction_attack(int *arg0, int arg1)
{
    Controller *self;
    Actor *a;
    int i, off;
    int result;

    result = 0x4000;
    a = g_current_controller->actor;
    self = g_current_controller;
    animation_select_stream(1, 0xF);
    for (i = 0; i < 4; i++) {
        animation_advance((byte *)a);
        wind_boss_hover(arg0, arg1, 3);
    }
    off = 0x172;
    if (a->render & 0x10)
        off = -0x172;
    PLACE(field_802F6324, -0x1E);
    PLACE(field_802F63A4, -0x1E);
    PLACE(field_802F6424, -0x1E);
    PLACE(field_802F64A4, 0x1E);
    PLACE(field_802F6524, 0x1E);
    PLACE(field_802F65A4, 0x1E);
    for (i = 0; i < 0x14; i++) {
        animation_advance((byte *)a);
        wind_boss_hover(arg0, arg1, 2);
        if (i >= 5)
            result = strike_test_contact_by_index(g_current_controller->actor, 0x10) & 0xFFFF;
        if (result == 0x8000)
            break;
    }
    if (result == 0x8000) {
        g_player_controller->field640 = g_current_controller;
        g_player_controller->field6B2 = 1;
        actor_install_reaction((int)wind_player_held_by_boss, g_player_controller);
        g_current_controller = g_player_controller;
        animation_select_stream(1, 0x2A);
        animation_advance((byte *)g_current_controller->actor);
        animation_rate_init(4);
        g_current_controller = self;
        controller_wait(1);
        g_player_controller->actor->phase = 0xFFFD0000;
        do {
            animation_advance((byte *)a);
            for (i = 0; i < 2; i++) {
                g_current_controller = g_player_controller;
                animation_rate_advance();
                g_current_controller = self;
                wind_boss_hover(arg0, arg1, 1);
                g_player_controller->actor->phase += 0xC00;
            }
        } while (arg1 < g_player_controller->actor->y);
        g_player_controller->actor->phase = 0;
        wind_boss_dash(arg0, arg1);
    } else {
        animation_select_second_phase(0x50);
        animation_advance((byte *)a);
        wind_boss_hover(arg0, arg1, 2);
        animation_advance((byte *)a);
        wind_boss_hover(arg0, arg1, 2);
        animation_advance((byte *)a);
        wind_boss_hover(arg0, arg1, 2);
        animation_advance((byte *)a);
        wind_boss_hover(arg0, arg1, 2);
    }
    field_802F6324.field44 = 0;
    field_802F63A4.field44 = 0;
    field_802F6424.field44 = 0;
    field_802F64A4.field44 = 0;
    field_802F6524.field44 = 0;
    field_802F65A4.field44 = 0;
    animation_select_stream(1, 0);
}
