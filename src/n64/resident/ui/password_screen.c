#include "pad_accessory.h"
#include "action_calls.h"

/* Option 3 in options_menu_run. The six displayed characters are edited in place
 * and compared one byte at a time. Slot 6 is the confirmation cursor. */
extern int D_8009F740;
extern int field_800A0318;
extern short difficulty_setting;
extern short start_lives;
extern byte field_800AE948[];
extern byte field_800AE9B8[];
extern byte field_800AE9C0[];
extern byte field_800AE9D4[];
extern byte field_800AE9E4[];
extern byte field_800AE9F8[];
extern byte field_800B15B0[];
extern byte field_800B20B4[];
extern byte field_800B22B8[];
extern byte field_800B273C[];
extern volatile u16 player_buttons[];
extern int player_experience;
extern byte music_track_params[];
extern int stage_setup_count;
extern void new_run_process(void);
extern void story_show_book_or_credits(short mode);
extern void credits_end_stub(int);
extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern void sfx_play_panned(int slot, int arg, int value);
extern void draw_ui_texture(byte *a0, int a1, int x, int y, int flags);
extern int password_step_letter(char *s, int i, int d);
extern void password_show_denied(void);
extern void wess_stop_all(void);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern u16 g_stage_selector;
extern int stage_id;
extern void stock_default_inventory_loader(void);
extern int g_default_inventory_template[10];
extern char field_800AE940[];
extern byte field_800AE954[], field_800AE970[], field_800AE988[], field_800AE9A0[];

#define PAD player_buttons[0]
#define PRESSED(mask) ((PAD & (mask)) && !(prev & (mask)))
#define BACKDROP() (\
    draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0), \
    draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0), \
    draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0), \
    draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0))
#define CODE(a, b, c, d, e, f) \
    (code[0] == a && code[1] == b && code[2] == c && code[3] == d && code[4] == e && code[5] == f)

void password_menu_run(Controller *self)
{
    int prev, i, x;
    char *p;
    int cursor = 0;
    int confirm = 0;
    int saved;  /* initialized on the only transition into confirmation */
    byte glyph[2] = {0, 0};
    char *code = field_800AE940;

    difficulty = difficulty_setting;
    prev = -1;
    /* This masked value cannot equal 1. Preserve the stock comparison and
     * volatile pad reads. The exits are in the button handlers. */
    while ((PAD & 0x800) != 1) {
        BACKDROP();
        if (!confirm) {
            if (PRESSED(1)) {
                sfx_play_panned(0x1FD, 0, 0x3F);
                return;
            }
            if (PRESSED(0x4000)) {
                sfx_play_panned(0x1FC, 0, 0x3F);
                saved = cursor;
                cursor = 6;
                confirm = 1;
            }
            /* Independent of the confirmation edge above. A simultaneous
             * character change can still reach code[6] on this frame. */
            if (PRESSED(0x8000)) {
                sfx_play_panned(0x1FC, 0, 0x3F);
                if (cursor > 0)
                    cursor--;
                else
                    cursor = 5;
            } else if (PRESSED(0x2000)) {
                if (cursor < 5) {
                    sfx_play_panned(0x1FC, 0, 0x3F);
                    cursor++;
                } else {
                    cursor = 0;
                }
            } else if (PRESSED(0x10)) {
                sfx_play_panned(0x1FC, 0, 0x3F);
                code[cursor] = password_step_letter(code, cursor, -1);
            } else if (PRESSED(0x40)) {
                sfx_play_panned(0x1FC, 0, 0x3F);
                code[cursor] = password_step_letter(code, cursor, 1);
            }
        } else {
            if (PRESSED(1)) {
                sfx_play_panned(0x1FD, 0, 0x3F);
                return;
            }
            if (PRESSED(0x1000)) {
                sfx_play_panned(0x1FC, 0, 0x3F);
                cursor = saved;
                confirm = 0;
            } else if (PRESSED(2)) {
                sfx_play_panned(0x1FD, 0, 0x3F);
                break;
            }
        }

        glyph_draw_aligned_text(field_800AE948, 160, 20, 1, field_800B22B8, 0x320, 1);
        glyph_draw_aligned_text(field_800AE954, 160, 50, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE970, 160, 65, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE988, 160, 80, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE9A0, 160, 95, 1, field_800B15B0, 0x3DF, 1);
        for (i = 0, x = 110, p = code; i < 6; i++) {
            glyph[0] = *p;
            glyph_draw_aligned_text(glyph, x, 130, 1, field_800B273C, 0x3DF, 1);
            x += 20;
            p++;
        }
        glyph_draw_aligned_text(field_800AE9B8, 160, 210, 1, field_800B15B0, 0x3DF, 1);

        /* Menu convention at +6F8 is a selector, never dereferenced here. */
        self->arg1 = (struct Pickup *)3;
        self->arg0 = cursor;
        if (cursor != 6)
            self->args[0] = 0;
        else
            self->args[0] = 1;
        prev = PAD;
        controller_wait(1);
    }

    stage_id = -1;
    if (CODE('T', 'H', 'W', 'M', 'S', 'B')) {
        stage_id = 1;
        player_experience = 50;
    }
    if (CODE('Z', 'V', 'R', 'K', 'D', 'M')) {
        stage_id = 2;
        player_experience = 260;
    }
    if (CODE('C', 'N', 'S', 'Z', 'D', 'G')) {
        stage_id = 3;
        player_experience = 150;
    }
    if (CODE('R', 'G', 'T', 'K', 'C', 'S')) {
        if (difficulty < 2) {
            password_show_denied();
            return;
        }
        stage_id = 4;
        player_experience = 700;
    }
    if (CODE('J', 'Y', 'P', 'P', 'H', 'D')) {
        stage_id = 5;
        player_experience = 500;
    }
    if (CODE('Q', 'F', 'T', 'L', 'W', 'N')) {
        if (difficulty < 2) {
            password_show_denied();
            return;
        }
        stage_id = 8;
        player_experience = 800;
    }
    if (CODE('X', 'J', 'K', 'N', 'Z', 'T')) {
        if (difficulty < 2) {
            password_show_denied();
            return;
        }
        stage_id = 9;
        player_experience = 2750;
    }
    if (CODE('G', 'T', 'T', 'B', 'H', 'R')) {
        start_lives = 1000;
        sfx_play_panned(0x142, 0, 0x3F);
    }
    if (CODE('C', 'R', 'V', 'D', 'T', 'S')) {
        wess_stop_all();
        story_show_book_or_credits(2);
        credits_end_stub(320);
        wess_play_tagged_event_with_params(0x22D, 1, (int)music_track_params);
    }
    if (CODE('T', 'D', 'F', 'C', 'L', 'T')) {
        D_8009F740 = 1;
        sfx_play_panned(0x63, 0, 0x3F);
    }
    if (CODE('N', 'X', 'C', 'V', 'S', 'Z')) {
        int slot;
        int item = 5;
        /* This changes the default template for subsequent loads. */
        for (slot = 9; slot >= 0; slot--)
            g_default_inventory_template[slot] = item;
        sfx_play_panned(0x142, 0, 0x3F);
    }
    if (CODE('Z', 'C', 'H', 'R', 'R', 'Y')) {
        if (difficulty < 2) {
            password_show_denied();
            return;
        }
        stage_id = 9;
        player_experience = 20000;
    }

    if (stage_id != -1) {
        controller_remove(self);
        prev = PAD;
        pad_probe_accessory();
        while (field_800A0318 == 0) {
            if (PRESSED(2)) {
                pad_probe_accessory();
                break;
            }
            BACKDROP();
            glyph_draw_aligned_text(field_800AE9C0, 160, 75, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AE9D4, 160, 90, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AE9E4, 160, 105, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AE9F8, 160, 120, 1, field_800B15B0, 0x3DF, 1);
            prev = PAD;
            controller_wait(2);
        }
        stock_default_inventory_loader();
        stage_setup_count = 0;
        g_stage_selector = 0;
        controller_clone_alloc(0x15, new_run_process);
        controller_exit_current();
    }
}
