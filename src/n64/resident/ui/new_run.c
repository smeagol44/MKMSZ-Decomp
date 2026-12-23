/* Starting a new run. */
#include "model_grid.h"
#include "action_calls.h"
#include "resource_calls.h"

extern int D_8009FBEC;
extern int stage_min_x;
extern int stage_max_x;
extern void controller_remove_masked(u16, u16);
extern int earth_boss_active;
extern int prison_bridge_boss_active;
extern int field_8009A900;
extern int field_8009A90C;
extern int stage_view_mode;
extern int field_8009A91C;
extern int frame_loop_enabled;
extern int field_8009F714;
extern int field_8009F718;
extern int backdrop_hidden;
extern u16 active_items;
extern short start_lives;
extern short start_continues;
extern byte enemies_held;
extern short scripted_uppercut_state;
extern int stage_min_y;
extern int gameplay_hold;
extern int trigger_window_min_x[3];
extern int trigger_window_max_x;
extern int trigger_window_min_y;
extern int trigger_window_max_y;
extern short field_80111FB8;
extern unsigned char *decode_buffer;
extern short continues_left;
extern Controller *field_802909E0;
extern int stage_lower_bound;
extern byte bridge_boss_active;
extern short gameplay_started;
extern byte field_802C1B64;
extern unsigned char decode_memory[];
extern int stage_setup_count;
extern short floor_ice_active;
extern u16 items_to_consume;
extern short g_stage_selector;
extern unsigned int lives;
extern int pickup_y_max;
extern int pickup_y_min;
extern short scheduler_mode;
extern u32 stage_awards;
extern int view_divisor;
extern signed char field_8009A8E0;
extern int camera_shake_level;
extern signed char field_80111C6C;
extern Actor *actor_alloc(void);
extern u32 arena_bump_alloc(u32 size);
extern void arena_cursor_reset(void);
extern u32 arena_next_payload_peek(void);
extern byte field_8009A8AC[];
extern int frame_hold_count;
extern short stage_reload_pending;
extern short loading_text_active;
extern byte field_80291C0C;
extern byte *player_package;
extern Actor *scene_actors;
extern u32 stage_arena_mark;
extern int field_802E82AC;
extern void load_image_package(byte *);
extern void actor_reset_world_state(void);
extern void dispatch_stage_loader(void);
extern void draw_begin_frame(void);
extern void reset_image_slots(void);
extern void stage_transition_stub_a(void);
extern void stage_transition_stub_b(void);
extern void func_800707CC(int, int, int);
extern int field_8009A618;
extern int field_8009A61C;
extern void wess_stop_all(void);
extern int raw_file_load(int id, void *dst);
extern int stage_id;
extern void new_run_reset_state(void);
extern byte field_800B15D8[];

void new_run_process(void)
{
    /* The saved s0 starts at sp+0x40. The intervening area is untouched. */
    byte unused[0x30];
    /* s0 holds the palette across both uploads. Stock saves the file in s1. */
    register byte *table __asm__("$17");

    stage_reload_pending = 0;
    wess_stop_all();
    stage_transition_stub_b();
    stage_transition_stub_a();
    arena_cursor_reset();
    stage_arena_mark = arena_next_payload_peek();
    new_run_reset_state();
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    frame_hold_count = 0x1E;
    draw_begin_frame();
    draw_begin_frame();
    D_8009FBEC = 1;
    arena_cursor_reset();
    reset_image_slots();
    table = (byte *)arena_bump_alloc(file_unpacked_size(0x5F));
    raw_file_load(0x5F, table);
    load_image_package(table);
    arena_cursor_reset();
    player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
    raw_file_load(0x87, player_package);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    palette_upload(field_800B15D8, 0x100, 0x1C2, 0);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    active_actors = scene_actors = actor_alloc();
    field_802E82AC = 0;
    g_player_controller = 0;
    player_actor = 0;
    loading_text_active = 0;
    if (stage_id == 0) {
        field_80291C0C = 0;
    } else {
        field_80291C0C = 1;
    }
    field_8009A91C = 1;
    controller_clone_alloc(0x15, dispatch_stage_loader);
    controller_exit_current();
    field_8009A91C = 0;
    frame_loop_enabled = 1;
    controller_exit_current();
}

void new_run_reset_state(void)
{
    g_stage_selector = 0;
    field_8009A90C = 1;
    view_divisor = 0x100;
    field_8009A900 = 0x10000;
    scheduler_mode = 0;
    stage_view_mode = 2;
    frame_loop_enabled = 1;
    stage_setup_count = 0;
    camera_shake_level = 0;
    special_lock = 0;
    field_8009A8E0 = 0;
    prison_bridge_boss_active = 0;
    earth_boss_active = 0;
    decode_buffer = decode_memory;
    continues_left = (short) (u16) start_continues;
    lives = start_lives - 1;
    controller_remove_masked(0U, 0U);
    field_8009F718 = 4;
    field_8009F714 = 4;
    pickup_y_min = 0xBB8;
    pickup_y_max = 0x5208;
    field_8009A91C = 1;
    prison_bridge_boss_active = 0;
    bridge_boss_active = 0;
    field_80111FB8 = 0;
    scripted_uppercut_state = 0;
    field_802909E0 = 0;
    backdrop_hidden = 0;
    D_8009FBEC = 1;
    floor_ice_active = 0;
    stage_min_y = 0x80010000;
    stage_lower_bound = 0x7FFF0000;
    stage_min_x = 0x80010000;
    stage_max_x = 0x7FFF0000;
    trigger_window_min_y = 0x80010000;
    trigger_window_max_y = 0x7FFF0000;
    trigger_window_min_x[0] = 0x80010000;
    trigger_window_max_x = 0x7FFF0000;
    stage_setup_count = 0;
    gameplay_hold = 0;
    scripted_uppercut_state = 0;
    model_grid_gate = 0;
    gameplay_hold = 0;
    gameplay_started = 0;
    backdrop_hidden = 0;
    g_stage_selector = 0;
    stage_awards = 0;
    field_80111FB8 = 0;
    field_802C1B64 = 0;
    enemies_held = 0;
    field_80111C6C = 0;
    items_to_consume = 0;
    active_items = 0;
}
