/* Stage start, gameplay switches and ending. */
#include "action_calls.h"
#include "motion_status.h"
#include "thread_setup.h"
#include "message_queue.h"
#include "resource_calls.h"
#include "actors.h"
#include "stage_storage.h"
#include "matrix_ops.h"
#include "draw_brightness.h"
#include "frame_camera.h"
#include "actor_slots.h"

extern void arena_hard_reset(void);
extern int frame_loop_enabled;
extern short stage_reload_pending;
extern void reset_frontend_state(void);
extern void continue_panel_run(void);
extern void wess_stop_all(void);
extern unsigned int lives;
extern short continues_left;
extern void story_play_book(short);
extern void credits_run(void);
extern byte field_8009A8AC[];
extern void draw_begin_frame(void);
extern void reset_image_slots(void);
extern void func_80064930(void);
extern void arena_cursor_reset(void);
extern u32 arena_bump_alloc(u32);
extern u32 arena_next_payload_peek(void);
extern int raw_file_load(int, void *);
extern void load_image_package(byte *);
extern void func_800707CC(int, int, int);
extern void actor_reset_world_state(void);
extern void func_800707EC(void *);
extern void transform_install_rotation(void *);
extern void transform_install_translation(void *);
extern short g_stage_selector;
extern short gameplay_started;
extern short game_mode;
extern int field_8009A91C;
extern int stage_setup_count;
extern int view_divisor;
extern int field_8009A90C;
extern int frame_hold_count;
extern int texture_mode;
extern int stage_id;
extern int field_8009A618;
extern int field_8009A61C;
extern u32 stage_arena_mark;
extern int D_8009A900;
extern int stage_view_mode;
extern int D_802E6E44;
extern int D_8009FBEC;
extern void *decode_cursor;
extern int D_802E82AC;
extern Transform view_matrix;
extern int D_8009A5F4[3];
extern short D_8009A604[3];
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern byte enemies_held;
extern short field_800EEB7C;
extern int gameplay_hold;
extern short field_802C1A8C;
extern short scheduler_mode;
typedef struct { int x, y, z, w; u16 flags; u16 pad; } Rec20;
typedef struct { int x, y, w; } Rec12;
extern Rec20 *D_800A025C[];
extern Rec12 stage_start_rows[];
extern int front_layer;
extern int D_802C19D8;
extern int *scene_trigger;
extern int D_802F1194[];
extern int D_802F1214[];
extern void arena_rewind(u32 payload);
extern void controller_remove_masked(u16, u16);
extern byte input_map_empty[];
extern u16 active_items;
extern short player_buttons;
extern void pad_cancel_pulses(void);
extern void new_run_process(void);
extern void dispatch_stage_loader(void);
extern void stage_color_stub(int a, int b, int c);
extern void sfx_play_panned(int slot, int arg, int value);
extern int sfx_descriptor_status(int slot);
extern void wess_queue_global_resume(int);
extern int pad_read_sample_word(int);
extern int display_wait_for_swap_idle(int);
extern void stage_state_init(void);
extern void stage_save_menu_run(void);
extern void story_show_book_or_credits(short);
extern void stage_loading_panel_process(void);
extern void release_transient_image_slots(void);
extern void osInvalICache(void *, int);
extern void osInvalDCache(void *, int);
extern void *fill_bytes_signed_count(void *, int, int);
extern void stage_set_texture_package(int *);
extern void scene_link_tables(byte *, byte *, Bounds **, void *, void *);
extern void stage_create_player(void);
extern Actor *actor_alloc(void);
extern void scene_publish_layer_offsets(int);
extern void scene_animate_layer_actor(void);
extern void scene_update_layer_origins(void);
extern void enemy_command_interpret(void);
extern void mark_nearest_enemy_by_x(void);
extern void cull_offscreen_enemies(void);
extern void gameplay_hud(void);
extern void actor_separation_process(void);
extern void draw_item_status_loop(void);
extern void stage_enable_gameplay(void);
extern void wess_queue_music_level(signed char);
extern void wess_queue_sfx_level(signed char);
extern void wess_play_tagged_event_with_params(int, int, int);
extern short loading_text_active;
extern short field_8009A8A0;
extern short effects_volume;
extern short music_volume;
extern short enemy_command_signals;
extern u16 difficulty_setting;
extern u16 field_802E6E54;
extern byte field_80291C0C;
extern byte music_track_params[];
extern int view_height_above_floor;
extern int player_experience;
extern int view_scale;
extern byte *player_package;
extern byte *pickup_resources;
extern byte *field_80111EA8;
extern byte *field_802E82B4;
extern byte *scene_tree;
extern byte *field_801AE714;
extern byte *prison_intro_file;
extern byte *field_800C271C;
extern byte *field_802E7DC4;
extern byte *field_802E83E4;
extern byte *field_800C255C;
extern byte *field_800C25B8;
extern byte *field_802C19C0;
extern Bounds *scene_objects;
extern Bounds *fortress_boss_pose;
extern byte field_800BF28C[];
extern byte field_802C1B60[];
extern byte field_800B182C[];
extern byte field_800B1808[];
extern byte field_802C1A00[];
extern byte field_802E82A0[];
extern byte field_800B33A8[];
extern byte field_800B3C88[];
extern byte *enemy_command_script;
extern Actor *scene_actors;
extern Actor *encounter_actor;
extern int view_position[3];
extern int scene_object_count;
extern void overlay_target_802ECE30(void);
extern void fortress_target_802EEDD0(void);
extern void fortress_target_802EEED4(void);
extern void fortress_target_802EEF50(void);
extern byte fortress_end_802F1780[];
extern byte fortress_bss_802F1770[];
extern byte fortress_bss_end_802F1780[];
extern byte *fortress_802F1774;
typedef struct { byte pad[0x88]; u16 x, y; } ActorScale;
#define LOAD(id, dest) { \
    (dest) = (byte *)arena_bump_alloc(file_unpacked_size(id)); \
    raw_file_load(id, dest); \
}
#define ENCOUNTER ((g_stage_selector == 2 && !(field_802E6E54 & 1)) || \
                   (g_stage_selector == 3 && !(field_802E6E54 & 2)) || \
                   (g_stage_selector == 4 && !(field_802E6E54 & 4)))

void story_show_book_or_credits(short mode)
{
    wess_stop_all();
    if (mode == 2) credits_run();
    else story_play_book(mode);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
}

void stage_start_ending(void)
{
    stage_reload_pending = 0;
    wess_stop_all();
    arena_hard_reset();
    reset_frontend_state();
    story_show_book_or_credits(0xD);
    reset_frontend_state();
    frame_loop_enabled = 1;
    story_show_book_or_credits(2);
    continues_left = 0;
    lives = 0;
    continue_panel_run();
}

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

void reset_frontend_state(void)
{
    int unused[2];
    byte info[0x28];
    byte *table;
    int saved;

    wess_stop_all();
    field_8009A91C = 0;
    stage_setup_count = 0;
    game_mode = 1;
    arena_hard_reset();
    arena_cursor_reset();
    stage_arena_mark = arena_next_payload_peek();
    view_divisor = 0x100;
    D_8009A900 = 0x10000;
    g_stage_selector = 0;
    field_8009A90C = 1;
    frame_loop_enabled = 0;
    stage_view_mode = 2;
    frame_hold_count = 2;
    draw_begin_frame();
    draw_begin_frame();
    D_802E6E44 = 0;
    texture_mode = 0;
    D_8009FBEC = 1;
    arena_cursor_reset();
    reset_image_slots();
    table = (byte *)arena_bump_alloc(file_unpacked_size(0x5E));
    raw_file_load(0x5E, table);
    load_image_package(table);
    arena_cursor_reset();
    saved = stage_id;
    stage_id = 5;
    func_80064930();
    stage_id = saved;
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    decode_cursor = decode_buffer;
    func_800707EC(info);
    transform_set_translation(&view_matrix, D_8009A5F4);
    transform_rotation_yxz(D_8009A604, &view_matrix);
    transform_install_rotation(&view_matrix);
    transform_install_translation(&view_matrix);
    gameplay_started = 1;
    active_actors = 0;
    D_802E82AC = 0;
    g_player_controller = 0;
    player_actor = 0;
}

/* A separate class 0x75 clone owns this transition. A loader may have
 * finished allocating the player and HUD without ever reaching mode 7. */
void stage_enable_gameplay(void)
{
    game_mode = 7;
    controller_wait(8);
    while (controller_find_masked(0x101, 0xFFFF))
        controller_wait(2);
    while (frame_hold_count > 0)
        controller_wait(2);
    if ((stage_id == 0 && field_802C1A8C) || (stage_id == 4 && field_800EEB7C))
        gameplay_hold = 1;
    else
        gameplay_hold = 0;
    gameplay_started = 1;
    enemies_held = 0;
    game_mode = 2;
    scheduler_mode = 0;
    controller_exit_current();
}

void demo_enable_gameplay(void) {
    controller_wait(8);
    while (controller_find_masked(0x101, 0xFFFF))
        controller_wait(2);
    while (frame_hold_count > 0)
        controller_wait(2);
    gameplay_hold = 0;
    gameplay_started = 1;
    controller_exit_current();
}

void stage_begin_scene_change(int state)
{
    short reason = state;

    stage_reload_pending = 0;
    g_current_controller->type = 0x15;
    controller_remove_masked(0x400U, 0xFFFFU);
    if (scheduler_mode != 0) {
        wess_queue_global_resume(1);
    }
    game_mode = 0x1A;
    scheduler_mode = 0;
    if (reason != 0x1B) {
        actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
        special_lock = 1;
        sfx_play_panned(0xAA, 2, 0x40);
        controller_clone_alloc(0x101, stage_fade_out);
        while (controller_find_masked(0x101, 0xFFFF) || sfx_descriptor_status(0xAA) == 3)
            controller_wait(2);
    }
    pad_cancel_pulses();
    wess_stop_all();
    actor_reset_world_state();
    arena_rewind(stage_arena_mark);
    if ((reason == 0x16) | (reason == 0x1B)) {
        stage_reload_pending = 1;
        player_buttons = 0;
        dispatch_stage_loader();
    }
    active_items = 0;
    if (lives == 0) {
        continue_panel_run();
        controller_remove_masked(0U, 0U);
        reset_image_slots();
        controller_clone_alloc(0x15, new_run_process);
        controller_clone_alloc(0x101, stage_fade_in);
        controller_wait(0xC);
        controller_exit_current();
        return;
    }
    lives -= 1;
    player_buttons = 0;
    stage_color_stub(0xFF, 0xFF, 0xFF);
    dispatch_stage_loader();
}

void fighter_set_checkpoint_position(Actor *a)
{
    if (g_stage_selector >= 2) {
        int w;
        a->x = a->previous_x = D_800A025C[stage_id][g_stage_selector - 1].x;
        a->y = a->previous_y = D_800A025C[stage_id][g_stage_selector - 1].y;
        a->z = a->previous_z = D_800A025C[stage_id][g_stage_selector - 1].z;
        a->layer = w = D_800A025C[stage_id][g_stage_selector - 1].w;
        a->render |= D_800A025C[stage_id][g_stage_selector - 1].flags;
        front_layer = w;
        D_802C19D8 = w + 1;
    } else {
        a->x = a->previous_x = stage_start_rows[stage_id].x;
        a->y = a->previous_y = stage_start_rows[stage_id].y;
        a->z = a->previous_z = 0;
        front_layer = stage_start_rows[stage_id].w;
        a->layer = front_layer;
        D_802C19D8 = front_layer + 1;
    }
}

void test_arena_toggle_triggers(void)
{
    int *p = D_802F1194;
    int *q = D_802F1214;
    int a = scene_trigger[0xB4 / 4];
    int b = scene_trigger[0xF0 / 4];
    for (;;) {
        p[0] = a;
        q[0] = b;
        q[-2] = 7;
        p[-2] = 7;
        controller_wait(900);
        q[-2] = 0;
        p[-2] = 0;
        controller_wait(900);
        controller_wait(2);
    }
}
