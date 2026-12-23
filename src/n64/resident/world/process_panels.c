#include "draw_brightness.h"
#include "input_history.h"
#include "glyph_text.h"
#include "action_calls.h"

extern short loading_text_active, field_8009AFF4, input_tape_mode, game_mode;
extern int loading_text, frame_loop_enabled;
extern void presentation_setup(int, int, int);
extern void reset_image_slots(void), reset_frontend_state(void);
extern void title_menu_process(void), frontend_run_boot_screens(void), continue_panel_run(void);

void draw_load_wait_text(void)
{
    loading_text_active = 1;
    do {
        presentation_setup(220, 20, 1);
        glyph_draw_fixed_text((byte *)loading_text);
        controller_wait(2);
    } while (loading_text_active);
    controller_exit_current();
}

void return_to_title_menu(void)
{
    frame_loop_enabled = 1;
    draw_set_brightness(128);
    presentation_setup(115, 110, 1);
    glyph_draw_fixed_text((byte *)loading_text);
    controller_wait(2);
    presentation_setup(115, 110, 1);
    glyph_draw_fixed_text((byte *)loading_text);
    controller_wait(2);
    reset_image_slots();
    reset_frontend_state();
    controller_clone_alloc(0x15, title_menu_process);
    frame_loop_enabled = 1;
    controller_exit_current();
}

void frontend_launch_boot_screens(void)
{
    controller_clone_alloc(0x15, frontend_run_boot_screens);
    frame_loop_enabled = 1;
    controller_exit_current();
}

/* 80015614 supplies four argument words. Only a0 is read. */
void input_require_active_side(int value, int side, int mode, int id)
{
    if ((u16)game_mode != 0x13) {
        if ((u16)value != 1) controller_exit_current();
        if ((u16)game_mode == 9 ||
            (((u16)game_mode != 2) & ((u16)game_mode != 0x19))) goto stop;
        return;
    }
stop:
    controller_exit_current();
}

void demo_playback_process(void)
{
    controller_wait(20);
    controller_wait(120);
    if (input_tape_mode) {
        field_8009AFF4 = 1;
        do {
            controller_wait(2);
        } while (input_tape_mode);
    }
    controller_clone_alloc(0, continue_panel_run);
    controller_exit_current();
}
