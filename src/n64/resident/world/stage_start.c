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
extern short g_stage_selector, field_800C11F8, field_8009A8CC, field_802C1A8C, field_800C255A;
extern short field_800A5FA4, field_800A5FA6;
extern u16 field_800EED78, field_800A5FA8;
extern byte field_80291C0C, field_802C1870[];
extern int field_800EEC1C, field_8009A8E4, field_8009A90C, stage_id, field_8009A9C8;
extern int field_802E72C8, field_8009A618, field_8009A61C, field_8009A9D0, view_scale;
extern byte *field_80291C10, *field_802E6E48, *field_801AE46C, *field_800C11B8, *pickup_resources,
    *field_80111EA8, *field_802E82B4, *field_802E6E40;
extern u32 field_802E822C;
extern Bounds *scene_objects;
extern byte field_800BF28C[], field_802C1B60[], field_800B182C[], field_800B1808[],
    field_8009A8AC[], field_800B2D40[];
extern byte *field_800C11E4;
extern Actor *field_802C0DA0;
extern Controller *field_801AE548;
extern int field_80111E44[3];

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
        field_800C11F8 = 0;
        story_show_book_or_credits(0x12);
        field_8009A8CC = 0;
        g_stage_selector = 1;
        field_800EEC1C = 1;
        field_802C1A8C = 1;
    }
    wess_stop_all();
    if (field_802C1A8C)
        g_current_controller->arg0 = 0;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    field_8009A8E4 = 0x8C00;
    field_8009A90C = 0;
    stage_id = 0;
    field_8009A9C8 = 3;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!field_802E72C8) {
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
        field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, field_80291C10);
        field_802E6E48 = field_80291C10;
        field_801AE46C = (byte *)arena_bump_alloc(file_unpacked_size(0x89));
        raw_file_load(0x89, field_801AE46C);
        field_800C11B8 = (byte *)arena_bump_alloc(file_unpacked_size(0x8A));
        raw_file_load(0x8A, field_800C11B8);
        pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x60));
        raw_file_load(0x60, pickup_resources);
        field_80111EA8 = (byte *)arena_bump_alloc(file_unpacked_size(0x66));
        raw_file_load(0x66, field_80111EA8);
        field_802E822C = arena_next_payload_peek();
        overlay_target_802ECE30();
        field_802E72C8 = 1;
    } else {
        arena_rewind(field_802E822C);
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
    *list = field_802C0DA0 = actor_alloc();
    field_802C0DA0 = actor_alloc();
    actor_list_insert(field_802C0DA0, list);
    field_800EED78 = 4;
    g_player_controller = 0;
    player_actor = 0;
    field_802C0DA0->render = 0x80;
    field_802C0DA0->leaf_model = 1;
    field_802C0DA0->base = field_802E6E40;
    field_802C0DA0->bounds = scene_objects;
    stage_create_player();
    if (field_802C1A8C) {
        player_actor->flags |= 0x20;
        controller_clone_alloc(0x15, overlay_target_802EDF2C);
    }
    field_80111E44[0] = player_actor->x - field_80111DF0.bias_x - (field_80111DF0.width << 7);
    field_80111E44[1] = player_actor->y - field_8009A8E4 - field_80111DF0.bias_y - (field_80111DF0.height << 7);
    field_80111E44[2] = player_actor->z - (view_scale << 8);
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, scene_animate_layer_actor);
    overlay_target_802EE650();
    field_800C11E4 = field_800B2D40;
    palette_upload(field_800B182C, 0x100, 0x8A, 0);
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    display_wait_for_swap_idle(0);
    controller_clone_alloc(0x70, enemy_command_interpret);
    controller_clone_alloc(0x15, mark_nearest_enemy_by_x);
    controller_clone_alloc(0x15, cull_offscreen_enemies);
    controller_clone_alloc(0x15, overlay_target_802EEF28);
    field_801AE548 = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = field_800A5FA8;
    draw_set_brightness(0);
    controller_clone_alloc(0x101, stage_fade_in);
    field_800C255A = 0;
    field_8009A9D0 = 1;
    wess_queue_music_level(field_800A5FA6 * 127 / 100);
    wess_queue_sfx_level(field_800A5FA4 * 127 / 100);
    *(int *)field_802C1870 = 0x100;
    field_802C1870[11] = 1;
    wess_play_tagged_event_with_params(0x210, 1, (int)field_802C1870);
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}

extern void overlay_target_802EFFA8(void), overlay_target_802EFBE4(void);
extern byte field_802F5E20[], field_802F5E50[], overlay_end_802F5E50[];
extern void title_menu_run(void);
extern int field_8009A8D8, field_8009A630;
extern byte *field_800C271C, *field_801AE470, *field_802E829C, *field_801114F0;
extern Bounds *field_8010BCA0;
extern byte field_802C1A00[], field_802E82A0[], field_800B2EB8[];
extern Actor *field_802C1900;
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
        field_800C11F8 = 0;
        if (!field_80291C0C) {
            story_show_book_or_credits(0x19);
            title_menu_run();
        }
        field_80291C0C = 0;
        g_stage_selector = 1;
    }
    if (!field_802E72C8 && g_stage_selector == 1)
        g_current_controller->arg0 = 3;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 3;
    field_8009A8E4 = 0x9400;
    field_8009A9C8 = 0x1E;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!field_802E72C8) {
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
        field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, field_80291C10);
        pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x30));
        raw_file_load(0x30, pickup_resources);
        field_802E822C = arena_next_payload_peek();
        overlay_target_802EFFA8();
        field_802E72C8 = 1;
    } else {
        arena_rewind(field_802E822C);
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
    *list = field_802C0DA0 = actor_alloc();
    field_802C0DA0 = actor_alloc();
    actor_list_insert(field_802C0DA0, list);
    field_8009A8D8 = 0;
    field_802C0DA0->base = field_802E6E40;
    field_802C0DA0->render = 0x80;
    field_802C0DA0->leaf_model = 1;
    field_802C0DA0->bounds = scene_objects;
    if ((g_stage_selector < 5) & (g_stage_selector != -5)) {
        saved = field_8009A630;
        first = (byte *)arena_bump_alloc(file_unpacked_size(0x52));
        raw_file_load(0x52, first);
        field_800C271C = (byte *)arena_bump_alloc(file_unpacked_size(0x53));
        raw_file_load(0x53, field_800C271C);
        scene_link_tables(first, 0, &field_8010BCA0, field_802C1A00, field_802E82A0);
        field_802C0DA0 = actor_alloc();
        actor_list_insert(field_802C0DA0, list);
        field_802C0DA0->render = 0x80;
        field_802C0DA0->leaf_model = 1;
        field_802C0DA0->flags = 0x60;
        field_802C0DA0->base = field_802E6E40;
        field_802C0DA0->bounds = field_8010BCA0;
        field_802C0DA0->x = 0x205A52;
        field_802C0DA0->y = 0xF0000;
        field_802C0DA0->z = 0;
        field_802C1900 = field_802C0DA0;
        field_8009A630 = saved;
    }
    g_player_controller = 0;
    player_actor = 0;
    stage_create_player();
    field_80111E44[0] = player_actor->x - field_80111DF0.bias_x - (field_80111DF0.width << 7);
    field_80111E44[1] = player_actor->y - field_8009A8E4 - field_80111DF0.bias_y - (field_80111DF0.height << 7);
    field_80111E44[2] = player_actor->z - (view_scale << 8);
    overlay_target_802EFBE4();
    field_800C11E4 = field_800B2EB8;
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    palette_upload(field_800B182C, 0x100, 0x8A, 0);
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    display_wait_for_swap_idle(0);
    controller_clone_alloc(0x70, enemy_command_interpret);
    controller_clone_alloc(0x15, mark_nearest_enemy_by_x);
    field_800A1694 = 1;
    controller_clone_alloc(0x15, cull_offscreen_enemies);
    field_801AE548 = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = field_800A5FA8;
    wess_queue_music_level(field_800A5FA6 * 120 / 100);
    wess_queue_sfx_level(field_800A5FA4 * 120 / 100);
    *(int *)field_802C1870 = 0x100;
    field_802C1870[11] = 1;
    wess_play_tagged_event_with_params(g_stage_selector < 5 ? 0x21D : 0x21E, 1, (int)field_802C1870);
    if (g_stage_selector != 4) {
        field_801AE470 = (byte *)arena_bump_alloc(file_unpacked_size(0x88));
        raw_file_load(0x88, field_801AE470);
    } else {
        field_802E829C = (byte *)arena_bump_alloc(file_unpacked_size(0x50));
        raw_file_load(0x50, field_802E829C);
        field_801114F0 = (byte *)arena_bump_alloc(file_unpacked_size(0x51));
        raw_file_load(0x51, field_801114F0);
    }
    field_800C255A = 0;
    draw_set_brightness(0);
    controller_clone_alloc(0x101, stage_fade_in);
    field_8009A9D0 = 1;
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}

extern short field_8009AFF6;
extern u16 field_802ECE18;
extern int view_divisor, field_8009FC10, field_8009A918, field_800BF298[2];
extern void sfx_stop_all(void), demo_enable_gameplay(void);
extern byte field_802F6860[], field_802F6A20[], overlay_end_802F6A20[], field_800B30E4[];
extern byte *field_802C19DC, *field_802909AC;
typedef struct {
    int value;
    byte pad[8];
} StageWord;
extern StageWord field_800A0284[];

void stage_start_wind(void)
{
    int unused[2];
    byte *first, *second, *table;
    int size, i;
    Actor **list;
    stage_state_init();
    if (field_8009AFF6) field_802ECE18 = 0x19;
    if (g_stage_selector == 0 && !field_8009AFF6) {
        field_800C11F8 = 0;
        if (!field_80291C0C) {
            story_show_book_or_credits(6);
            title_menu_run();
        }
        field_80291C0C = 0;
    }
    for (i = 399; i >= 0; i--) field_801AE720[i].value = -1;
    if (!field_802E72C8)
        g_current_controller->arg0 = 1;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    sfx_stop_all();
    controller_wait(0x40);
    stage_id = 1;
    view_scale = 1000;
    field_8009FC10 = 1000;
    field_8009A9C8 = 3;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!field_802E72C8 || g_stage_selector == 9) {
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
        field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, field_80291C10);
        func_80064930();
        field_802E822C = arena_next_payload_peek();
    } else {
        arena_rewind(field_802E822C);
    }
    wess_queue_music_level(field_800A5FA6 * 118 / 100);
    wess_queue_sfx_level(field_800A5FA4 * 122 / 100);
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
    if (field_8009AFF6) {
        field_802909AC = (byte *)arena_bump_alloc(file_unpacked_size(0xA3));
        raw_file_load(0xA3, field_802909AC);
    }
    scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    field_800BF298[0] = field_800A0284[stage_id].value;
    field_8009A918 = 0xFFE4F000;
    field_800BF298[1] = 0;
    list = &active_actors;
    *list = field_802C0DA0 = actor_alloc();
    field_802C0DA0 = actor_alloc();
    actor_list_insert(field_802C0DA0, list);
    g_player_controller = 0;
    player_actor = 0;
    field_802C0DA0->render = 0x80;
    field_802C0DA0->leaf_model = 1;
    field_802C0DA0->base = field_802E6E40;
    field_802C0DA0->bounds = scene_objects;
    stage_create_player();
    field_80111E44[0] = player_actor->x - field_80111DF0.bias_x - (field_80111DF0.width << 7);
    field_80111E44[1] = player_actor->y - field_8009A8E4 - field_80111DF0.bias_y - (field_80111DF0.height << 7);
    field_80111E44[2] = player_actor->z - (view_scale << 8);
    scene_publish_layer_offsets(0);
    overlay_target_802ECE30();
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    display_wait_for_swap_idle(0);
    controller_clone_alloc(0x15, mark_nearest_enemy_by_x);
    field_801AE548 = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = field_800A5FA8;
    draw_set_brightness(0);
    controller_clone_alloc(0x101, stage_fade_in);
    if (g_stage_selector != 9) {
        field_800C11E4 = field_800B30E4;
        controller_clone_alloc(0x70, enemy_command_interpret);
        controller_clone_alloc(0x6F, cull_offscreen_enemies);
    }
    view_divisor = 200;
    model_grid_gate = 0;
    field_800C255A = 0;
    if (field_802ECE18 != 0x19)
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
            title_menu_run();
        }
        field_80291C0C = 0;
        field_800C11F8 = 0;
    }
    if (!field_802E72C8)
        g_current_controller->arg0 = 2;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 2;
    field_8009A9C8 = 0x1E;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!field_802E72C8) {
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
        field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, field_80291C10);
        func_80064930();
        field_802E822C = arena_next_payload_peek();
    } else {
        arena_rewind(field_802E822C);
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
        field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, field_80291C10);
        func_80064930();
        field_802E822C = arena_next_payload_peek();
    }
    wess_queue_music_level(field_800A5FA6 * 125 / 100);
    wess_queue_sfx_level(field_800A5FA4 * 127 / 100);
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
    field_800BF298[0] = field_800A0284[stage_id].value;
    field_8009A918 = 0xFFE4F000;
    field_800BF298[1] = 0;
    list = &active_actors;
    *list = field_802C0DA0 = actor_alloc();
    field_802C0DA0 = actor_alloc();
    actor_list_insert(field_802C0DA0, list);
    g_player_controller = 0;
    player_actor = 0;
    field_802C0DA0->render = 0x80;
    field_802C0DA0->leaf_model = 1;
    field_802C0DA0->base = field_802E6E40;
    field_802C0DA0->bounds = scene_objects;
    stage_create_player();
    field_80111E44[0] = player_actor->x - field_80111DF0.bias_x - (field_80111DF0.width << 7);
    field_801AE548 = 0;
    field_80111E44[1] = player_actor->y - field_8009A8E4 - field_80111DF0.bias_y - (field_80111DF0.height << 7);
    field_80111E44[2] = player_actor->z - (view_scale << 8);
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
    difficulty = field_800A5FA8;
    if (g_stage_selector != 6) {
        field_800C11E4 = field_800B2F9C;
        if (g_stage_selector != 4)
            for (i = 399; i >= 0; i--) field_801AE720[i].value = -1;
        controller_clone_alloc(0x70, enemy_command_interpret);
        controller_clone_alloc(0x6F, cull_offscreen_enemies);
    }
    field_8009A9D0 = 1;
    field_800C255A = 0;
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}

extern void overlay_target_802ED538(void), overlay_target_802EDBAC(void);
extern byte field_802F26D0[], field_802F2720[], overlay_end_802F2720[], field_800B361C[];
extern void continue_panel_run(void), stage_insert_render_200_actor(void), scene_update_layer_origins(void), scene_load_auxiliary_model(void);
extern int field_8009F718, lives, field_8009A8DC;
extern short field_800EEB7C, field_801AE45C;
extern byte *field_800B7570, *field_802C1AB8, *field_802E7DC4, *field_80112008, *field_80111528,
    *field_802C1998, *field_802C0FA0, *field_802C1BFC, *field_802E6E50, *field_80111EFC;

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
                field_801AE45C = 0;
                lives = 0;
                continue_panel_run();
            }
            title_menu_run();
        }
        field_80291C0C = 0;
        field_800C11F8 = 0;
        g_stage_selector = 1;
        field_800EEC1C = 1;
        field_800EEB7C = 1;
    }
    if (!field_802E72C8 && g_stage_selector == 5) {
        if (!field_8009A8CC)
            story_show_book_or_credits(8);
        else
            story_show_book_or_credits(9);
    }
    if (!field_802E72C8 && g_stage_selector == 1)
        g_current_controller->arg0 = 4;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 4;
    field_8009A9C8 = 3;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!field_802E72C8) {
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
        field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, field_80291C10);
        pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x49));
        raw_file_load(0x49, pickup_resources);
        field_80111EA8 = (byte *)arena_bump_alloc(file_unpacked_size(0x4F));
        raw_file_load(0x4F, field_80111EA8);
        if (g_stage_selector < 5) {
            field_802C1AB8 = (byte *)arena_bump_alloc(file_unpacked_size(0x5C));
            raw_file_load(0x5C, field_802C1AB8);
        }
        field_802E822C = arena_next_payload_peek();
        overlay_target_802ED538();
        field_802E72C8 = 1;
    } else {
        arena_rewind(field_802E822C);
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
    field_8009A918 = field_800A0284[stage_id].value;
    list = &active_actors;
    *list = field_802C0DA0 = actor_alloc();
    field_802C0DA0 = actor_alloc();
    actor_list_insert(field_802C0DA0, list);
    field_802C0DA0->render = 0x80;
    field_802C0DA0->leaf_model = 1;
    field_802C0DA0->base = field_802E6E40;
    field_802C0DA0->bounds = scene_objects;
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, stage_insert_render_200_actor);
    controller_clone_alloc(0x15, scene_update_layer_origins);
    g_player_controller = 0;
    player_actor = 0;
    stage_create_player();
    field_80111E44[0] = player_actor->x - field_80111DF0.bias_x - (field_80111DF0.width << 7);
    field_80111E44[1] = player_actor->y - field_8009A8E4 - field_80111DF0.bias_y - (field_80111DF0.height << 7);
    field_80111E44[2] = player_actor->z - (view_scale << 8);
    overlay_target_802EDBAC();
    field_800C11E4 = field_800B361C;
    for (i = 0; i < 400; i++) field_801AE720[i].value = -1;
    controller_clone_alloc(0x15, mark_nearest_enemy_by_x);
    controller_clone_alloc(0x15, cull_offscreen_enemies);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    palette_upload(field_800B182C, 0x100, 0x8A, 0);
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    display_wait_for_swap_idle(0);
    field_801AE548 = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = field_800A5FA8;
    scene_load_auxiliary_model();
    if (g_stage_selector == 3) {
        field_802E7DC4 = (byte *)arena_bump_alloc(file_unpacked_size(0x22));
        raw_file_load(0x22, field_802E7DC4);
    }
    if ((g_stage_selector == 2) | (g_stage_selector == 4)) {
        field_80112008 = (byte *)arena_bump_alloc(file_unpacked_size(0x8F));
        raw_file_load(0x8F, field_80112008);
        field_80111528 = (byte *)arena_bump_alloc(file_unpacked_size(0x8E));
        raw_file_load(0x8E, field_80111528);
    }
    if ((g_stage_selector >= 5) & (g_stage_selector != 9)) {
        if (field_8009A8CC) {
            field_802C1998 = (byte *)arena_bump_alloc(file_unpacked_size(0x95));
            raw_file_load(0x95, field_802C1998);
        } else {
            field_802C0FA0 = (byte *)arena_bump_alloc(file_unpacked_size(0x90));
            raw_file_load(0x90, field_802C0FA0);
            field_80111528 = (byte *)arena_bump_alloc(file_unpacked_size(0x8E));
            raw_file_load(0x8E, field_80111528);
        }
    }
    if (g_stage_selector == 1 && field_800EEB7C) {
        field_802C1BFC = (byte *)arena_bump_alloc(file_unpacked_size(0x94));
        raw_file_load(0x94, field_802C1BFC);
    }
    if (g_stage_selector == 9) {
        field_802C1AB8 = (byte *)arena_bump_alloc(file_unpacked_size(0x54));
        raw_file_load(0x54, field_802C1AB8);
        field_802E6E50 = (byte *)arena_bump_alloc(file_unpacked_size(0x55));
        raw_file_load(0x55, field_802E6E50);
        field_80111EFC = (byte *)arena_bump_alloc(file_unpacked_size(0x58));
        raw_file_load(0x58, field_80111EFC);
        field_8009A8DC = 0;
    }
    wess_queue_music_level(field_800A5FA6 * 110 / 100);
    wess_queue_sfx_level(field_800A5FA4 * 127 / 100);
    message = (int *)field_802C1870;
    *message = 0x100;
    field_802C1870[11] = 1;
    if (g_stage_selector < 5) {
        id = 0x233;
    } else {
        id = 0x235;
        if (field_8009A8CC) id = 0x239;
    }
    wess_play_tagged_event_with_params(id, 1, (int)message);
    field_800C255A = 0;
    controller_clone_alloc(0x101, stage_fade_in);
    field_8009A9D0 = 1;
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
        field_800C11F8 = 0;
        if (!field_80291C0C) {
            story_show_book_or_credits(0x1A);
            title_menu_run();
        }
        field_80291C0C = 0;
    }
    if (!field_802E72C8)
        g_current_controller->arg0 = 5;
    else
        g_current_controller->arg0 = -1;
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 5;
    field_8009A9C8 = 0x1E;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!field_802E72C8) {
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
        field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, field_80291C10);
        func_80064930();
        field_802E822C = arena_next_payload_peek();
    } else {
        arena_rewind(field_802E822C);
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
        field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, field_80291C10);
        func_80064930();
        field_802E822C = arena_next_payload_peek();
    }
    wess_queue_music_level(field_800A5FA6 * 125 / 100);
    wess_queue_sfx_level(field_800A5FA4 * 127 / 100);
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
    field_801AE548 = 0;
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    field_8009A91C = 0;
    difficulty = field_800A5FA8;
    if (g_stage_selector != 5) {
        field_800C11E4 = field_800B3890;
        for (i = 399; i >= 0; i--) field_801AE720[i].value = -1;
        controller_clone_alloc(0x70, enemy_command_interpret);
        controller_clone_alloc(0x6F, cull_offscreen_enemies);
    } else {
        field_800C11E4 = field_800B3A54;
        for (i = 399; i >= 0; i--) field_801AE720[i].value = -1;
        controller_clone_alloc(0x70, enemy_command_interpret);
    }
    field_800C255A = 0;
    controller_clone_alloc(0x101, stage_fade_in);
    field_8009A9D0 = 1;
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}
