#include "resource_calls.h"
#include "stage_storage.h"
#include "actors.h"
#include "matrix_ops.h"
extern void wess_stop_all(void), draw_begin_frame(void), reset_image_slots(void), func_80064930(void);
extern void arena_hard_reset(void), arena_cursor_reset(void);
extern u32 arena_bump_alloc(u32), arena_next_payload_peek(void);
extern int raw_file_load(int, void *);
extern void load_image_package(byte *);
extern void func_800707CC(int, int, int), actor_reset_world_state(void), func_800707EC(void *);
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern short g_stage_selector, gameplay_started, game_mode;
extern int field_8009A91C, stage_setup_count, view_divisor, field_8009A90C, frame_loop_enabled, frame_hold_count;
extern int texture_mode, stage_id, field_8009A618, field_8009A61C;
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
