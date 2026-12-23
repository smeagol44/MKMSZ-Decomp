#include "draw_brightness.h"
#include "frame_camera.h"
#include "resource_calls.h"
#include "action_calls.h"
#include "matrix_ops.h"
/* Task 8B W1. Stage setup processes next to stage_start.c: they reset the
 * arena, load resources with raw_file_load and create the stage's first
 * actors and processes. Struct views are local observations. */
extern void draw_begin_frame(void), reset_image_slots(void), func_80064930(void);
extern void arena_hard_reset(void), arena_cursor_reset(void), arena_rewind(u32);
extern u32 arena_bump_alloc(u32);
extern int raw_file_load(int, void *);
extern void load_image_package(byte *), stage_set_texture_package(byte *);
extern void scene_link_tables(byte *, byte *, Bounds **, void *, void *);
extern void func_800707CC(int, int, int), actor_reset_world_state(void), stage_create_player(void);
extern Actor *actor_alloc(void);
extern void scene_publish_layer_offsets(int), scene_animate_layer_actor(void);
extern int display_wait_for_swap_idle(int);
extern void gameplay_hud(void), actor_separation_process(void), draw_item_status_loop(void);
extern void wess_queue_music_level(signed char), wess_queue_sfx_level(signed char);
extern void func_800707EC(void *), func_800707FC(void *, int);
extern void scene_update_layer_origins(void), test_arena_create_opponent(void);
extern void transform_install_rotation(void *);
extern void transform_install_translation(void *);
extern short g_stage_selector, field_800C11F8;
extern short field_800A5FA4, field_800A5FA6;
extern u16 field_800EED78, field_800A5FA8, field_802ECE18;
extern byte field_802C1870[];
extern int field_800EEC1C, field_8009A90C, stage_id, field_8009A9C8;
extern int field_8009A618, field_8009A61C, field_8009A9D0, view_scale, view_divisor;
extern int field_8009A630, field_8009A918, field_8009A91C, field_800BF298[];
extern byte *field_80291C10, *field_80111EA8, *field_802E82B4, *field_802E6E40;
extern Bounds *scene_objects;
extern byte field_800BF28C[], field_802C1B60[], field_800B182C[], field_800B1808[];
extern Actor *field_802C0DA0;
extern Controller *field_801AE548;
typedef struct {
    int value;
    byte pad[8];
} StageWord;
extern StageWord field_800A0284[];
extern int field_80111E44[3];
extern int field_80111E1C, field_80111E20, field_8009A900, field_8009A914;
extern int field_802E6E44;
extern u32 texture_mode, field_800C11D8;
extern byte *field_800EEB8C, *field_80112014;
extern byte field_802E7240[], field_802C1798[], field_800C2570[];
extern Transform view_matrix;
extern int field_8009A5F4[3];
extern short field_8009A604[3];
extern short field_800EEC20, field_802C1A04, field_802E6E4C, field_802C100A;
extern int field_802E82AC;
typedef struct {
    int size;
    byte pad[0x44];
} Record48;
typedef struct {
    byte pad[0x71C];
    int field71C;
} ControllerTail;
extern void stage_state_init(void), story_show_book_or_credits(int), title_menu_run(void), stage_loading_panel_process(void);
extern void release_transient_image_slots(void), sfx_stop_all(void), stage_color_stub(int, int, int);
extern void osInvalICache(void *, int), osInvalDCache(void *, int);
extern void *fill_bytes_signed_count(void *, int, int);
extern u32 arena_next_payload_peek(void);
extern void stage_enable_gameplay(void), demo_enable_gameplay(void), overlay_target_802ECE78(void);
extern void overlay_target_802ECE30(void);
/* 802F2200..802F2230 is cleared after loading overlay 0x9B (bridge labels
 * live in it). A second label at 802F2230: with one symbol GCC reuses the
 * end address; the ROM rematerializes it, as in stage_start.c. */
extern byte field_802F2200[], field_802F2230[], overlay_end_802F2230[];
extern byte bridge_802F2224, field_80291C0C;
extern short field_8009AFF6, field_800C255A;
extern int field_802E72C8, field_8009A8E4, field_8009A8DC;
extern u32 field_802E822C;
extern byte *field_802909AC, *field_800C271C, *field_800C25C4;
extern byte field_8009A8AC[], field_802C1A00[], field_802E82A0[], field_801AE680[], field_802C1144[];
extern Bounds *field_802ECD70, *field_801AE460;
extern Actor *field_802C1900, *field_802C19C8;
typedef struct {
    byte pad[0x88];
    u16 scale_x, scale_y;
} ActorScale;
/* Observed: stage setup that sets stage_id 7, resets the arena, loads
 * resource files 0x40, 0x5D, 0x3F, 0x87, 0x3D, 0x3E, 0x41 and 0x3B, builds
 * the model table with scene_link_tables, creates the root and one scenery
 * actor and starts the usual processes. The store order of the first block
 * is the one that reproduces the ROM schedule (see docs/campaigns/tasks/task8b/W1.md). */
void stage_start_fire_god_room(void)
{
    volatile int probe; /* stack slot written with constants below; purpose unknown */
    byte info[0x28];
    byte *first, *second, *table;
    int i;
    field_800EEC1C = 1;
    field_8009A90C = 1;
    field_800C11F8 = 0;
    field_8009A9D0 = 0;
    g_stage_selector = 1;
    stage_id = 7;
    field_8009A914 = 2;
    view_scale = 0x200;
    field_80111E1C = 0x80010000;
    field_80111E20 = 0x7FFF0000;
    field_80111E44[1] = 0xFFFF0000;
    view_divisor = 0x100;
    field_8009A900 = 0x10000;
    view_scale = 0x258;
    stage_id = 7;
    field_8009A914 = 2;
    field_8009A9C8 = 3;
    draw_begin_frame();
    draw_begin_frame();
    field_802E6E44 = 0;
    texture_mode = 0;
    arena_hard_reset();
    arena_cursor_reset();
    arena_cursor_reset();
    reset_image_slots();
    table = (byte *)arena_bump_alloc(file_unpacked_size(0x40));
    raw_file_load(0x40, table);
    load_image_package(table);
    arena_rewind((u32)table);
    table = (byte *)arena_bump_alloc(file_unpacked_size(0x5D));
    raw_file_load(0x5D, table);
    load_image_package(table);
    arena_cursor_reset();
    {
        byte *text = (byte *)arena_bump_alloc(file_unpacked_size(0x3F));
        raw_file_load(0x3F, text);
        stage_set_texture_package(text);
    }
    func_80064930();
    wess_queue_music_level(field_800A5FA6 * 127 / 100);
    wess_queue_sfx_level(field_800A5FA4 * 127 / 100);
    *(int *)field_802C1870 = 0x100;
    field_802C1870[11] = 1;
    field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
    raw_file_load(0x87, field_80291C10);
    first = (byte *)arena_bump_alloc(file_unpacked_size(0x3D));
    raw_file_load(0x3D, first);
    field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x3E));
    raw_file_load(0x3E, field_802E82B4);
    second = (byte *)arena_bump_alloc(file_unpacked_size(0x41));
    raw_file_load(0x41, second);
    field_80111EA8 = (byte *)arena_bump_alloc(file_unpacked_size(0x3B));
    raw_file_load(0x3B, field_80111EA8);
    scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    probe = sizeof(Controller);
    probe = sizeof(Actor);
    probe = 0xFA98;
    field_800C11D8 = 0;
    field_800EEB8C = field_80112014;
    func_800707EC(info);
    field_800BF298[4] = 0x1000;
    field_800BF298[5] = 0x4800;
    field_800BF298[6] = 0x400;
    field_800BF298[2] = 0x80000;
    field_800BF298[3] = 0x80000;
    field_800BF298[5] = 0x8800;
    field_800BF298[0] = field_800A0284[stage_id].value;
    field_800BF298[1] = 0;
    field_8009A918 = field_800A0284[stage_id].value;
    func_800707EC(field_802E7240);
    func_800707EC(field_802C1798);
    func_800707EC(field_800C2570);
    func_800707FC(field_802E7240, 0);
    func_800707FC(field_802C1798, 0);
    func_800707FC(field_800C2570, 0);
    field_800EEC20 = 0;
    transform_set_translation(&view_matrix, field_8009A5F4);
    transform_rotation_yxz(field_8009A604, &view_matrix);
    transform_install_rotation(&view_matrix);
    transform_install_translation(&view_matrix);
    field_802C1A04 = 1;
    for (i = 0; i < 32; i++) {
        g_current_controller->args[5] = (i / 2) << 5;
        g_current_controller->args[6] = (i / 3) << 5;
        g_current_controller->args[7] = (i / 4 + 2) * 2;
        ((ControllerTail *)g_current_controller)->field71C = (i % 3 + 2) * 2;
    }
    active_actors = field_802C0DA0 = actor_alloc();
    field_802E82AC = 0;
    for (i = 0; i < field_8009A630 && i < 256; i++)
        if (((Record48 *)scene_objects)[i].size) field_802E82AC += ((Record48 *)scene_objects)[i].size;
    field_802C0DA0 = actor_alloc();
    actor_list_insert(field_802C0DA0, &active_actors);
    g_player_controller = 0;
    player_actor = 0;
    field_802C0DA0->render = 0x80;
    field_802C0DA0->leaf_model = 1;
    field_802C0DA0->base = field_802E6E40;
    field_802C0DA0->bounds = scene_objects;
    stage_create_player();
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, scene_animate_layer_actor);
    controller_clone_alloc(0x15, scene_update_layer_origins);
    test_arena_create_opponent();
    field_800EED78 = 4;
    field_802E6E4C = 0x40;
    field_802C100A = 1;
    field_802ECE18 = 2;
    palette_upload(field_800B182C, 0x100, 0x8A, 0);
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    display_wait_for_swap_idle(0);
    field_801AE548 = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    field_8009A91C = 0;
    difficulty = field_800A5FA8;
    controller_clone_alloc(0x101, stage_fade_in);
    field_8009A9D0 = 1;
    controller_exit_current();
}

void stage_start_bridge(void)
{
    int unused[2]; /* keeps the ROM 0x68-byte frame; purpose unknown */
    byte info[0x28];
    byte *first, *second, *table;
    int size, saved;
    Actor **list;
    stage_state_init();
    if (field_8009AFF6) field_802ECE18 = 0x19;
    if (g_stage_selector == 0 && !field_8009AFF6) {
        field_800C11F8 = 0;
        if (!field_80291C0C) {
            story_show_book_or_credits(0xA);
            title_menu_run();
        }
        field_80291C0C = 0;
    }
    if (!field_802E72C8)
        g_current_controller->arg0 = 8;
    else
        g_current_controller->arg0 = -1;
    stage_color_stub(0xFF, 0xFF, 0);
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 8;
    view_scale = 0x258;
    field_8009A9C8 = 0x1E;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!field_802E72C8) {
        arena_hard_reset();
        arena_cursor_reset();
        bridge_802F2224 = 0;
        raw_file_load(0x9B, (byte *)overlay_target_802ECE30);
        size = overlay_end_802F2230 - (byte *)overlay_target_802ECE30;
        osInvalICache((byte *)overlay_target_802ECE30, size);
        osInvalDCache((byte *)overlay_target_802ECE30, size);
        size = field_802F2230 - field_802F2200;
        fill_bytes_signed_count(field_802F2200, 0, size);
        arena_cursor_reset();
        reset_image_slots();
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x2B));
        raw_file_load(0x2B, table);
        load_image_package(table);
        arena_rewind((u32)table);
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x5D));
        raw_file_load(0x5D, table);
        load_image_package(table);
        arena_cursor_reset();
        {
            byte *text = (byte *)arena_bump_alloc(file_unpacked_size(0x2A));
            raw_file_load(0x2A, text);
            stage_set_texture_package(text);
        }
        field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, field_80291C10);
        func_80064930();
        field_802E822C = arena_next_payload_peek();
    } else {
        arena_rewind(field_802E822C);
    }
    wess_queue_music_level(field_800A5FA6 * 127 / 100);
    wess_queue_sfx_level(field_800A5FA4 * 127 / 100);
    sfx_stop_all();
    first = (byte *)arena_bump_alloc(file_unpacked_size(0x28));
    raw_file_load(0x28, first);
    field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x29));
    raw_file_load(0x29, field_802E82B4);
    second = (byte *)arena_bump_alloc(file_unpacked_size(0x2C));
    raw_file_load(0x2C, second);
    field_80111EA8 = (byte *)arena_bump_alloc(file_unpacked_size(0x26));
    raw_file_load(0x26, field_80111EA8);
    if (field_8009AFF6) {
        field_802909AC = (byte *)arena_bump_alloc(file_unpacked_size(0x9A));
        raw_file_load(0x9A, field_802909AC);
    }
    scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    field_800C11D8 = 0;
    field_800EEB8C = field_80112014;
    func_800707EC(info);
    field_800BF298[4] = 0x1000;
    field_800BF298[5] = 0x4800;
    field_800BF298[6] = 0x400;
    field_800BF298[2] = 0x80000;
    field_800BF298[3] = 0x80000;
    field_800BF298[5] = 0x8800;
    field_800BF298[0] = field_800A0284[stage_id].value;
    field_800BF298[1] = 0;
    field_8009A918 = field_800A0284[stage_id].value;
    list = &active_actors;
    *list = field_802C0DA0 = actor_alloc();
    field_802C0DA0 = actor_alloc();
    actor_list_insert(field_802C0DA0, list);
    field_802C0DA0->render = 0x80;
    field_802C0DA0->leaf_model = 1;
    field_802C0DA0->base = field_802E6E40;
    field_802C0DA0->bounds = scene_objects;
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    g_player_controller = 0;
    player_actor = 0;
    stage_create_player();
    field_80111E44[0] = player_actor->x - field_80111DF0.bias_x - (field_80111DF0.width << 7);
    field_80111E44[1] = player_actor->y - field_8009A8E4 - field_80111DF0.bias_y - (field_80111DF0.height << 7);
    field_80111E44[2] = player_actor->z - (view_scale << 8);
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, scene_animate_layer_actor);
    controller_clone_alloc(0x15, scene_update_layer_origins);
    saved = field_8009A630;
    first = (byte *)arena_bump_alloc(file_unpacked_size(0x59));
    raw_file_load(0x59, first);
    field_800C271C = (byte *)arena_bump_alloc(file_unpacked_size(0x5A));
    raw_file_load(0x5A, field_800C271C);
    scene_link_tables(first, 0, &field_802ECD70, field_802C1A00, field_802E82A0);
    field_802C0DA0 = actor_alloc();
    actor_list_insert(field_802C0DA0, list);
    field_802C0DA0->render = 0x80;
    field_802C0DA0->flags = 0x60;
    field_802C0DA0->leaf_model = 1;
    field_802C0DA0->base = field_802E6E40;
    field_802C0DA0->bounds = field_802ECD70;
    field_8009A8DC = 0;
    ((ActorScale *)field_802C0DA0)->scale_x = 0x70;
    ((ActorScale *)field_802C0DA0)->scale_y = 0x70;
    field_802C0DA0->x = 0x154A79;
    field_802C0DA0->y = -0x500;
    field_802C0DA0->z = 0;
    field_802C0DA0->yaw = 0x400;
    field_802C1900 = field_802C0DA0;
    field_8009A630 = saved;
    if (!(bridge_802F2224 & 8)) {
        first = (byte *)arena_bump_alloc(file_unpacked_size(0x2E));
        raw_file_load(0x2E, first);
        field_800C25C4 = (byte *)arena_bump_alloc(file_unpacked_size(0x2F));
        raw_file_load(0x2F, field_800C25C4);
        scene_link_tables(first, 0, &field_801AE460, field_801AE680, field_802C1144);
        field_802C0DA0 = actor_alloc();
        actor_list_insert(field_802C0DA0, list);
        field_8009A630 = saved;
        field_802C0DA0->render = 0x80;
        field_802C0DA0->flags = 0x60;
        field_802C0DA0->leaf_model = 1;
        field_802C0DA0->base = field_802E6E40;
        field_802C0DA0->bounds = field_801AE460;
        ((ActorScale *)field_802C0DA0)->scale_x = 0x80;
        ((ActorScale *)field_802C0DA0)->scale_y = 0x80;
        field_802C0DA0->x = 0xFFFC76EA;
        field_802C0DA0->y = 0x97E00;
        field_802C0DA0->z = 0;
        field_802C0DA0->yaw = 0;
        field_802C19C8 = field_802C0DA0;
    }
    overlay_target_802ECE78();
    field_801AE548 = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    field_800C255A = 0;
    difficulty = field_800A5FA8;
    controller_clone_alloc(0x101, stage_fade_in);
    field_8009A9D0 = 1;
    if (field_802ECE18 != 0x19)
        controller_clone_alloc(0x75, stage_enable_gameplay);
    else
        controller_clone_alloc(0x75, demo_enable_gameplay);
    controller_exit_current();
}
