#include "resource_calls.h"
#include "action_calls.h"
extern int D_8009FBEC;
extern Actor *actor_alloc(void);
extern u32 arena_bump_alloc(u32 size);
extern void arena_cursor_reset(void);
extern u32 arena_next_payload_peek(void);
extern byte field_8009A8AC[];
extern int field_8009A91C;
extern int frame_hold_count;
extern int frame_loop_enabled;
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
extern int field_8009A618, field_8009A61C;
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
