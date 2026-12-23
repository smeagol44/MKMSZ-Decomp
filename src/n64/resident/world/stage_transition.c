#include "draw_brightness.h"
#include "actors.h"

extern short game_mode;
extern short player_buttons;
extern short scheduler_mode;
extern unsigned short g_stage_selector;
extern int stage_id;
extern int stage_setup_count;
extern int field_800C11E0;
extern byte field_8009FBC8[];
extern void dispatch_stage_loader(void);
void pad_cancel_pulses(void);
void actor_reset_world_state(void);
void stage_transition_stub_a(void);
void stage_transition_stub_b(void);
void stock_inventory_sanitizer(void);
void wess_stop_all(void);

/* The table contains stage IDs. 80016080 normalizes the negative value
 * only after preparing the next loader. arg0 requests a class 0x101 fade. */
void transition_to_mapped_stage(void)
{
    game_mode = 0x1a;
    controller_remove_masked(0x12, 0xffff);
    controller_remove_masked(0, 0);
    scheduler_mode = 0;
    pad_cancel_pulses();
    g_player_controller = 0;
    player_actor = 0;
    if (g_current_controller->arg0) {
        controller_wait(0x1e);
        controller_clone_alloc(0x101, stage_fade_out);
        while (controller_find_masked(0x101, 0xffff))
            controller_wait(2);
    }
    actor_reset_world_state();
    controller_wait(4);
    stock_inventory_sanitizer();
    stage_id = -field_8009FBC8[stage_id];
    player_buttons = 0;
    stage_setup_count = 0;
    g_stage_selector = 0;
    field_800C11E0 = stage_id;
    wess_stop_all();
    stage_transition_stub_b();
    stage_transition_stub_a();
    dispatch_stage_loader();
}
