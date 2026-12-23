#include "model_grid.h"
#include "draw_brightness.h"
#include "glyph_text.h"
#include "action_calls.h"

typedef struct { short x[9]; } Offsets;
extern Offsets field_800AD490;
extern byte field_800AD4A4[];
extern byte field_800AD4B0[];
extern byte field_800AD4B4[];
extern byte field_800AD4B8[];
extern byte field_800AD4C4[];
extern byte field_800AD4D0[];
extern byte field_800AD4E4[];
extern byte field_800AD4F4[];
extern byte field_800AD500[];
extern byte field_800AD514[];
extern byte field_800AD528[];
extern byte field_800AD53C[];
extern byte field_800AD548[];
extern byte field_800AD560[];
extern byte field_800AD570[];
extern byte field_800AD580[];
/* Scalar alias for the initial reset of player_buttons[0]. */
extern volatile u16 player_buttons[];
extern volatile u16 pad_800BF2EE;
#define PAD player_buttons[0]
extern u16 active_items;
extern short start_lives;
extern short scripted_uppercut_state;
extern short stage_reload_pending;
extern short continues_left;
extern short gameplay_started;
extern short game_mode;
extern short g_stage_selector;
extern short scheduler_mode;
extern int frame_loop_enabled;
extern int backdrop_hidden;
extern int gameplay_hold;
extern int player_experience;
extern int stage_setup_count;
extern int stage_id;
extern u32 lives;
extern u32 stage_awards;
extern byte field_800B26E8[];
extern void controller_remove_masked(u16, u16);
extern void pad_cancel_pulses(void);
extern void actor_reset_world_state(void);
extern void return_to_title_menu(void);
extern void dispatch_stage_loader(void);
extern void text_draw_repeated_digit(int, int);
extern void glyph_draw_at_cursor(int, int);
extern void wess_stop_all(void);
extern int palette_acquire(byte *, short, short);
extern void presentation_setup(int, int, int);
#define LINE(x, y, data) \
    presentation_setup(x, y, 2); \
    glyph_draw_fixed_text(data)

void continue_panel_run(void)
{
    int frames = 0;
    Offsets offsets = field_800AD490;
    int stage = stage_id;
    int palette = palette_acquire(field_800B26E8, 0x100, 0);
    register int mode __asm__("$23");
    int countdown;
    int changed;
    int selected;
    int timer;
    short frame;
    register u32 previous __asm__("$20");

    /* The first comparison uses incoming s4 even though PAD is cleared. */
    __asm__("" : "=r"(previous));
    controller_remove_masked(0x12, 0xFFFF);
    controller_remove_masked(0x400, 0xFFFF);
    mode = (u16)game_mode;
    countdown = 9;
    scheduler_mode = 0;
    stage_reload_pending = 0;
    selected = 1;
    pad_cancel_pulses();
    game_mode = 0x1A;
    active_items = 0;
    frame = 0;

    if (!lives) {
        game_mode = 0x17;
        actor_reset_world_state();
        stage_id = -1;
        draw_set_brightness(0x80);
        pad_800BF2EE = 0;
        controller_remove_masked(0, 0);
        if (continues_left > 0) {
            timer = 299;
            for (;;) {
                if ((PAD & 2) && timer < 270)
                    goto decided;
                changed = PAD ^ previous;
                {
                    /* Preserve the second read and its explicit zero extension. */
                    register int held __asm__("$3") = PAD;
                    __asm__("" : "=r"(held) : "0"(held));
                    previous = (u16)held;
                }
                if ((previous & 0x4000) && (changed & 0x4000))
                    selected ^= 1;
                if ((previous & 0x1000) && (changed & 0x1000))
                    selected ^= 1;
                LINE(0x64, 0x60, field_800AD4A4);
                glyph_draw_at_cursor(0x346, 0x1C1);
                presentation_setup(0xE8, 0x60, 2);
                text_draw_repeated_digit(countdown, 1);
                LINE(0x90, 0x72, field_800AD4B0);
                LINE(0x90, 0x84, field_800AD4B4);
                LINE(0x78, 0xC0, field_800AD4B8);
                text_draw_repeated_digit(continues_left, 1);
                if (selected)
                    presentation_setup(0x7E - offsets.x[frame >> 1], 0x70, 2);
                else
                    presentation_setup(0x7E - offsets.x[frame >> 1], 0x82, 2);
                glyph_draw_at_cursor((frame >> 1) + 0x30C, palette);
                if ((++frame >> 1) >= 9)
                    frame = 0;
                if (frames++ >= 30) {
                    countdown--;
                    frames = 0;
                }
                controller_wait(2);
                if (timer-- <= 0) break;
            }
        decided:
            if (!selected) {
                timer = 149;
                for (;;) {
                    if (mode == 0x19 || ((PAD & 2) && timer < 60))
                        goto finish;
                    LINE(0x60, 0x6E, field_800AD4C4);
                    controller_wait(2);
                    if (timer-- <= 0) goto finish;
                }
            }
        } else {
            if (stage == 4 && g_stage_selector == 0 && difficulty < 2) {
                frame_loop_enabled = 1;
                timer = 299;
                do {
                    if (mode == 0x19 || ((PAD & 2) && timer < 60))
                        break;
                    LINE(0x2D, 0x37, field_800AD4D0);
                    LINE(0x37, 0x55, field_800AD4E4);
                    LINE(0x5A, 0x73, field_800AD4F4);
                    LINE(0x2D, 0x91, field_800AD500);
                    LINE(0x2F, 0xAF, field_800AD514);
                    controller_wait(2);
                } while (timer-- > 0);
            }
            if (stage == 9 && g_stage_selector == 8 && player_experience < 0x13EC) {
                timer = 299;
                do {
                    if (mode == 0x19 || ((PAD & 2) && timer < 60))
                        break;
                    LINE(0x1A, 0x26, field_800AD528);
                    LINE(0x57, 0x44, field_800AD53C);
                    LINE(0x17, 0x62, field_800AD548);
                    LINE(0x36, 0x80, field_800AD560);
                    LINE(0x44, 0x9E, field_800AD570);
                    LINE(0x50, 0xBC, field_800AD580);
                    controller_wait(2);
                } while (timer-- > 0);
            }
            timer = 149;
            do {
                if (mode == 0x19 || ((PAD & 2) && timer < 60))
                    break;
                LINE(0x60, 0x6E, field_800AD4C4);
                controller_wait(2);
            } while (timer-- > 0);
            selected = 0;
        }
    finish:
        if (!selected) {
            controller_wait(4);
            stage_id = stage;
            controller_remove_masked(0, 0);
            stage_setup_count = 0;
            scripted_uppercut_state = 0;
            model_grid_gate = 0;
            gameplay_hold = 0;
            gameplay_started = 0;
            backdrop_hidden = 0;
            g_stage_selector = 0;
            stage_awards = 0;
            controller_clone_alloc(0x15, return_to_title_menu);
            controller_exit_current();
        }
        controller_clone_alloc(0x101, stage_fade_out);
        while (controller_find_masked(0x101, 0xFFFF))
            controller_wait(2);
        stage_id = stage;
        continues_left--;
        lives = start_lives;
    }
    lives--;
    controller_wait(30);
    controller_clone_alloc(0x101, stage_fade_out);
    while (controller_find_masked(0x101, 0xFFFF))
        controller_wait(2);
    wess_stop_all();
    controller_clone_alloc(0x15, dispatch_stage_loader);
    controller_wait(2);
}
