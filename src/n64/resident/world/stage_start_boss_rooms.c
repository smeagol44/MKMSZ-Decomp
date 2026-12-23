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
extern short g_stage_selector, stage_reload_pending;
extern short effects_volume, music_volume;
extern u16 field_800EED78, difficulty_setting, game_mode;
extern byte music_track_params[];
extern int gameplay_hold, field_8009A90C, stage_id, frame_hold_count;
extern int field_8009A618, field_8009A61C, frame_loop_enabled, view_scale, view_divisor;
extern int scene_object_count, field_8009A918, field_8009A91C, camera_origin[];
extern byte *player_package, *field_80111EA8, *field_802E82B4, *scene_tree;
extern Bounds *scene_objects;
extern byte field_800BF28C[], field_802C1B60[], field_800B182C[], field_800B1808[];
extern Actor *scene_actors;
extern Controller *boss_controller;
typedef struct {
    int value;
    byte pad[8];
} StageWord;
extern StageWord stage_start_rows[];
extern int view_position[3];
extern int trigger_window_min_y, trigger_window_max_y, field_8009A900, stage_view_mode;
extern int field_802E6E44;
extern u32 texture_mode, field_800C11D8;
extern byte *decode_cursor, *decode_buffer;
extern byte field_802E7240[], field_802C1798[], field_800C2570[];
extern Transform view_matrix;
extern int field_8009A5F4[3];
extern short field_8009A604[3];
extern short field_800EEC20, gameplay_started, field_802E6E4C, field_802C100A;
extern int field_802E82AC;
typedef struct {
    int size;
    byte pad[0x44];
} Record48;
typedef struct {
    byte pad[0x71C];
    int field71C;
} ControllerTail;
extern void stage_state_init(void), story_show_book_or_credits(int), stage_save_menu_run(void), stage_loading_panel_process(void);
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
extern short input_tape_mode, loading_text_active;
extern int stage_setup_count, view_height_above_floor, prison_bridge_boss_active;
extern u32 stage_arena_mark;
extern byte *field_802909AC, *field_800C271C, *field_800C25C4;
extern byte field_8009A8AC[], field_802C1A00[], field_802E82A0[], field_801AE680[], field_802C1144[];
extern Bounds *prison_bridge_boss_pose, *bridge_boss_pose;
extern Actor *encounter_actor, *bridge_boss_actor;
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
    gameplay_hold = 1;
    field_8009A90C = 1;
    stage_reload_pending = 0;
    frame_loop_enabled = 0;
    g_stage_selector = 1;
    stage_id = 7;
    stage_view_mode = 2;
    view_scale = 0x200;
    trigger_window_min_y = 0x80010000;
    trigger_window_max_y = 0x7FFF0000;
    view_position[1] = 0xFFFF0000;
    view_divisor = 0x100;
    field_8009A900 = 0x10000;
    view_scale = 0x258;
    stage_id = 7;
    stage_view_mode = 2;
    frame_hold_count = 3;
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
    wess_queue_music_level(music_volume * 127 / 100);
    wess_queue_sfx_level(effects_volume * 127 / 100);
    *(int *)music_track_params = 0x100;
    music_track_params[11] = 1;
    player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
    raw_file_load(0x87, player_package);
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
    decode_cursor = decode_buffer;
    func_800707EC(info);
    camera_origin[4] = 0x1000;
    camera_origin[5] = 0x4800;
    camera_origin[6] = 0x400;
    camera_origin[2] = 0x80000;
    camera_origin[3] = 0x80000;
    camera_origin[5] = 0x8800;
    camera_origin[0] = stage_start_rows[stage_id].value;
    camera_origin[1] = 0;
    field_8009A918 = stage_start_rows[stage_id].value;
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
    gameplay_started = 1;
    for (i = 0; i < 32; i++) {
        g_current_controller->args[5] = (i / 2) << 5;
        g_current_controller->args[6] = (i / 3) << 5;
        g_current_controller->args[7] = (i / 4 + 2) * 2;
        ((ControllerTail *)g_current_controller)->field71C = (i % 3 + 2) * 2;
    }
    active_actors = scene_actors = actor_alloc();
    field_802E82AC = 0;
    for (i = 0; i < scene_object_count && i < 256; i++)
        if (((Record48 *)scene_objects)[i].size) field_802E82AC += ((Record48 *)scene_objects)[i].size;
    scene_actors = actor_alloc();
    actor_list_insert(scene_actors, &active_actors);
    g_player_controller = 0;
    player_actor = 0;
    scene_actors->render = 0x80;
    scene_actors->leaf_model = 1;
    scene_actors->base = scene_tree;
    scene_actors->bounds = scene_objects;
    stage_create_player();
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, scene_animate_layer_actor);
    controller_clone_alloc(0x15, scene_update_layer_origins);
    test_arena_create_opponent();
    field_800EED78 = 4;
    field_802E6E4C = 0x40;
    field_802C100A = 1;
    game_mode = 2;
    palette_upload(field_800B182C, 0x100, 0x8A, 0);
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    display_wait_for_swap_idle(0);
    boss_controller = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    field_8009A91C = 0;
    difficulty = difficulty_setting;
    controller_clone_alloc(0x101, stage_fade_in);
    frame_loop_enabled = 1;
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
    if (input_tape_mode) game_mode = 0x19;
    if (g_stage_selector == 0 && !input_tape_mode) {
        stage_reload_pending = 0;
        if (!field_80291C0C) {
            story_show_book_or_credits(0xA);
            stage_save_menu_run();
        }
        field_80291C0C = 0;
    }
    if (!stage_setup_count)
        g_current_controller->arg0 = 8;
    else
        g_current_controller->arg0 = -1;
    stage_color_stub(0xFF, 0xFF, 0);
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 8;
    view_scale = 0x258;
    frame_hold_count = 0x1E;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!stage_setup_count) {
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
        player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, player_package);
        func_80064930();
        stage_arena_mark = arena_next_payload_peek();
    } else {
        arena_rewind(stage_arena_mark);
    }
    wess_queue_music_level(music_volume * 127 / 100);
    wess_queue_sfx_level(effects_volume * 127 / 100);
    sfx_stop_all();
    first = (byte *)arena_bump_alloc(file_unpacked_size(0x28));
    raw_file_load(0x28, first);
    field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x29));
    raw_file_load(0x29, field_802E82B4);
    second = (byte *)arena_bump_alloc(file_unpacked_size(0x2C));
    raw_file_load(0x2C, second);
    field_80111EA8 = (byte *)arena_bump_alloc(file_unpacked_size(0x26));
    raw_file_load(0x26, field_80111EA8);
    if (input_tape_mode) {
        field_802909AC = (byte *)arena_bump_alloc(file_unpacked_size(0x9A));
        raw_file_load(0x9A, field_802909AC);
    }
    scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    field_800C11D8 = 0;
    decode_cursor = decode_buffer;
    func_800707EC(info);
    camera_origin[4] = 0x1000;
    camera_origin[5] = 0x4800;
    camera_origin[6] = 0x400;
    camera_origin[2] = 0x80000;
    camera_origin[3] = 0x80000;
    camera_origin[5] = 0x8800;
    camera_origin[0] = stage_start_rows[stage_id].value;
    camera_origin[1] = 0;
    field_8009A918 = stage_start_rows[stage_id].value;
    list = &active_actors;
    *list = scene_actors = actor_alloc();
    scene_actors = actor_alloc();
    actor_list_insert(scene_actors, list);
    scene_actors->render = 0x80;
    scene_actors->leaf_model = 1;
    scene_actors->base = scene_tree;
    scene_actors->bounds = scene_objects;
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    g_player_controller = 0;
    player_actor = 0;
    stage_create_player();
    view_position[0] = player_actor->x - stage_camera.bias_x - (stage_camera.width << 7);
    view_position[1] = player_actor->y - view_height_above_floor - stage_camera.bias_y - (stage_camera.height << 7);
    view_position[2] = player_actor->z - (view_scale << 8);
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, scene_animate_layer_actor);
    controller_clone_alloc(0x15, scene_update_layer_origins);
    saved = scene_object_count;
    first = (byte *)arena_bump_alloc(file_unpacked_size(0x59));
    raw_file_load(0x59, first);
    field_800C271C = (byte *)arena_bump_alloc(file_unpacked_size(0x5A));
    raw_file_load(0x5A, field_800C271C);
    scene_link_tables(first, 0, &prison_bridge_boss_pose, field_802C1A00, field_802E82A0);
    scene_actors = actor_alloc();
    actor_list_insert(scene_actors, list);
    scene_actors->render = 0x80;
    scene_actors->flags = 0x60;
    scene_actors->leaf_model = 1;
    scene_actors->base = scene_tree;
    scene_actors->bounds = prison_bridge_boss_pose;
    prison_bridge_boss_active = 0;
    ((ActorScale *)scene_actors)->scale_x = 0x70;
    ((ActorScale *)scene_actors)->scale_y = 0x70;
    scene_actors->x = 0x154A79;
    scene_actors->y = -0x500;
    scene_actors->z = 0;
    scene_actors->yaw = 0x400;
    encounter_actor = scene_actors;
    scene_object_count = saved;
    if (!(bridge_802F2224 & 8)) {
        first = (byte *)arena_bump_alloc(file_unpacked_size(0x2E));
        raw_file_load(0x2E, first);
        field_800C25C4 = (byte *)arena_bump_alloc(file_unpacked_size(0x2F));
        raw_file_load(0x2F, field_800C25C4);
        scene_link_tables(first, 0, &bridge_boss_pose, field_801AE680, field_802C1144);
        scene_actors = actor_alloc();
        actor_list_insert(scene_actors, list);
        scene_object_count = saved;
        scene_actors->render = 0x80;
        scene_actors->flags = 0x60;
        scene_actors->leaf_model = 1;
        scene_actors->base = scene_tree;
        scene_actors->bounds = bridge_boss_pose;
        ((ActorScale *)scene_actors)->scale_x = 0x80;
        ((ActorScale *)scene_actors)->scale_y = 0x80;
        scene_actors->x = 0xFFFC76EA;
        scene_actors->y = 0x97E00;
        scene_actors->z = 0;
        scene_actors->yaw = 0;
        bridge_boss_actor = scene_actors;
    }
    overlay_target_802ECE78();
    boss_controller = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    loading_text_active = 0;
    difficulty = difficulty_setting;
    controller_clone_alloc(0x101, stage_fade_in);
    frame_loop_enabled = 1;
    if (game_mode != 0x19)
        controller_clone_alloc(0x75, stage_enable_gameplay);
    else
        controller_clone_alloc(0x75, demo_enable_gameplay);
    controller_exit_current();
}
