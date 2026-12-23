#include "draw_brightness.h"
#include "action_calls.h"
extern void draw_ui_texture(byte *, int, int, int, int);
extern byte field_800B2BD4[], field_800B29D0[];
extern void frontend_show_first_logo(void), frontend_show_second_logo(void);
#include "restart.h"
extern short effects_volume, music_volume, player_buttons;
extern signed char field_800A5FAF;
extern int frame_loop_enabled;
extern void reset_frontend_state(void), wess_queue_music_level(signed char), wess_queue_sfx_level(signed char),
    wess_set_pan_mode(signed char);
extern void frontend_show_no_controller(void), wess_stop_all(void), audio_load_all_events(void), note_manager_run(void),
    title_menu_process(void);
extern void glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern byte field_800AED98[], field_800AEDB4[], field_800AEDC0[], field_800AEDD8[],
    field_800AEDF0[];
extern byte field_800AEE08[], field_800AEE24[], field_800AEE3C[], field_800AEE54[],
    field_800AEE68[];
extern byte field_800AEE80[], field_800AEE98[], field_800AEEA8[], field_800B2724[];
/* Repeated calls retain the per-line addresses and individual Y positions. */
#define LINE(text, y) glyph_draw_aligned_text(text, 160, y, 1, field_800B2724, 10, 1)
void frontend_run_boot_screens(void)
{
    int frame;
    reset_frontend_state();
    wess_queue_music_level(music_volume * 127 / 100);
    frame = 0;
    wess_queue_sfx_level(effects_volume * 127 / 100);
    wess_set_pan_mode(field_800A5FAF);
    frame_loop_enabled = 1;
    frontend_show_no_controller();
    wess_stop_all();
    do {
        LINE(field_800AED98, 40);
        LINE(field_800AEDB4, 52);
        LINE(field_800AEDC0, 64);
        LINE(field_800AEDD8, 76);
        LINE(field_800AEDF0, 96);
        LINE(field_800AEE08, 108);
        LINE(field_800AEE24, 120);
        LINE(field_800AEE3C, 132);
        LINE(field_800AEE54, 144);
        LINE(field_800AEE68, 164);
        LINE(field_800AEE80, 176);
        LINE(field_800AEE98, 188);
        LINE(field_800AEEA8, 208);
        controller_wait(1);
    } while (++frame < 120);
    audio_load_all_events();
    /* Reproduce the address materialization on this load. This does not
     * establish volatility for other accesses to the same halfword. */
    if (*(volatile u16 *)&player_buttons & 0x800) note_manager_run();
    frontend_show_first_logo();
    frontend_show_second_logo();
    draw_set_brightness(128);
    frame_loop_enabled = 1;
    RESUME_WITH_TARGET(title_menu_process);
}

void frontend_show_first_logo(void)
{
    int i;
    draw_set_brightness(0);
    controller_clone_alloc(0x101, panel_fade_in);
    for (i = 149; i != -1; i--) {
        draw_ui_texture(field_800B2BD4, 0x3b4, 30, 80, 0);
        draw_ui_texture(field_800B2BD4, 0x3b5, 229, 107, 0);
        if (i == 32) controller_clone_alloc(0x101, panel_fade_out);
        controller_wait(2);
    }
}
void frontend_show_second_logo(void)
{
    int i;
    draw_set_brightness(0);
    controller_clone_alloc(0x101, panel_fade_in);
    for (i = 149; i != -1; i--) {
        draw_ui_texture(field_800B29D0, 0x3b2, 18, 40, 0);
        draw_ui_texture(field_800B29D0, 0x3b3, 218, 40, 0);
        if (i == 32) controller_clone_alloc(0x101, panel_fade_out);
        controller_wait(2);
    }
}
