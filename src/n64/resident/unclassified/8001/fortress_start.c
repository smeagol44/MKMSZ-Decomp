#include "draw_brightness.h"
#include "frame_camera.h"
#include "resource_calls.h"
#include "action_calls.h"
#include "actor_slots.h"

extern int pad_read_sample_word(int), display_wait_for_swap_idle(int);
extern void stage_state_init(void), title_menu_run(void), wess_stop_all(void);
extern void story_show_book_or_credits(short), stage_loading_panel_process(void);
extern void draw_begin_frame(void), release_transient_image_slots(void), reset_image_slots(void), func_80064930(void);
extern void arena_hard_reset(void), arena_cursor_reset(void), arena_rewind(u32);
extern u32 arena_bump_alloc(u32), arena_next_payload_peek(void);
extern int raw_file_load(int, void *);
extern void osInvalICache(void *, int), osInvalDCache(void *, int);
extern void *fill_bytes_signed_count(void *, int, int);
extern void load_image_package(byte *), stage_set_texture_package(int *);
extern void scene_link_tables(byte *, byte *, Bounds **, void *, void *);
extern void func_800707CC(int, int, int), actor_reset_world_state(void), stage_create_player(void);
extern Actor *actor_alloc(void);
extern void scene_publish_layer_offsets(int), scene_animate_layer_actor(void), scene_update_layer_origins(void);
extern void enemy_command_interpret(void), mark_nearest_enemy_by_x(void), cull_offscreen_enemies(void), gameplay_hud(void);
extern void actor_separation_process(void), draw_item_status_loop(void), stage_enable_gameplay(void);
extern void wess_queue_music_level(signed char), wess_queue_sfx_level(signed char), wess_play_tagged_event_with_params(int, int, int);
extern short g_stage_selector, field_800C11F8, field_800C255A, field_8009A8A0;
extern short field_800A5FA4, field_800A5FA6, field_802C1140;
extern u16 field_800A5FA8, field_802E6E54;
extern byte field_80291C0C, field_802C1870[];
extern int field_8009A8E4, stage_id, field_8009A9C8, field_8011200C;
extern int field_802E72C8, field_8009A618, field_8009A61C, field_8009A9D0, view_scale;
extern byte *field_80291C10, *pickup_resources, *field_80111EA8, *field_802E82B4, *field_802E6E40;
extern byte *field_801AE714, *field_802C1BFC, *field_800C271C, *field_802E7DC4, *field_802E83E4;
extern byte *field_800C255C, *field_800C25B8, *field_802C19C0;
extern u32 field_802E822C;
extern Bounds *scene_objects, *field_8011152C;
extern byte field_800BF28C[], field_802C1B60[], field_800B182C[], field_800B1808[], field_8009A8AC[];
extern byte field_802C1A00[], field_802E82A0[], field_800B33A8[], field_800B3C88[];
extern byte *field_800C11E4;
extern Actor *field_802C0DA0, *field_802C1900;
extern int field_80111E44[3], field_8009A630;

extern void overlay_target_802ECE30(void), fortress_target_802EEDD0(void);
extern void fortress_target_802EEED4(void), fortress_target_802EEF50(void);
extern byte fortress_end_802F1780[], fortress_bss_802F1770[], fortress_bss_end_802F1780[];
extern byte *fortress_802F1774;
typedef struct { byte pad[0x88]; u16 x, y; } ActorScale;

#define LOAD(id, dest) { \
    (dest) = (byte *)arena_bump_alloc(file_unpacked_size(id)); \
    raw_file_load(id, dest); \
}

#define ENCOUNTER ((g_stage_selector == 2 && !(field_802E6E54 & 1)) || \
                   (g_stage_selector == 3 && !(field_802E6E54 & 2)) || \
                   (g_stage_selector == 4 && !(field_802E6E54 & 4)))

void stage_start_fortress(void)
{
    byte unused[0x30]; /* Frame extent is known, contents are not. */
    byte *first, *second, *table, *extra;
    int size, saved, i;
    Actor **list;
    int *message;

    stage_state_init();
    if (!g_stage_selector && !field_80291C0C)
        title_menu_run();
    field_80291C0C = 0;
    if (field_8011200C == 0x4E20 && g_stage_selector == 1 && (pad_read_sample_word(1) & 4)) {
        field_802E72C8 = 0;
        g_stage_selector = 8;
    } else if (field_8011200C == 0x4E20 && g_stage_selector == 1 && (pad_read_sample_word(1) & 1)) {
        field_802E72C8 = 0;
        g_stage_selector = 9;
    }

    wess_stop_all();
    if (g_stage_selector == 0) {
        field_800C11F8 = 0;
        g_stage_selector = 1;
    }
    if (!field_802E72C8 && g_stage_selector == 8)
        story_show_book_or_credits(0xB);
    if (!field_802E72C8 && g_stage_selector == 9)
        story_show_book_or_credits(field_8009A8A0 ? 0xC : 0x15);
    if (!field_802E72C8) {
        g_current_controller->arg0 = 9;
        if (g_stage_selector >= 8)
            g_current_controller->arg0 = g_stage_selector + 2;
    } else {
        g_current_controller->arg0 = -1;
    }
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 9;
    field_8009A9C8 = 3;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!field_802E72C8) {
        if (g_stage_selector < 8) {
            arena_hard_reset();
            arena_cursor_reset();
            raw_file_load(0x9E, (byte *)overlay_target_802ECE30);
            size = (u32)fortress_end_802F1780 - (u32)overlay_target_802ECE30;
            osInvalICache((byte *)overlay_target_802ECE30, size);
            osInvalDCache((byte *)overlay_target_802ECE30, size);
            size = (u32)fortress_bss_end_802F1780 - (u32)fortress_bss_802F1770;
            fill_bytes_signed_count(fortress_bss_802F1770, 0, size);
            arena_cursor_reset();
            reset_image_slots();
            LOAD(0x47, table);
            load_image_package(table);
            arena_rewind((u32)table);
            LOAD(0x5D, table);
            load_image_package(table);
            arena_cursor_reset();
            func_80064930();
            LOAD(0x46, table);
            stage_set_texture_package((int *)table);
            LOAD(0x87, field_80291C10);
            LOAD(0x43, pickup_resources);
            fortress_target_802EEED4();
        } else {
            arena_cursor_reset();
            reset_image_slots();
            LOAD(0x6E, table);
            load_image_package(table);
            arena_rewind((u32)table);
            LOAD(0x5D, table);
            load_image_package(table);
            arena_cursor_reset();
            func_80064930();
            LOAD(0x6D, table);
            stage_set_texture_package((int *)table);
            LOAD(0x87, field_80291C10);
            if (g_stage_selector == 8) {
                LOAD(0x93, field_802C1BFC);
                LOAD(0x1E, field_801AE714);
                field_802C1140 = 1;
            } else {
                LOAD(0x96, field_802C19C0);
                LOAD(0x6A, pickup_resources);
                LOAD(0x67, fortress_802F1774);
                field_802C1140 = 2;
            }
        }
        field_802E822C = arena_next_payload_peek();
        field_802E72C8 = 1;
    } else {
        arena_rewind(field_802E822C);
    }
    LOAD(0x42, field_80111EA8);
    if (g_stage_selector < 8) {
        LOAD(0x44, first);
        LOAD(0x45, field_802E82B4);
        LOAD(0x48, second);
        scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
        switch (g_stage_selector) {
        case 2:
            if (field_802E6E54 & 1) goto common;
            LOAD(0x1F, field_800C25B8);
            break;
        case 3:
            if (field_802E6E54 & 2) goto common;
            LOAD(0x1D, field_800C255C);
            break;
        case 4:
            if (field_802E6E54 & 4) goto common;
            LOAD(0x1C, field_801AE714);
            break;
        default:
common:
            LOAD(0x22, field_802E7DC4);
            LOAD(0x23, field_802E83E4);
            break;
        }
    } else {
        LOAD(0x6B, first);
        LOAD(0x6C, field_802E82B4);
        LOAD(0x6F, second);
        scene_link_tables(first, second, &scene_objects, field_800BF28C, field_802C1B60);
    }

    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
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
    if (ENCOUNTER)
        player_actor->render ^= 0x10;
    if (g_stage_selector == 9) {
        saved = field_8009A630;
        LOAD(0x68, extra);
        LOAD(0x69, field_800C271C);
        scene_link_tables(extra, 0, &field_8011152C, field_802C1A00, field_802E82A0);
        field_802C0DA0 = actor_alloc();
        actor_list_insert(field_802C0DA0, &active_actors);
        field_802C0DA0->render = 0x80;
        field_802C0DA0->flags = 0x60;
        field_802C0DA0->leaf_model = 1;
        ((ActorScale *)field_802C0DA0)->x = 0x31;
        ((ActorScale *)field_802C0DA0)->y = 0x31;
        field_802C0DA0->base = field_802E6E40;
        field_802C0DA0->bounds = field_8011152C;
        field_802C0DA0->x = 0;
        field_802C0DA0->y = 0xBB800;
        field_802C0DA0->z = 0;
        field_802C0DA0->yaw = 0x400;
        field_802C1900 = field_802C0DA0;
        field_8009A630 = saved;
    }
    field_80111E44[0] = (u32)player_actor->x - field_80111DF0.bias_x - ((u32)field_80111DF0.width << 7);
    field_80111E44[1] = (u32)player_actor->y - field_8009A8E4 - field_80111DF0.bias_y - ((u32)field_80111DF0.height << 7);
    field_80111E44[2] = (u32)player_actor->z - ((u32)view_scale << 8);
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, scene_animate_layer_actor);
    controller_clone_alloc(0x15, scene_update_layer_origins);
    for (i = 399; i >= 0; --i)
        field_801AE720[i].value = -1;
    controller_clone_alloc(0x70, enemy_command_interpret);
    if (g_stage_selector < 8) {
        fortress_target_802EEF50();
        field_800C11E4 = field_800B33A8;
        controller_clone_alloc(0x15, mark_nearest_enemy_by_x);
        controller_clone_alloc(0x15, cull_offscreen_enemies);
    } else {
        fortress_target_802EEDD0();
        field_800C11E4 = field_800B3C88;
    }
    palette_upload(field_800B182C, 0x100, 0x8A, 0);
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    display_wait_for_swap_idle(0);
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = field_800A5FA8;
    controller_clone_alloc(0x101, stage_fade_in);
    field_800C255A = 0;
    field_8009A9D0 = 1;
    wess_queue_music_level(field_800A5FA6 * 127 / 100);
    wess_queue_sfx_level(field_800A5FA4 * 127 / 100);
    message = (int *)field_802C1870;
    *message = 0x100;
    field_802C1870[11] = 1;
    if (g_stage_selector < 8) {
        if (ENCOUNTER)
            wess_play_tagged_event_with_params(g_stage_selector != 4 ? 0x23F : 0x240, 1, (int)field_802C1870);
        else
            wess_play_tagged_event_with_params(0x23E, 1, (int)field_802C1870);
    } else if (g_stage_selector == 8) {
        wess_queue_music_level((signed char)field_800A5FA6);
        wess_play_tagged_event_with_params(0x246, 1, (int)message);
    } else {
        wess_queue_music_level(field_800A5FA6 * 80 / 100);
        wess_play_tagged_event_with_params(0x247, 1, (int)message);
    }
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}
