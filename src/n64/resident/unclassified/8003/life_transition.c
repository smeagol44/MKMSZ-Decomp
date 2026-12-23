#include "draw_brightness.h"
#include "action_calls.h"
extern void arena_rewind(u32 payload);
extern void controller_remove_masked(u16, u16);
extern byte input_map_empty[];
extern u16 active_items;
extern short player_buttons;
extern short stage_reload_pending;
extern u32 stage_arena_mark;
extern short game_mode;
extern void pad_cancel_pulses(void);
extern void actor_reset_world_state(void);
extern void new_run_process(void);
extern void dispatch_stage_loader(void);
extern void stage_color_stub(int a, int b, int c);
extern void reset_image_slots(void);
extern void continue_panel_run(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern int sfx_descriptor_status(int slot);
extern void wess_stop_all(void);
extern void wess_queue_global_resume(int);
extern unsigned int lives;
extern short scheduler_mode;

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
