#include "draw_brightness.h"
#include "frame_camera.h"
#include "resource_calls.h"
#include "action_calls.h"
#include "actor_slots.h"

extern int pad_read_sample_word(int), display_wait_for_swap_idle(int);
extern void stage_state_init(void), stage_save_menu_run(void), wess_stop_all(void);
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
extern short g_stage_selector, stage_reload_pending, loading_text_active, field_8009A8A0;
extern short effects_volume, music_volume, enemy_command_signals;
extern u16 difficulty_setting, field_802E6E54;
extern byte field_80291C0C, music_track_params[];
extern int view_height_above_floor, stage_id, frame_hold_count, player_experience;
extern int stage_setup_count, field_8009A618, field_8009A61C, frame_loop_enabled, view_scale;
extern byte *player_package, *pickup_resources, *field_80111EA8, *field_802E82B4, *scene_tree;
extern byte *field_801AE714, *prison_intro_file, *field_800C271C, *field_802E7DC4, *field_802E83E4;
extern byte *field_800C255C, *field_800C25B8, *field_802C19C0;
extern u32 stage_arena_mark;
extern Bounds *scene_objects, *fortress_boss_pose;
extern byte field_800BF28C[], field_802C1B60[], field_800B182C[], field_800B1808[], field_8009A8AC[];
extern byte field_802C1A00[], field_802E82A0[], field_800B33A8[], field_800B3C88[];
extern byte *enemy_command_script;
extern Actor *scene_actors, *encounter_actor;
extern int view_position[3], scene_object_count;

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
        stage_save_menu_run();
    field_80291C0C = 0;
    if (player_experience == 0x4E20 && g_stage_selector == 1 && (pad_read_sample_word(1) & 4)) {
        stage_setup_count = 0;
        g_stage_selector = 8;
    } else if (player_experience == 0x4E20 && g_stage_selector == 1 && (pad_read_sample_word(1) & 1)) {
        stage_setup_count = 0;
        g_stage_selector = 9;
    }

    wess_stop_all();
    if (g_stage_selector == 0) {
        stage_reload_pending = 0;
        g_stage_selector = 1;
    }
    if (!stage_setup_count && g_stage_selector == 8)
        story_show_book_or_credits(0xB);
    if (!stage_setup_count && g_stage_selector == 9)
        story_show_book_or_credits(field_8009A8A0 ? 0xC : 0x15);
    if (!stage_setup_count) {
        g_current_controller->arg0 = 9;
        if (g_stage_selector >= 8)
            g_current_controller->arg0 = g_stage_selector + 2;
    } else {
        g_current_controller->arg0 = -1;
    }
    controller_clone_alloc(0x15, stage_loading_panel_process);
    controller_wait(0x40);
    stage_id = 9;
    frame_hold_count = 3;
    draw_begin_frame();
    draw_begin_frame();
    release_transient_image_slots();
    if (!stage_setup_count) {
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
            LOAD(0x87, player_package);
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
            LOAD(0x87, player_package);
            if (g_stage_selector == 8) {
                LOAD(0x93, prison_intro_file);
                LOAD(0x1E, field_801AE714);
                enemy_command_signals = 1;
            } else {
                LOAD(0x96, field_802C19C0);
                LOAD(0x6A, pickup_resources);
                LOAD(0x67, fortress_802F1774);
                enemy_command_signals = 2;
            }
        }
        stage_arena_mark = arena_next_payload_peek();
        stage_setup_count = 1;
    } else {
        arena_rewind(stage_arena_mark);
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
    if (ENCOUNTER)
        player_actor->render ^= 0x10;
    if (g_stage_selector == 9) {
        saved = scene_object_count;
        LOAD(0x68, extra);
        LOAD(0x69, field_800C271C);
        scene_link_tables(extra, 0, &fortress_boss_pose, field_802C1A00, field_802E82A0);
        scene_actors = actor_alloc();
        actor_list_insert(scene_actors, &active_actors);
        scene_actors->render = 0x80;
        scene_actors->flags = 0x60;
        scene_actors->leaf_model = 1;
        ((ActorScale *)scene_actors)->x = 0x31;
        ((ActorScale *)scene_actors)->y = 0x31;
        scene_actors->base = scene_tree;
        scene_actors->bounds = fortress_boss_pose;
        scene_actors->x = 0;
        scene_actors->y = 0xBB800;
        scene_actors->z = 0;
        scene_actors->yaw = 0x400;
        encounter_actor = scene_actors;
        scene_object_count = saved;
    }
    view_position[0] = (u32)player_actor->x - stage_camera.bias_x - ((u32)stage_camera.width << 7);
    view_position[1] = (u32)player_actor->y - view_height_above_floor - stage_camera.bias_y - ((u32)stage_camera.height << 7);
    view_position[2] = (u32)player_actor->z - ((u32)view_scale << 8);
    scene_publish_layer_offsets(0);
    controller_clone_alloc(0x15, scene_animate_layer_actor);
    controller_clone_alloc(0x15, scene_update_layer_origins);
    for (i = 399; i >= 0; --i)
        field_801AE720[i].value = -1;
    controller_clone_alloc(0x70, enemy_command_interpret);
    if (g_stage_selector < 8) {
        fortress_target_802EEF50();
        enemy_command_script = field_800B33A8;
        controller_clone_alloc(0x15, mark_nearest_enemy_by_x);
        controller_clone_alloc(0x15, cull_offscreen_enemies);
    } else {
        fortress_target_802EEDD0();
        enemy_command_script = field_800B3C88;
    }
    palette_upload(field_800B182C, 0x100, 0x8A, 0);
    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    display_wait_for_swap_idle(0);
    controller_clone_alloc(0x15, gameplay_hud);
    controller_clone_alloc(0x17, actor_separation_process);
    controller_clone_alloc(0x15, draw_item_status_loop);
    difficulty = difficulty_setting;
    controller_clone_alloc(0x101, stage_fade_in);
    loading_text_active = 0;
    frame_loop_enabled = 1;
    wess_queue_music_level(music_volume * 127 / 100);
    wess_queue_sfx_level(effects_volume * 127 / 100);
    message = (int *)music_track_params;
    *message = 0x100;
    music_track_params[11] = 1;
    if (g_stage_selector < 8) {
        if (ENCOUNTER)
            wess_play_tagged_event_with_params(g_stage_selector != 4 ? 0x23F : 0x240, 1, (int)music_track_params);
        else
            wess_play_tagged_event_with_params(0x23E, 1, (int)music_track_params);
    } else if (g_stage_selector == 8) {
        wess_queue_music_level((signed char)music_volume);
        wess_play_tagged_event_with_params(0x246, 1, (int)message);
    } else {
        wess_queue_music_level(music_volume * 80 / 100);
        wess_play_tagged_event_with_params(0x247, 1, (int)message);
    }
    controller_clone_alloc(0x75, stage_enable_gameplay);
    controller_exit_current();
}
