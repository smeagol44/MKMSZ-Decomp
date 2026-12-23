#include "model_grid.h"
#include "draw_brightness.h"
#include "frame_camera.h"
#include "resource_calls.h"
#include "action_calls.h"
#include "actor_slots.h"
/* Stage start process. Overlay code is loaded at the shared base, then
 * entered through fixed overlay addresses. */
extern void overlay_target_802ECE30(void), overlay_target_802EE650(void),
    overlay_target_802EDF2C(void), overlay_target_802EEF28(void);
extern byte field_802F1A80[], field_802F1AE0[];
/* A second label at 802F1AE0. With one symbol GCC keeps the end address
 * live across the calls; the ROM rematerializes it, as separate segment
 * symbols would. Hypothesis only. */
extern byte overlay_end_802F1AE0[];
extern void stage_state_init(void), wess_stop_all(void), story_show_book_or_credits(int), stage_loading_panel_process(void);
extern void draw_begin_frame(void), release_transient_image_slots(void), reset_image_slots(void), func_80064930(void);
extern void arena_hard_reset(void), arena_cursor_reset(void), arena_rewind(u32);
extern u32 arena_bump_alloc(u32), arena_next_payload_peek(void);
extern int raw_file_load(int, void *);
extern void osInvalICache(void *, int), osInvalDCache(void *, int);
extern void *fill_bytes_signed_count(void *, int, int);
extern void load_image_package(byte *), stage_set_texture_package(byte *);
extern void scene_link_tables(byte *, byte *, Bounds **, void *, void *);
extern void func_800707CC(int, int, int), actor_reset_world_state(void), stage_create_player(void);
extern Actor *actor_alloc(void);
extern void scene_publish_layer_offsets(int), scene_animate_layer_actor(void);
extern int display_wait_for_swap_idle(int);
extern void enemy_command_interpret(void), mark_nearest_enemy_by_x(void), cull_offscreen_enemies(void), gameplay_hud(void),
    actor_separation_process(void), draw_item_status_loop(void), stage_enable_gameplay(void);
extern void wess_queue_music_level(signed char), wess_queue_sfx_level(signed char);
extern void wess_play_tagged_event_with_params(int, int, int);
extern short g_stage_selector, stage_reload_pending, undead_scorpion_flag, field_802C1A8C, loading_text_active;
extern short effects_volume, music_volume;
extern u16 field_800EED78, difficulty_setting;
extern byte field_80291C0C, music_track_params[];
extern int gameplay_hold, view_height_above_floor, field_8009A90C, stage_id, frame_hold_count;
extern int stage_setup_count, field_8009A618, field_8009A61C, frame_loop_enabled, view_scale;
extern byte *player_package, *field_802E6E48, *field_801AE46C, *field_800C11B8, *pickup_resources,
    *field_80111EA8, *field_802E82B4, *scene_tree;
extern u32 stage_arena_mark;
extern Bounds *scene_objects;
extern byte field_800BF28C[], field_802C1B60[], field_800B182C[], field_800B1808[],
    field_8009A8AC[], field_800B2D40[];
extern byte *enemy_command_script;
extern Actor *scene_actors;
extern Controller *boss_controller;
extern int view_position[3];

void stage_start_temple(void)
{
    /* Only the first word of this frame block is written. */
    volatile struct { int size; byte rest[0x2C]; } info;
    byte *first, *second, *table;
    int size;
    Actor **list;
    stage_state_init();
    wess_stop_all();
    field_80291C0C = 0;
    field_802C1A8C = 0;
    if (g_stage_selector == 0) {
        stage_reload_pending = 0;
        story_show_book_or_credits(0x12);
        undead_scorpion_flag = 0;
        g_stage_selector = 1;
        gameplay_hold = 1;
        field_802C1A8C = 1;
    }
    wess_stop_all();
    if (field_802C1A8C)
        g_current_controller->arg0 = 0;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    view_height_above_floor = 0x8C00;
    field_8009A90C = 0;
    stage_id = 0;
    frame_hold_count = 3;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!stage_setup_count) {
        arena_hard_reset();
        arena_cursor_reset();
        raw_file_load(0xA0, (byte *)overlay_target_802ECE30);
        size = overlay_end_802F1AE0 - (byte *)overlay_target_802ECE30;
        osInvalICache((byte *)overlay_target_802ECE30, size);
        osInvalDCache((byte *)overlay_target_802ECE30, size);
        size = field_802F1AE0 - field_802F1A80;
        fill_bytes_signed_count(field_802F1A80, 0, size);
        arena_cursor_reset();
        reset_image_slots();
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x64));
        raw_file_load(0x64, table);
        load_image_package(table);
        arena_rewind((u32)table);
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x5D));
        raw_file_load(0x5D, table);
        load_image_package(table);
        arena_cursor_reset();
        func_80064930();
        {
            byte *text = (byte *)arena_bump_alloc(file_unpacked_size(0x63));
            raw_file_load(0x63, text);
            stage_set_texture_package(text);
        }
        player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, player_package);
        field_802E6E48 = player_package;
        field_801AE46C = (byte *)arena_bump_alloc(file_unpacked_size(0x89));
        raw_file_load(0x89, field_801AE46C);
        field_800C11B8 = (byte *)arena_bump_alloc(file_unpacked_size(0x8A));
        raw_file_load(0x8A, field_800C11B8);
        pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x60));
        raw_file_load(0x60, pickup_resources);
        field_80111EA8 = (byte *)arena_bump_alloc(file_unpacked_size(0x66));
        raw_file_load(0x66, field_80111EA8);
        stage_arena_mark = arena_next_payload_peek();
        overlay_target_802ECE30();
        stage_setup_count = 1;
    } else {
        arena_rewind(stage_arena_mark);
    }
    first = (byte *)arena_bump_alloc(file_unpacked_size(0x61));
    raw_file_load(0x61, first);
    field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x62));
    raw_file_load(0x62, field_802E82B4);
    second = (byte *)arena_bump_alloc(file_unpacked_size(0x65));
    raw_file_load(0x65, second);
    scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    info.size = sizeof(Controller);
    info.size = sizeof(Actor);
    info.size = 0xFA98;
    list = &active_actors;
    *list = scene_actors = actor_alloc();
    scene_actors = actor_alloc();
    actor_list_insert(scene_actors, list);
    field_800EED78 = 4;
    g_player_controller = 0;
    player_actor = 0;
    scene_actors->render = 0x80;
    scene_actors->leaf_model = 1;
    scene_actors->base = scene_tree;
    scene_actors->bounds = scene_objects;
    stage_create_player();
    if (field_802C1A8C) {
        player_actor->flags |= 0x20;
        controller_clone_alloc(0x15, overlay_target_802EDF2C);
    }
    view_position[0] = player_actor->x - stage_camera.bias_x - (stage_camera.width << 7);
    view_position[1] = player_actor->y - view_height_above_floor - stage_camera.bias_y - (stage_camera.height << 7);
    view_position[2] = player_actor->z - (view_scale << 8);
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, scene_animate_layer_actor);
    overlay_target_802EE650();
    enemy_command_script = field_800B2D40;
    palette_upload(field_800B182C, 0x100, 0x8A, 0);
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    display_wait_for_swap_idle(0);
    controller_clone_alloc(0x70, enemy_command_interpret);
    controller_clone_alloc(0x15, mark_nearest_enemy_by_x);
    controller_clone_alloc(0x15, cull_offscreen_enemies);
    controller_clone_alloc(0x15, overlay_target_802EEF28);
    boss_controller = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = difficulty_setting;
    draw_set_brightness(0);
    controller_clone_alloc(0x101, stage_fade_in);
    loading_text_active = 0;
    frame_loop_enabled = 1;
    wess_queue_music_level(music_volume * 127 / 100);
    wess_queue_sfx_level(effects_volume * 127 / 100);
    *(int *)music_track_params = 0x100;
    music_track_params[11] = 1;
    wess_play_tagged_event_with_params(0x210, 1, (int)music_track_params);
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}

extern void overlay_target_802EFFA8(void), overlay_target_802EFBE4(void);
extern byte field_802F5E20[], field_802F5E50[], overlay_end_802F5E50[];
extern void stage_save_menu_run(void);
extern int earth_boss_active, scene_object_count;
extern byte *field_800C271C, *field_801AE470, *earth_boss_file, *field_801114F0;
extern Bounds *earth_boss_pose;
extern byte field_802C1A00[], field_802E82A0[], field_800B2EB8[];
extern Actor *encounter_actor;
extern u16 field_800A1694;

void stage_start_earth(void)
{
    volatile struct { int size; byte rest[0x2C]; } info;
    byte *first, *second, *table;
    int size, saved;
    Actor **list;
    stage_state_init();
    wess_stop_all();
    if (g_stage_selector == 0) {
        stage_reload_pending = 0;
        if (!field_80291C0C) {
            story_show_book_or_credits(0x19);
            stage_save_menu_run();
        }
        field_80291C0C = 0;
        g_stage_selector = 1;
    }
    if (!stage_setup_count && g_stage_selector == 1)
        g_current_controller->arg0 = 3;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 3;
    view_height_above_floor = 0x9400;
    frame_hold_count = 0x1E;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!stage_setup_count) {
        arena_hard_reset();
        arena_cursor_reset();
        raw_file_load(0x9C, (byte *)overlay_target_802ECE30);
        size = overlay_end_802F5E50 - (byte *)overlay_target_802ECE30;
        osInvalICache((byte *)overlay_target_802ECE30, size);
        osInvalDCache((byte *)overlay_target_802ECE30, size);
        size = field_802F5E50 - field_802F5E20;
        fill_bytes_signed_count(field_802F5E20, 0, size);
        arena_cursor_reset();
        reset_image_slots();
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x34));
        raw_file_load(0x34, table);
        load_image_package(table);
        arena_rewind((u32)table);
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x5D));
        raw_file_load(0x5D, table);
        load_image_package(table);
        arena_cursor_reset();
        func_80064930();
        {
            byte *text = (byte *)arena_bump_alloc(file_unpacked_size(0x33));
            raw_file_load(0x33, text);
            stage_set_texture_package(text);
        }
        player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, player_package);
        pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x30));
        raw_file_load(0x30, pickup_resources);
        stage_arena_mark = arena_next_payload_peek();
        overlay_target_802EFFA8();
        stage_setup_count = 1;
    } else {
        arena_rewind(stage_arena_mark);
    }
    first = (byte *)arena_bump_alloc(file_unpacked_size(0x31));
    raw_file_load(0x31, first);
    field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x32));
    raw_file_load(0x32, field_802E82B4);
    second = (byte *)arena_bump_alloc(file_unpacked_size(0x35));
    raw_file_load(0x35, second);
    scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    info.size = sizeof(Controller);
    info.size = sizeof(Actor);
    info.size = 0xFA98;
    list = &active_actors;
    *list = scene_actors = actor_alloc();
    scene_actors = actor_alloc();
    actor_list_insert(scene_actors, list);
    earth_boss_active = 0;
    scene_actors->base = scene_tree;
    scene_actors->render = 0x80;
    scene_actors->leaf_model = 1;
    scene_actors->bounds = scene_objects;
    if ((g_stage_selector < 5) & (g_stage_selector != -5)) {
        saved = scene_object_count;
        first = (byte *)arena_bump_alloc(file_unpacked_size(0x52));
        raw_file_load(0x52, first);
        field_800C271C = (byte *)arena_bump_alloc(file_unpacked_size(0x53));
        raw_file_load(0x53, field_800C271C);
        scene_link_tables(first, 0, &earth_boss_pose, field_802C1A00, field_802E82A0);
        scene_actors = actor_alloc();
        actor_list_insert(scene_actors, list);
        scene_actors->render = 0x80;
        scene_actors->leaf_model = 1;
        scene_actors->flags = 0x60;
        scene_actors->base = scene_tree;
        scene_actors->bounds = earth_boss_pose;
        scene_actors->x = 0x205A52;
        scene_actors->y = 0xF0000;
        scene_actors->z = 0;
        encounter_actor = scene_actors;
        scene_object_count = saved;
    }
    g_player_controller = 0;
    player_actor = 0;
    stage_create_player();
    view_position[0] = player_actor->x - stage_camera.bias_x - (stage_camera.width << 7);
    view_position[1] = player_actor->y - view_height_above_floor - stage_camera.bias_y - (stage_camera.height << 7);
    view_position[2] = player_actor->z - (view_scale << 8);
    overlay_target_802EFBE4();
    enemy_command_script = field_800B2EB8;
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    palette_upload(field_800B182C, 0x100, 0x8A, 0);
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    display_wait_for_swap_idle(0);
    controller_clone_alloc(0x70, enemy_command_interpret);
    controller_clone_alloc(0x15, mark_nearest_enemy_by_x);
    field_800A1694 = 1;
    controller_clone_alloc(0x15, cull_offscreen_enemies);
    boss_controller = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = difficulty_setting;
    wess_queue_music_level(music_volume * 120 / 100);
    wess_queue_sfx_level(effects_volume * 120 / 100);
    *(int *)music_track_params = 0x100;
    music_track_params[11] = 1;
    wess_play_tagged_event_with_params(g_stage_selector < 5 ? 0x21D : 0x21E, 1, (int)music_track_params);
    if (g_stage_selector != 4) {
        field_801AE470 = (byte *)arena_bump_alloc(file_unpacked_size(0x88));
        raw_file_load(0x88, field_801AE470);
    } else {
        earth_boss_file = (byte *)arena_bump_alloc(file_unpacked_size(0x50));
        raw_file_load(0x50, earth_boss_file);
        field_801114F0 = (byte *)arena_bump_alloc(file_unpacked_size(0x51));
        raw_file_load(0x51, field_801114F0);
    }
    loading_text_active = 0;
    draw_set_brightness(0);
    controller_clone_alloc(0x101, stage_fade_in);
    frame_loop_enabled = 1;
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}

extern short input_tape_mode;
extern u16 game_mode;
extern int view_divisor, view_scale_default, field_8009A918, camera_origin[2];
extern void sfx_stop_all(void), demo_enable_gameplay(void);
extern byte field_802F6860[], field_802F6A20[], overlay_end_802F6A20[], field_800B30E4[];
extern byte *field_802C19DC, *field_802909AC;
typedef struct {
    int value;
    byte pad[8];
} StageWord;
extern StageWord stage_start_rows[];

void stage_start_wind(void)
{
    int unused[2];
    byte *first, *second, *table;
    int size, i;
    Actor **list;
    stage_state_init();
    if (input_tape_mode) game_mode = 0x19;
    if (g_stage_selector == 0 && !input_tape_mode) {
        stage_reload_pending = 0;
        if (!field_80291C0C) {
            story_show_book_or_credits(6);
            stage_save_menu_run();
        }
        field_80291C0C = 0;
    }
    for (i = 399; i >= 0; i--) field_801AE720[i].value = -1;
    if (!stage_setup_count)
        g_current_controller->arg0 = 1;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    sfx_stop_all();
    controller_wait(0x40);
    stage_id = 1;
    view_scale = 1000;
    view_scale_default = 1000;
    frame_hold_count = 3;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!stage_setup_count || g_stage_selector == 9) {
        arena_hard_reset();
        arena_cursor_reset();
        raw_file_load(0xA2, (byte *)overlay_target_802ECE30);
        size = overlay_end_802F6A20 - (byte *)overlay_target_802ECE30;
        osInvalICache((byte *)overlay_target_802ECE30, size);
        osInvalDCache((byte *)overlay_target_802ECE30, size);
        size = field_802F6A20 - field_802F6860;
        fill_bytes_signed_count(field_802F6860, 0, size);
        arena_cursor_reset();
        reset_image_slots();
        if (g_stage_selector != 9) {
            table = (byte *)arena_bump_alloc(file_unpacked_size(0x7E));
            raw_file_load(0x7E, table);
        } else {
            table = (byte *)arena_bump_alloc(file_unpacked_size(0x85));
            raw_file_load(0x85, table);
        }
        load_image_package(table);
        arena_rewind((u32)table);
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x5D));
        raw_file_load(0x5D, table);
        load_image_package(table);
        arena_cursor_reset();
        if (g_stage_selector != 9) {
            table = (byte *)arena_bump_alloc(file_unpacked_size(0x7D));
            raw_file_load(0x7D, table);
        } else {
            table = (byte *)arena_bump_alloc(file_unpacked_size(0x84));
            raw_file_load(0x84, table);
        }
        stage_set_texture_package(table);
        player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, player_package);
        func_80064930();
        stage_arena_mark = arena_next_payload_peek();
    } else {
        arena_rewind(stage_arena_mark);
    }
    wess_queue_music_level(music_volume * 118 / 100);
    wess_queue_sfx_level(effects_volume * 122 / 100);
    sfx_stop_all();
    if (g_stage_selector != 9) {
        first = (byte *)arena_bump_alloc(file_unpacked_size(0x7B));
        raw_file_load(0x7B, first);
        field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x7C));
        raw_file_load(0x7C, field_802E82B4);
        second = (byte *)arena_bump_alloc(file_unpacked_size(0x7F));
        raw_file_load(0x7F, second);
    } else {
        first = (byte *)arena_bump_alloc(file_unpacked_size(0x82));
        raw_file_load(0x82, first);
        field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x83));
        raw_file_load(0x83, field_802E82B4);
        second = (byte *)arena_bump_alloc(file_unpacked_size(0x86));
        raw_file_load(0x86, second);
        field_802C19DC = (byte *)arena_bump_alloc(file_unpacked_size(0x99));
        raw_file_load(0x99, field_802C19DC);
    }
    field_80111EA8 = (byte *)arena_bump_alloc(file_unpacked_size(0x80));
    raw_file_load(0x80, field_80111EA8);
    if (input_tape_mode) {
        field_802909AC = (byte *)arena_bump_alloc(file_unpacked_size(0xA3));
        raw_file_load(0xA3, field_802909AC);
    }
    scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    camera_origin[0] = stage_start_rows[stage_id].value;
    field_8009A918 = 0xFFE4F000;
    camera_origin[1] = 0;
    list = &active_actors;
    *list = scene_actors = actor_alloc();
    scene_actors = actor_alloc();
    actor_list_insert(scene_actors, list);
    g_player_controller = 0;
    player_actor = 0;
    scene_actors->render = 0x80;
    scene_actors->leaf_model = 1;
    scene_actors->base = scene_tree;
    scene_actors->bounds = scene_objects;
    stage_create_player();
    view_position[0] = player_actor->x - stage_camera.bias_x - (stage_camera.width << 7);
    view_position[1] = player_actor->y - view_height_above_floor - stage_camera.bias_y - (stage_camera.height << 7);
    view_position[2] = player_actor->z - (view_scale << 8);
    scene_publish_layer_offsets(0);
    overlay_target_802ECE30();
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    display_wait_for_swap_idle(0);
    controller_clone_alloc(0x15, mark_nearest_enemy_by_x);
    boss_controller = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = difficulty_setting;
    draw_set_brightness(0);
    controller_clone_alloc(0x101, stage_fade_in);
    if (g_stage_selector != 9) {
        enemy_command_script = field_800B30E4;
        controller_clone_alloc(0x70, enemy_command_interpret);
        controller_clone_alloc(0x6F, cull_offscreen_enemies);
    }
    view_divisor = 200;
    model_grid_gate = 0;
    loading_text_active = 0;
    if (game_mode != 0x19)
        controller_clone_alloc(0x75, stage_enable_gameplay);
    else
        controller_clone_alloc(0x75, demo_enable_gameplay);
    controller_exit_current();
}

extern void overlay_target_802ED0F8(void);
extern byte field_802F2DD0[], field_802F2EB0[], overlay_end_802F2EB0[], field_800B2F9C[];
extern u32 texture_mode;

void stage_start_water(void)
{
    int unused[2];
    byte *first, *second, *table;
    int size, i;
    Actor **list;
    stage_state_init();
    if (g_stage_selector == 0) {
        if (!field_80291C0C) {
            story_show_book_or_credits(4);
            stage_save_menu_run();
        }
        field_80291C0C = 0;
        stage_reload_pending = 0;
    }
    if (!stage_setup_count)
        g_current_controller->arg0 = 2;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 2;
    frame_hold_count = 0x1E;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!stage_setup_count) {
        arena_hard_reset();
        arena_cursor_reset();
        raw_file_load(0xA1, (byte *)overlay_target_802ECE30);
        size = overlay_end_802F2EB0 - (byte *)overlay_target_802ECE30;
        osInvalICache((byte *)overlay_target_802ECE30, size);
        osInvalDCache((byte *)overlay_target_802ECE30, size);
        size = field_802F2EB0 - field_802F2DD0;
        fill_bytes_signed_count(field_802F2DD0, 0, size);
        arena_cursor_reset();
        reset_image_slots();
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x73));
        raw_file_load(0x73, table);
        load_image_package(table);
        arena_rewind((u32)table);
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x5D));
        raw_file_load(0x5D, table);
        load_image_package(table);
        arena_cursor_reset();
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x72));
        raw_file_load(0x72, table);
        stage_set_texture_package(table);
        player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, player_package);
        func_80064930();
        stage_arena_mark = arena_next_payload_peek();
    } else {
        arena_rewind(stage_arena_mark);
    }
    if (g_stage_selector == 6) {
        arena_cursor_reset();
        reset_image_slots();
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x79));
        raw_file_load(0x79, table);
        load_image_package(table);
        arena_rewind((u32)table);
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x5D));
        raw_file_load(0x5D, table);
        load_image_package(table);
        arena_cursor_reset();
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x78));
        raw_file_load(0x78, table);
        stage_set_texture_package(table);
        player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, player_package);
        func_80064930();
        stage_arena_mark = arena_next_payload_peek();
    }
    wess_queue_music_level(music_volume * 125 / 100);
    wess_queue_sfx_level(effects_volume * 127 / 100);
    sfx_stop_all();
    if (g_stage_selector != 6) {
        first = (byte *)arena_bump_alloc(file_unpacked_size(0x70));
        raw_file_load(0x70, first);
        field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x71));
        raw_file_load(0x71, field_802E82B4);
        second = (byte *)arena_bump_alloc(file_unpacked_size(0x74));
        raw_file_load(0x74, second);
    } else {
        first = (byte *)arena_bump_alloc(file_unpacked_size(0x76));
        raw_file_load(0x76, first);
        field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x77));
        raw_file_load(0x77, field_802E82B4);
        second = (byte *)arena_bump_alloc(file_unpacked_size(0x7A));
        raw_file_load(0x7A, second);
    }
    scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    camera_origin[0] = stage_start_rows[stage_id].value;
    field_8009A918 = 0xFFE4F000;
    camera_origin[1] = 0;
    list = &active_actors;
    *list = scene_actors = actor_alloc();
    scene_actors = actor_alloc();
    actor_list_insert(scene_actors, list);
    g_player_controller = 0;
    player_actor = 0;
    scene_actors->render = 0x80;
    scene_actors->leaf_model = 1;
    scene_actors->base = scene_tree;
    scene_actors->bounds = scene_objects;
    stage_create_player();
    view_position[0] = player_actor->x - stage_camera.bias_x - (stage_camera.width << 7);
    boss_controller = 0;
    view_position[1] = player_actor->y - view_height_above_floor - stage_camera.bias_y - (stage_camera.height << 7);
    view_position[2] = player_actor->z - (view_scale << 8);
    controller_clone_alloc(0x15, gameplay_hud);
    if (g_stage_selector != 6)
        overlay_target_802ED0F8();
    else
        overlay_target_802ECE30();
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    display_wait_for_swap_idle(0);
    if (g_stage_selector == 6) texture_mode = 0;
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = difficulty_setting;
    if (g_stage_selector != 6) {
        enemy_command_script = field_800B2F9C;
        if (g_stage_selector != 4)
            for (i = 399; i >= 0; i--) field_801AE720[i].value = -1;
        controller_clone_alloc(0x70, enemy_command_interpret);
        controller_clone_alloc(0x6F, cull_offscreen_enemies);
    }
    frame_loop_enabled = 1;
    loading_text_active = 0;
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}

extern void overlay_target_802ED538(void), overlay_target_802EDBAC(void);
extern byte field_802F26D0[], field_802F2720[], overlay_end_802F2720[], field_800B361C[];
extern void continue_panel_run(void), stage_insert_render_200_actor(void), scene_update_layer_origins(void), scene_load_auxiliary_model(void);
extern int field_8009F718, lives, prison_bridge_boss_active;
extern short field_800EEB7C, continues_left;
extern byte *field_800B7570, *prison_bridge_boss_file, *field_802E7DC4, *prison_attacker_file, *grunt_shot_file,
    *field_802C1998, *prison_dropped_weapon_file, *prison_intro_file, *field_802E6E50, *field_80111EFC;

void stage_start_prison(void)
{
    int unused[12];
    byte *first, *second, *table;
    int size, id;
    int *message;
    short i;
    Actor **list;
    stage_state_init();
    field_8009F718 = 2;
    field_800EEB7C = 0;
    if (g_stage_selector == 0) {
        if (!field_80291C0C) {
            story_show_book_or_credits(7);
            if (difficulty < 2) {
                continues_left = 0;
                lives = 0;
                continue_panel_run();
            }
            stage_save_menu_run();
        }
        field_80291C0C = 0;
        stage_reload_pending = 0;
        g_stage_selector = 1;
        gameplay_hold = 1;
        field_800EEB7C = 1;
    }
    if (!stage_setup_count && g_stage_selector == 5) {
        if (!undead_scorpion_flag)
            story_show_book_or_credits(8);
        else
            story_show_book_or_credits(9);
    }
    if (!stage_setup_count && g_stage_selector == 1)
        g_current_controller->arg0 = 4;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 4;
    frame_hold_count = 3;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!stage_setup_count) {
        arena_hard_reset();
        arena_cursor_reset();
        raw_file_load(0x9F, (byte *)overlay_target_802ECE30);
        size = overlay_end_802F2720 - (byte *)overlay_target_802ECE30;
        osInvalICache((byte *)overlay_target_802ECE30, size);
        osInvalDCache((byte *)overlay_target_802ECE30, size);
        size = field_802F2720 - field_802F26D0;
        fill_bytes_signed_count(field_802F26D0, 0, size);
        arena_cursor_reset();
        reset_image_slots();
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x4D));
        raw_file_load(0x4D, table);
        load_image_package(table);
        arena_rewind((u32)table);
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x5D));
        raw_file_load(0x5D, table);
        load_image_package(table);
        arena_cursor_reset();
        func_80064930();
        field_800B7570 = (byte *)arena_bump_alloc(file_unpacked_size(0x4C));
        raw_file_load(0x4C, field_800B7570);
        player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, player_package);
        pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x49));
        raw_file_load(0x49, pickup_resources);
        field_80111EA8 = (byte *)arena_bump_alloc(file_unpacked_size(0x4F));
        raw_file_load(0x4F, field_80111EA8);
        if (g_stage_selector < 5) {
            prison_bridge_boss_file = (byte *)arena_bump_alloc(file_unpacked_size(0x5C));
            raw_file_load(0x5C, prison_bridge_boss_file);
        }
        stage_arena_mark = arena_next_payload_peek();
        overlay_target_802ED538();
        stage_setup_count = 1;
    } else {
        arena_rewind(stage_arena_mark);
    }
    stage_set_texture_package(field_800B7570);
    first = (byte *)arena_bump_alloc(file_unpacked_size(0x4A));
    raw_file_load(0x4A, first);
    field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x4B));
    raw_file_load(0x4B, field_802E82B4);
    second = (byte *)arena_bump_alloc(file_unpacked_size(0x4E));
    raw_file_load(0x4E, second);
    scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    field_8009A918 = stage_start_rows[stage_id].value;
    list = &active_actors;
    *list = scene_actors = actor_alloc();
    scene_actors = actor_alloc();
    actor_list_insert(scene_actors, list);
    scene_actors->render = 0x80;
    scene_actors->leaf_model = 1;
    scene_actors->base = scene_tree;
    scene_actors->bounds = scene_objects;
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, stage_insert_render_200_actor);
    controller_clone_alloc(0x15, scene_update_layer_origins);
    g_player_controller = 0;
    player_actor = 0;
    stage_create_player();
    view_position[0] = player_actor->x - stage_camera.bias_x - (stage_camera.width << 7);
    view_position[1] = player_actor->y - view_height_above_floor - stage_camera.bias_y - (stage_camera.height << 7);
    view_position[2] = player_actor->z - (view_scale << 8);
    overlay_target_802EDBAC();
    enemy_command_script = field_800B361C;
    for (i = 0; i < 400; i++) field_801AE720[i].value = -1;
    controller_clone_alloc(0x15, mark_nearest_enemy_by_x);
    controller_clone_alloc(0x15, cull_offscreen_enemies);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    palette_upload(field_800B182C, 0x100, 0x8A, 0);
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    display_wait_for_swap_idle(0);
    boss_controller = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = difficulty_setting;
    scene_load_auxiliary_model();
    if (g_stage_selector == 3) {
        field_802E7DC4 = (byte *)arena_bump_alloc(file_unpacked_size(0x22));
        raw_file_load(0x22, field_802E7DC4);
    }
    if ((g_stage_selector == 2) | (g_stage_selector == 4)) {
        prison_attacker_file = (byte *)arena_bump_alloc(file_unpacked_size(0x8F));
        raw_file_load(0x8F, prison_attacker_file);
        grunt_shot_file = (byte *)arena_bump_alloc(file_unpacked_size(0x8E));
        raw_file_load(0x8E, grunt_shot_file);
    }
    if ((g_stage_selector >= 5) & (g_stage_selector != 9)) {
        if (undead_scorpion_flag) {
            field_802C1998 = (byte *)arena_bump_alloc(file_unpacked_size(0x95));
            raw_file_load(0x95, field_802C1998);
        } else {
            prison_dropped_weapon_file = (byte *)arena_bump_alloc(file_unpacked_size(0x90));
            raw_file_load(0x90, prison_dropped_weapon_file);
            grunt_shot_file = (byte *)arena_bump_alloc(file_unpacked_size(0x8E));
            raw_file_load(0x8E, grunt_shot_file);
        }
    }
    if (g_stage_selector == 1 && field_800EEB7C) {
        prison_intro_file = (byte *)arena_bump_alloc(file_unpacked_size(0x94));
        raw_file_load(0x94, prison_intro_file);
    }
    if (g_stage_selector == 9) {
        prison_bridge_boss_file = (byte *)arena_bump_alloc(file_unpacked_size(0x54));
        raw_file_load(0x54, prison_bridge_boss_file);
        field_802E6E50 = (byte *)arena_bump_alloc(file_unpacked_size(0x55));
        raw_file_load(0x55, field_802E6E50);
        field_80111EFC = (byte *)arena_bump_alloc(file_unpacked_size(0x58));
        raw_file_load(0x58, field_80111EFC);
        prison_bridge_boss_active = 0;
    }
    wess_queue_music_level(music_volume * 110 / 100);
    wess_queue_sfx_level(effects_volume * 127 / 100);
    message = (int *)music_track_params;
    *message = 0x100;
    music_track_params[11] = 1;
    if (g_stage_selector < 5) {
        id = 0x233;
    } else {
        id = 0x235;
        if (undead_scorpion_flag) id = 0x239;
    }
    wess_play_tagged_event_with_params(id, 1, (int)message);
    loading_text_active = 0;
    controller_clone_alloc(0x101, stage_fade_in);
    frame_loop_enabled = 1;
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}

extern byte field_802F18C0[], field_802F1930[], overlay_end_802F1930[], field_800B3890[], field_800B3A54[];
extern void fire_boss_setup(void), func_800707EC(void *);
extern int field_8009A91C;

void stage_start_fire(void)
{
    int unused[2];
    byte info[0x28];
    byte *first, *second, *table;
    int size, i;
    Actor **list;
    stage_state_init();
    if (g_stage_selector == 0) {
        stage_reload_pending = 0;
        if (!field_80291C0C) {
            story_show_book_or_credits(0x1A);
            stage_save_menu_run();
        }
        field_80291C0C = 0;
    }
    if (!stage_setup_count)
        g_current_controller->arg0 = 5;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 5;
    frame_hold_count = 0x1E;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!stage_setup_count) {
        arena_hard_reset();
        arena_cursor_reset();
        raw_file_load(0x9D, (byte *)overlay_target_802ECE30);
        size = overlay_end_802F1930 - (byte *)overlay_target_802ECE30;
        osInvalICache((byte *)overlay_target_802ECE30, size);
        osInvalDCache((byte *)overlay_target_802ECE30, size);
        size = field_802F1930 - field_802F18C0;
        fill_bytes_signed_count(field_802F18C0, 0, size);
        arena_cursor_reset();
        reset_image_slots();
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x39));
        raw_file_load(0x39, table);
        load_image_package(table);
        arena_rewind((u32)table);
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x5D));
        raw_file_load(0x5D, table);
        load_image_package(table);
        arena_cursor_reset();
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x38));
        raw_file_load(0x38, table);
        stage_set_texture_package(table);
        player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, player_package);
        func_80064930();
        stage_arena_mark = arena_next_payload_peek();
    } else {
        arena_rewind(stage_arena_mark);
    }
    if (g_stage_selector == 5) {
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
        table = (byte *)arena_bump_alloc(file_unpacked_size(0x3F));
        raw_file_load(0x3F, table);
        stage_set_texture_package(table);
        player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, player_package);
        func_80064930();
        stage_arena_mark = arena_next_payload_peek();
    }
    wess_queue_music_level(music_volume * 125 / 100);
    wess_queue_sfx_level(effects_volume * 127 / 100);
    sfx_stop_all();
    if (g_stage_selector != 5) {
        first = (byte *)arena_bump_alloc(file_unpacked_size(0x36));
        raw_file_load(0x36, first);
        field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x37));
        raw_file_load(0x37, field_802E82B4);
        second = (byte *)arena_bump_alloc(file_unpacked_size(0x3A));
        raw_file_load(0x3A, second);
    } else {
        first = (byte *)arena_bump_alloc(file_unpacked_size(0x3D));
        raw_file_load(0x3D, first);
        field_802E82B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x3E));
        raw_file_load(0x3E, field_802E82B4);
        second = (byte *)arena_bump_alloc(file_unpacked_size(0x41));
        raw_file_load(0x41, second);
    }
    field_80111EA8 = (byte *)arena_bump_alloc(file_unpacked_size(0x3B));
    raw_file_load(0x3B, field_80111EA8);
    scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    func_800707EC(info);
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
    g_player_controller = 0;
    player_actor = 0;
    stage_create_player();
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, scene_animate_layer_actor);
    controller_clone_alloc(0x15, scene_update_layer_origins);
    if (g_stage_selector == 5)
        fire_boss_setup();
    else
        overlay_target_802ECE30();
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    boss_controller = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    field_8009A91C = 0;
    difficulty = difficulty_setting;
    if (g_stage_selector != 5) {
        enemy_command_script = field_800B3890;
        for (i = 399; i >= 0; i--) field_801AE720[i].value = -1;
        controller_clone_alloc(0x70, enemy_command_interpret);
        controller_clone_alloc(0x6F, cull_offscreen_enemies);
    } else {
        enemy_command_script = field_800B3A54;
        for (i = 399; i >= 0; i--) field_801AE720[i].value = -1;
        controller_clone_alloc(0x70, enemy_command_interpret);
    }
    loading_text_active = 0;
    controller_clone_alloc(0x101, stage_fade_in);
    frame_loop_enabled = 1;
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}
