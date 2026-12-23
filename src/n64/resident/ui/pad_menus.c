#include "model_grid.h"
#include "pad_accessory.h"
#include "save_buffer.h"
#include "action_calls.h"
#include "text_format.h"

/* Task 8B W4: pad-driven menu screens in the resident segment around
   80075000-80077400. Each screen loops on controller_wait, reads the pad word
   player_buttons (rising edges against the previous frame), draws a backdrop
   of four draw_ui_texture tiles and text lines through glyph_draw_aligned_text, and
   reports the cursor to its controller (fields 0x6F4-0x6FC). The stock
   text on each screen names it. trace_frontend_menus.py plays them. */

extern short effects_volume, music_volume, difficulty_setting, start_lives, start_continues, field_800A5FAE;
extern unsigned int lives;
extern short continues_left;
extern signed char field_800A5FAF;
extern volatile u16 player_buttons[];
#define PAD player_buttons[0]
extern byte field_800B15B0[], field_800B1D80[], field_800B20B4[], field_800B22B8[], field_800B273C[];
extern byte field_800B2724[], field_800AEAA8[], field_800AEB10[], field_800AEB1C[], field_800AEB24[];
extern char field_800AEB30[];
extern byte *field_800AEAFC[5];
extern byte field_800B24E0[], field_800AEBD8[];
extern byte *field_800AEBB4[9];
extern byte field_800AE9B8[], field_800AEA84[], field_800AEB34[], field_800AEB44[];
extern byte field_800AEB54[], field_800AEB60[], field_800AEB68[];
extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern void draw_ui_texture(byte *, int, int, int, int);
extern void audio_settings_sent_stub(void);
extern void wess_queue_sfx_level(signed char), wess_queue_music_level(signed char), wess_set_pan_mode(signed char);
extern void menu_draw_level_bar(int, int, int, int);
extern void button_map_to_rows(short *);
extern void button_map_store_row(short *, int);
extern void menu_draw_highlight(int, int, int, int);

extern byte field_800AE9C0[], field_800AE9D4[], field_800AE9E4[], field_800AE9F8[];
extern void wess_stop_all(void);
extern int stage_id;
extern u16 g_stage_selector;
extern int field_800A0318, player_experience, stage_setup_count;
extern void stock_default_inventory_loader(void);
extern void new_run_process(void);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define PRESSED(bit) ((PAD & (bit)) && !(prev & (bit)))

typedef struct {
    byte *e[5];
} NameTable;

typedef struct {
    byte *e[9];
} NameTable9;

extern short field_801114C8[8];
extern short field_802C0F94, input_tape_mode;
extern char field_800A632C[5];
extern byte field_800A6D32;
extern int field_800C11E0;
extern byte field_800AEA60[], field_800AED1C[], field_800AED24[], field_800AED40[];
extern byte field_800AED58[], field_800AED6C[], field_800AED84[], field_800B2760[];
extern byte field_800B22DC[], field_800AEC94[], field_800AECA8[];
extern byte field_800AEF64[], field_800AEF7C[], field_800AEF88[], field_800AEFA0[];
extern byte field_800AEFB0[], field_800AEEF8[], field_800AEEFC[];
extern byte field_800AF16C[], field_800AF180[], field_800AF19C[], field_800AF1B8[], field_800AF1D0[];
extern byte field_800AF1E4[], field_800AF1F4[], field_800AF210[], field_800AF220[], field_800AF230[];
extern byte field_800AF238[], field_800AF24C[];
extern int pad_repair_accessory(void);
extern byte field_800AF2D8[], field_800AF2E4[], field_800AF2EC[];
extern byte *field_800AF298[16];
extern byte controller_pak[], field_800A6D34[];
extern void pad_delete_note(byte *, byte *);
extern void pad_read_note_states(byte *, byte *, byte **, int *);
extern int note_step_selection(int, int, byte **);
extern void note_draw_list(byte *, byte **, int, short *, short *, short *);
extern void save_load_slot(int);
extern int save_pak_is_usable_or_full(void), pad_check_card_flag_clear(void);
extern int save_show_status(int, Controller *);
extern void dispatch_stage_loader(void), stage_transition_stub_a(void), stage_transition_stub_b(void);
extern void options_menu_run(Controller *);
extern void menu_cursor_process(void);
extern void controller_remove_masked(u16, u16);

typedef struct {
    byte *e[16];
} NameTable16;

extern int palette_acquire(byte *, short, short);
extern void presentation_setup(int, int, int), glyph_draw_at_cursor(int, int);
extern byte field_800B26E8[];

typedef struct { short xy[6][2]; } Spots6;
typedef struct { short xy[4][2]; } Spots4;
typedef struct { short xy[7][2]; } Spots7;
typedef struct { short xy[2][2]; } Spots2;
typedef struct { short dx[9]; } Offsets9;
extern Spots6 field_800AEC0C;
extern Spots4 field_800AEC24, field_800AEC34;
extern Spots2 field_800AEC44, field_800AEC68, field_800AEC70, field_800AEC78;
extern Spots7 field_800AEC4C;
extern Offsets9 field_800AEC80;
extern byte field_800AEED8[], field_800AEEE8[], field_800AEF00[], field_800AEF18[];
extern byte field_800AF088[], field_800AF0A0[], field_800AF0B8[];
extern void note_manager_run(void);
extern int g_live_inventory[10];
extern short undead_scorpion_flag, scripted_uppercut_state, gameplay_started;
extern int gameplay_hold, backdrop_hidden;
extern u32 stage_awards;
extern byte field_80291C0C;
extern byte field_800AEA08[], field_800AEA1C[], field_800AEA2C[], field_800AEA38[], field_800AEA4C[];
extern byte field_800AE948[];
extern byte field_800AF124[], field_800AF140[], field_800AF158[];
int save_prompt_repair(Controller *);

/* Rising edge against a pad word sampled once per frame. */
#define EDGE(bit) ((pad & (bit)) && !(prev & (bit)))

/* Message page (title field_800AE948, five lines) shown until 0x800 is the
   pad state (never exactly 1, as in options_sound_page) or button 1 is pressed.
   Called by password_menu_run when an entered code needs difficulty 2 or more. */
void password_show_denied(void)
{
    int prev;

    prev = 0;
    while ((PAD & 0x800) != 1) {
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AE948, 160, 20, 1, field_800B22B8, 0x320, 1);
        glyph_draw_aligned_text(field_800AEA08, 160, 50, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEA1C, 160, 65, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEA2C, 160, 80, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEA38, 160, 95, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEA4C, 160, 110, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE9B8, 160, 210, 1, field_800B15B0, 0x3DF, 1);
        if (PRESSED(1)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            return;
        }
        prev = PAD;
        controller_wait(1);
    }
}

/* Same layout as options_sound_page for three numeric entries: entry 0 steps
   difficulty_setting (0..4; at 2 or more it clamps start_lives to 6 and
   start_continues to 4), entry 1 start_lives (up to 12, or 6 when
   difficulty_setting >= 2, down to 3), entry 2 start_continues (up to 8 or 4,
   down to 1), on 0x2000/0x8000 edges. Each frame copies start_lives - 1
   to lives and start_continues to continues_left. Entry 0 is drawn from a
   local copy of the five-pointer table field_800AEAFC, the others through
   libc_sprintf with the format at field_800AEB30. */
void options_game_page(Controller *self)
{
    char buf[8];
    NameTable names;
    int sel;
    int prev;
    int editing;
    byte *name;

    sel = 0;
    editing = 0;
    names = *(NameTable *)field_800AEAFC;
    prev = -1;
    while ((PAD & 0x800) != 1) {
        lives = start_lives - 1;
        continues_left = start_continues;
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        if (PRESSED(0x4000)) {
            if (sel < 3) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                sel++;
            }
            editing = 0;
        }
        if (PRESSED(0x1000)) {
            if (sel > 0) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                sel--;
            }
            editing = 0;
        }
        if (editing == 1) {
            if (PRESSED(0x2000)) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                switch (sel) {
                case 0:
                    if (difficulty_setting < 4) {
                        difficulty_setting++;
                    }
                    if (difficulty_setting >= 2) {
                        start_lives = MIN(start_lives, 6);
                        start_continues = MIN(start_continues, 4);
                    }
                    break;
                case 1:
                    if ((difficulty_setting < 2 && start_lives < 12) ||
                        (difficulty_setting >= 2 && start_lives < 6)) {
                        start_lives++;
                    }
                    break;
                case 2:
                    if ((difficulty_setting < 2 && start_continues < 8) ||
                        (difficulty_setting >= 2 && start_continues < 4)) {
                        start_continues++;
                    }
                    break;
                }
            }
            if (PRESSED(0x8000)) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                switch (sel) {
                case 0:
                    if (difficulty_setting > 0) {
                        difficulty_setting--;
                    }
                    break;
                case 1:
                    if (start_lives > 3) {
                        start_lives--;
                    }
                    break;
                case 2:
                    if (start_continues > 1) {
                        start_continues--;
                    }
                    break;
                }
            }
        }
        if (PRESSED(1)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            return;
        }
        if (PRESSED(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            switch (sel) {
            case 0:
            case 1:
            case 2:
                editing = 1;
                break;
            default:
                return;
            }
        }
        glyph_draw_aligned_text(field_800AEAA8, 160, 20, 1, field_800B22B8, 0x320, 1);
        if (sel == 0 && editing) {
            glyph_draw_aligned_text(field_800AEB10, 160, 70, 1, field_800B273C, 0x3DF, 1);
        } else {
            glyph_draw_aligned_text(field_800AEB10, 160, 70, 1, field_800B15B0, 0x3DF, 1);
        }
        if (sel == 1 && editing) {
            glyph_draw_aligned_text(field_800AEB1C, 160, 110, 1, field_800B273C, 0x3DF, 1);
        } else {
            glyph_draw_aligned_text(field_800AEB1C, 160, 110, 1, field_800B15B0, 0x3DF, 1);
        }
        if (sel == 2 && editing) {
            glyph_draw_aligned_text(field_800AEB24, 160, 150, 1, field_800B273C, 0x3DF, 1);
        } else {
            glyph_draw_aligned_text(field_800AEB24, 160, 150, 1, field_800B15B0, 0x3DF, 1);
        }
        glyph_draw_aligned_text(field_800AE9B8, 160, 210, 1, field_800B15B0, 0x3DF, 1);
        name = names.e[difficulty_setting];
        glyph_draw_aligned_text(name, 160, 85, 1, field_800B2724, 10, 1);
        libc_sprintf(buf, field_800AEB30, start_lives);
        glyph_draw_aligned_text((byte *)buf, 160, 125, 1, field_800B2724, 10, 1);
        libc_sprintf(buf, field_800AEB30, start_continues);
        glyph_draw_aligned_text((byte *)buf, 160, 165, 1, field_800B2724, 10, 1);
        self->arg0 = sel;
        self->arg1 = (struct Pickup *)2;
        self->args[0] = 1;
        prev = PAD;
        controller_wait(1);
    }
}

/* Cursor over four entries (0-3, Up/Down 0x4000/0x1000 edges). Button 2
   on entries 0-2 enters edit mode; edit mode changes effects_volume or
   music_volume (0..99) while 0x2000/0x8000 is held, or toggles
   field_800A5FAE on their edges for entry 2. Button 2 on entry 3 or button 1
   leaves. Each frame forwards music_volume/effects_volume scaled by 127/100
   and field_800A5FAF to the audio setters 8007FCBC/8007FA70/8007FF14. */
void options_sound_page(Controller *self)
{
    int sel;
    int prev;
    int editing;
    byte *text;

    sel = 0;
    draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
    draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
    draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
    draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
    editing = 0;
    prev = -1;
    while ((PAD & 0x800) != 1) {
        wess_queue_music_level(music_volume * 127 / 100);
        wess_queue_sfx_level(effects_volume * 127 / 100);
        wess_set_pan_mode(field_800A5FAF);
        audio_settings_sent_stub();
        if (PRESSED(0x4000)) {
            if (sel < 3) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                sel++;
            }
            editing = 0;
        }
        if (PRESSED(0x1000)) {
            if (sel > 0) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                sel--;
            }
            editing = 0;
        }
        if (editing == 1) {
            if (PAD & 0x2000) {
                if (sel == 0) {
                    if (effects_volume < 99) {
                        effects_volume++;
                    }
                } else if (sel == 1) {
                    if (music_volume < 99) {
                        music_volume++;
                    }
                } else if (sel == 2) {
                    if (!(prev & 0x2000)) {
                        gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                        field_800A5FAE ^= 1;
                    }
                }
            }
            if (PAD & 0x8000) {
                if (sel == 0) {
                    if (effects_volume > 0) {
                        effects_volume--;
                    }
                } else if (sel == 1) {
                    if (music_volume > 0) {
                        music_volume--;
                    }
                } else if (sel == 2) {
                    if (!(prev & 0x8000)) {
                        gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                        field_800A5FAE ^= 1;
                    }
                }
            }
        }
        if (PRESSED(1)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            return;
        }
        if (PRESSED(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            switch (sel) {
            case 0:
            case 1:
            case 2:
                editing = 1;
                break;
            default:
                return;
            }
        }
        draw_ui_texture(field_800B1D80, 0x34, 110, 70, 0);
        draw_ui_texture(field_800B1D80, 0x34, 110, 125, 0);
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AEA84, 160, 20, 1, field_800B22B8, 0x320, 1);
        if (sel == 0 && editing) {
            glyph_draw_aligned_text(field_800AEB34, 160, 50, 1, field_800B273C, 0x3DF, 1);
        } else {
            glyph_draw_aligned_text(field_800AEB34, 160, 50, 1, field_800B15B0, 0x3DF, 1);
        }
        if (sel == 1 && editing) {
            glyph_draw_aligned_text(field_800AEB44, 160, 95, 1, field_800B273C, 0x3DF, 1);
        } else {
            glyph_draw_aligned_text(field_800AEB44, 160, 95, 1, field_800B15B0, 0x3DF, 1);
        }
        if (sel == 2 && editing) {
            glyph_draw_aligned_text(field_800AEB54, 160, 150, 1, field_800B273C, 0x3DF, 1);
        } else {
            glyph_draw_aligned_text(field_800AEB54, 160, 150, 1, field_800B15B0, 0x3DF, 1);
        }
        text = field_800AEB68;
        if ((short)field_800A5FAE == 1) {
            text = field_800AEB60;
        }
        glyph_draw_aligned_text(text, 160, 170, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE9B8, 160, 210, 1, field_800B15B0, 0x3DF, 1);
        menu_draw_level_bar(111, 71, effects_volume, 4);
        menu_draw_level_bar(111, 126, music_volume, 4);
        self->arg0 = sel;
        self->arg1 = (struct Pickup *)1;
        self->args[0] = 1;
        prev = PAD;
        controller_wait(1);
    }
}

/* Nine rows: eight key slots (cursor 0-7) and an exit row (8). Each frame
   button_map_to_rows fills keys[8]; each slot's name comes from a local copy of
   the nine-pointer table field_800AEBB4 indexed by its key, and the drawn
   widths are kept for the edit frame (menu_draw_highlight). In edit mode
   0x8000/0x2000 edges step the selected key (wrapping 0..7) and
   button_map_store_row(keys, sel) is called. Button 1 or 0x800 leaves; button 2
   enters edit mode, or leaves on the exit row. Writes -1 to controller field
   0x6F8 once. Nothing keeps one action from two buttons. */
void options_controller_page(Controller *self)
{
    short keys[8];
    short widths[8];
    NameTable9 names;
    int sel;
    int editing;
    int prev;
    int width;
    int i;
    int y;

    sel = 0;
    editing = 0;
    names = *(NameTable9 *)field_800AEBB4;
    self->arg1 = (struct Pickup *)-1;
    prev = -1;
    for (;;) {
        draw_ui_texture(field_800B24E0, 0x3BA, 0, 0, 0);
        draw_ui_texture(field_800B24E0, 0x3BB, 120, 0, 0);
        draw_ui_texture(field_800B24E0, 0x3BC, 220, 0, 0);
        draw_ui_texture(field_800B24E0, 0x3BD, 0, 120, 0);
        draw_ui_texture(field_800B24E0, 0x3BE, 120, 120, 0);
        draw_ui_texture(field_800B24E0, 0x3BF, 220, 120, 0);
        glyph_draw_aligned_text(field_800AEBD8, 160, 18, 1, field_800B22B8, 0x320, 1);
        width = glyph_draw_aligned_text(field_800AE9B8, 160, 210, 1, field_800B15B0, 0x3DF, 1);
        button_map_to_rows(keys);
        for (i = 0, y = 37; i < 8; i++) {
            widths[i] = glyph_draw_aligned_text(names.e[keys[i]], 48, y, 1, field_800B15B0, 0x3DF, 0);
            y += 22;
        }
        if (sel < 4) {
            menu_draw_highlight(15, sel * 22 + 31, 22, 21);
        } else if (sel < 8) {
            menu_draw_highlight(13, sel * 22 + 31, 24, 21);
        } else {
            menu_draw_highlight(160 - (width + 5) / 2, 208, width + 4, 13);
        }
        if (editing) {
            menu_draw_highlight(46, sel * 22 + 36, widths[sel] + 4, 12);
        }
        if (PRESSED(1) || PRESSED(0x800)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            return;
        }
        if (PRESSED(0x4000)) {
            if (sel < 8) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                sel++;
                editing = 0;
            }
        }
        if (PRESSED(0x1000)) {
            if (sel > 0) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                sel--;
                editing = 0;
            }
        }
        if (editing) {
            if (PRESSED(0x8000)) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                keys[sel]--;
            }
            if (PRESSED(0x2000)) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                keys[sel]++;
            }
            if (keys[sel] < 0) {
                keys[sel] = 7;
            }
            if (keys[sel] >= 8) {
                keys[sel] = 0;
            }
            button_map_store_row(keys, sel);
        }
        if (PRESSED(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            if (sel == 8) {
                return;
            }
            editing = 1;
        }
        prev = PAD;
        controller_wait(1);
    }
}

/* Process created by title_menu_process (a highlight marker for the menus). The
   tables of (x, y) pairs are local copies of field_800AEC0C..field_800AEC78,
   selected by the current controller's field 0x6F8 (records; -1 hides it)
   and indexed by its field 0x6F4 (the menu cursor). Each frame it draws
   sprite 0x3CC + frame / 2 (an 18-frame cycle) at x - offset[frame / 2],
   and a mirrored one at 320 - (x + offset) when field 0x6FC is 1. */
void menu_cursor_process(void)
{
    Spots6 s0 = field_800AEC0C;
    Spots4 s1 = field_800AEC24;
    Spots4 s2 = field_800AEC34;
    Spots2 s3 = field_800AEC44;
    Spots7 s4 = field_800AEC4C;
    Spots2 s5 = field_800AEC68;
    Spots2 s6 = field_800AEC70;
    Spots2 s7 = field_800AEC78;
    short (*screens[8])[2] = { s0.xy, s2.xy, s1.xy, s4.xy, s5.xy, s6.xy, s3.xy, s7.xy };
    Offsets9 off = field_800AEC80;
    int pal;
    int frame;
    int step;
    short (*spots)[2];

    pal = palette_acquire(field_800B26E8, 0x100, 0);
    for (;;) {
        for (frame = 0; frame < 18; frame++) {
            if (g_current_controller->arg1 != (struct Pickup *)-1) {
                spots = screens[(int)g_current_controller->arg1];
                                presentation_setup(spots[g_current_controller->arg0][0] - off.dx[frame / 2],
                                   spots[g_current_controller->arg0][1] - 2, 1);
                glyph_draw_at_cursor(frame / 2 + 0x3CC, pal);
                if (g_current_controller->args[0] == 1) {
                    presentation_setup(320 - (spots[g_current_controller->arg0][0] + off.dx[frame / 2]),
                                       spots[g_current_controller->arg0][1] - 2, 1);
                    glyph_draw_at_cursor(frame / 2 + 0x3CC, pal);
                }
            }
            controller_wait(1);
        }
    }
}

/* Save-slot list. Returns through save_show_status when pad_check_card_flag_clear or
   pad_probe_accessory report a status; shows a three-frame message, then
   save_read_buffer(&field_800B9BE0) (retrying while save_show_status returns
   nonzero). The list is laid out by save_draw_list(w, x, y, ids), which
   returns the entry count; the extra last row leaves. Button 2 on an entry
   shows a message until field_800A0318 is set or button 2 is pressed, then
   calls save_load_slot(ids[sel]). */
void save_load_menu(Controller *self)
{
    short w[16];
    short x[16];
    short y[16];
    short ids[16];
    int sel;
    int prev;
    int count; /* read before its first assignment on the first frame, as in the ROM */
    int status;
    int remaining;
    int width;

    sel = 0;
    prev = -1;
    self->arg1 = (struct Pickup *)-1;
    status = pad_check_card_flag_clear();
    if (status == 0) {
        status = pad_probe_accessory();
    }
    if (status != 0) {
        save_show_status(status, self);
        return;
    }
    for (;;) {
        remaining = 2;
        do {
            draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
            draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
            draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
            draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
            glyph_draw_aligned_text(field_800AEC94, 160, 75, 0, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AECA8, 160, 90, 0, field_800B15B0, 0x3DF, 1);
            controller_wait(1);
            remaining--;
        } while (remaining != -1);
        status = save_read_buffer(&field_800B9BE0);
        if (status == 0) {
            break;
        }
        if (save_show_status(status, self) == 0) {
            return;
        }
    }
    for (;;) {
        if (PRESSED(0x4000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            sel++;
        }
        if (PRESSED(0x1000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            sel--;
        }
        if (PRESSED(1)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            return;
        }
        if (PRESSED(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            if (sel == count) {
                return;
            }
            prev = PAD;
            pad_probe_accessory();
            while (field_800A0318 == 0) {
                if (PRESSED(2)) {
                    break;
                }
                draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
                draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
                draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
                draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
                glyph_draw_aligned_text(field_800AE9C0, 160, 75, 1, field_800B15B0, 0x3DF, 1);
                glyph_draw_aligned_text(field_800AE9D4, 160, 90, 1, field_800B15B0, 0x3DF, 1);
                glyph_draw_aligned_text(field_800AE9E4, 160, 105, 1, field_800B15B0, 0x3DF, 1);
                glyph_draw_aligned_text(field_800AE9F8, 160, 120, 1, field_800B15B0, 0x3DF, 1);
                prev = PAD;
                controller_wait(2);
            }
            pad_probe_accessory();
            save_load_slot(ids[sel]);
        }
        draw_ui_texture(field_800B22DC, 0x3C0, 0, 0, 0);
        draw_ui_texture(field_800B22DC, 0x3C1, 120, 0, 0);
        draw_ui_texture(field_800B22DC, 0x3C2, 220, 0, 0);
        draw_ui_texture(field_800B22DC, 0x3C3, 0, 120, 0);
        draw_ui_texture(field_800B22DC, 0x3C4, 120, 120, 0);
        draw_ui_texture(field_800B22DC, 0x3C5, 220, 120, 0);
        glyph_draw_aligned_text(field_800AECA8, 160, 20, 1, field_800B22B8, 0x320, 1);
        count = save_draw_list(w, x, y, ids);
        width = glyph_draw_aligned_text(field_800AE9B8, 160, 210, 0, field_800B15B0, 0x3DF, 1);
        if (sel > count) {
            sel = 0;
        }
        if (sel < 0) {
            sel = count;
        }
        if (sel == count) {
            menu_draw_highlight(160 - (width + 4) / 2, 208, width + 4, 13);
        } else {
            menu_draw_highlight(x[sel] - 2, y[sel] - 2, w[sel] + 4, 13);
        }
        prev = PAD;
        controller_wait(1);
    }
}

/* Restores run state from save record `slot` of field_800B9BE0: stage_id
   (+0x4), start_lives (+0x8), lives (+0x74), player_experience (+0xC),
   g_live_inventory (+0x10, ten words), field_801114C8 (+0x38), the option
   shorts (+0x58..+0x6C; +0x64 is also passed to wess_set_pan_mode) and
   continues_left (+0x78); then clears run fields and starts dispatch_stage_loader.
   Called by save_load_menu. */
void save_load_slot(int slot)
{
    int i;
    int value;

    stage_id = field_800B9BE0.fields.records[slot].stage;
    start_lives = field_800B9BE0.fields.records[slot].startLives;
    lives = field_800B9BE0.fields.records[slot].lives;
    player_experience = field_800B9BE0.fields.records[slot].experience;
    for (i = 0; i < 10; i++) {
        g_live_inventory[i] = field_800B9BE0.fields.records[slot].inventory[i];
    }
    for (i = 0; i < 8; i++) {
        field_801114C8[i] = field_800B9BE0.fields.records[slot].buttonMap[i];
    }
    difficulty_setting = difficulty = field_800B9BE0.fields.records[slot].difficulty;
    effects_volume = field_800B9BE0.fields.records[slot].effectsVolume;
    music_volume = field_800B9BE0.fields.records[slot].musicVolume;
    field_800A5FAE = value = field_800B9BE0.fields.records[slot].stereo;
    wess_set_pan_mode(value);
    undead_scorpion_flag = field_800B9BE0.fields.records[slot].undeadScorpion;
    start_continues = field_800B9BE0.fields.records[slot].startContinues;
    continues_left = field_800B9BE0.fields.records[slot].continues;
    controller_remove_masked(0, 0);
    wess_stop_all();
    stage_transition_stub_b();
    stage_transition_stub_a();
    stage_setup_count = 0;
    scripted_uppercut_state = 0;
    model_grid_gate = 0;
    gameplay_hold = 0;
    gameplay_started = 0;
    backdrop_hidden = 0;
    g_stage_selector = 0;
    stage_awards = 0;
    field_80291C0C = 1;
    controller_clone_alloc(0x15, dispatch_stage_loader);
    controller_exit_current();
}

/* Creates a menu_cursor_process controller (0x100) and, when field_802C0F94 == 1,
   polls pad_probe_accessory / save_show_status, then (pad_check_card_flag_clear and
   save_read_buffer(&field_800B9BE0) both zero) loads the settings from the
   occupied record with the largest sequence number: difficulty_setting/difficulty,
   start_lives, start_continues, effects_volume, music_volume,
   field_800A5FAE and eight shorts of field_801114C8. Then a two-entry menu:
   entry 0 resets the run state, shows one or two message pages and starts
   new_run_process via controller_clone_alloc + controller_exit_current; entry 1 opens
   options_menu_run. After 900 idle frames it alternates stage_id 8 / 1 through
   field_800A6D32 and starts dispatch_stage_loader with 8009AFF6 at -1, which plays a recorded demo. */
void title_menu_process(void)
{
    Controller *c;
    int sel;
    int prev;
    int timer;
    unsigned int status;
    int i;
    int best;
    int max;

    sel = 0;
    g_current_controller->arg1 = (struct Pickup *)-1;
    c = controller_clone_alloc(0x100, menu_cursor_process);
    if (field_802C0F94 == 1) {
        do {
            status = pad_probe_accessory();
        } while (status >= 2 && save_show_status(status, c) == 0);
        if (pad_check_card_flag_clear() == 0 && save_read_buffer(&field_800B9BE0) == 0) {
            best = -1;
            max = -1;
            for (i = 0; i < 14; i++) {
                if (field_800B9BE0.fields.available[i] == 0 && max < field_800B9BE0.fields.records[i].sequence) {
                    max = field_800B9BE0.fields.records[i].sequence;
                    best = i;
                }
            }
            if (best != -1) {
                difficulty_setting = difficulty = field_800B9BE0.fields.records[best].difficulty;
                start_lives = field_800B9BE0.fields.records[best].startLives;
                start_continues = field_800B9BE0.fields.records[best].startContinues;
                effects_volume = field_800B9BE0.fields.records[best].effectsVolume;
                music_volume = field_800B9BE0.fields.records[best].musicVolume;
                field_800A5FAE = field_800B9BE0.fields.records[best].stereo;
                for (i = 0; i < 8; i++) {
                    field_801114C8[i] = field_800B9BE0.fields.records[best].buttonMap[i];
                }
            }
        }
    }
    field_802C0F94 = 0;
    player_experience = 0;
    field_800A632C[0] = ' ';
    field_800A632C[1] = ' ';
    field_800A632C[2] = ' ';
    field_800A632C[3] = ' ';
    field_800A632C[4] = '0';
    difficulty = difficulty_setting;
    wess_queue_music_level(music_volume * 127 / 100);
    timer = 900;
    prev = -1;
    wess_queue_sfx_level(effects_volume * 127 / 100);
    wess_set_pan_mode(field_800A5FAF);
    audio_settings_sent_stub();
    for (;;) {
        if (PRESSED(0x4000)) {
            if (sel < 1) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                sel++;
            }
        }
        if (PRESSED(0x1000)) {
            if (sel > 0) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                sel--;
            }
        }
        if (PAD != 0) {
            timer = 900;
        }
        draw_ui_texture(field_800B2760, 0x3C6, 0, 0, 0);
        draw_ui_texture(field_800B2760, 0x3C7, 120, 0, 0);
        draw_ui_texture(field_800B2760, 0x3C8, 220, 0, 0);
        draw_ui_texture(field_800B2760, 0x3C9, 0, 120, 0);
        draw_ui_texture(field_800B2760, 0x3CA, 120, 120, 0);
        draw_ui_texture(field_800B2760, 0x3CB, 220, 120, 0);
        glyph_draw_aligned_text(field_800AED1C, 160, 160, 1, field_800B22B8, 0x320, 1);
        glyph_draw_aligned_text(field_800AEA60, 160, 180, 1, field_800B22B8, 0x320, 1);
        if (PRESSED(2) || PRESSED(0x800)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            switch (sel) {
            case 0:
                controller_remove(c);
                stock_default_inventory_loader();
                player_experience = 0;
                stage_setup_count = 0;
                g_stage_selector = 0;
                stage_id = 0;
                prev = PAD;
                pad_probe_accessory();
                if (save_pak_is_usable_or_full() != 0) {
                    for (;;) {
                        if (PRESSED(2) || PRESSED(0x800)) {
                            break;
                        }
                        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
                        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
                        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
                        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
                        glyph_draw_aligned_text(field_800AED24, 160, 75, 1, field_800B15B0, 0x3DF, 1);
                        glyph_draw_aligned_text(field_800AED40, 160, 90, 1, field_800B15B0, 0x3DF, 1);
                        glyph_draw_aligned_text(field_800AED58, 160, 105, 1, field_800B15B0, 0x3DF, 1);
                        glyph_draw_aligned_text(field_800AED6C, 160, 120, 1, field_800B15B0, 0x3DF, 1);
                        glyph_draw_aligned_text(field_800AED84, 160, 135, 1, field_800B15B0, 0x3DF, 1);
                        prev = PAD;
                        controller_wait(2);
                    }
                }
                prev = PAD;
                pad_probe_accessory();
                while (field_800A0318 == 0) {
                    if (PRESSED(2) || PRESSED(0x800)) {
                        pad_probe_accessory();
                        break;
                    }
                    draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
                    draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
                    draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
                    draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
                    glyph_draw_aligned_text(field_800AE9C0, 160, 75, 1, field_800B15B0, 0x3DF, 1);
                    glyph_draw_aligned_text(field_800AE9D4, 160, 90, 1, field_800B15B0, 0x3DF, 1);
                    glyph_draw_aligned_text(field_800AE9E4, 160, 105, 1, field_800B15B0, 0x3DF, 1);
                    glyph_draw_aligned_text(field_800AE9F8, 160, 120, 1, field_800B15B0, 0x3DF, 1);
                    prev = PAD;
                    controller_wait(2);
                }
                controller_clone_alloc(0x15, new_run_process);
                controller_exit_current();
            case 1:
                options_menu_run(c);
                break;
            default:
                return;
            }
        }
        if (timer-- < 0) {
            wess_stop_all();
            stage_transition_stub_b();
            stage_transition_stub_a();
            controller_remove_masked(0, 0);
            controller_remove(c);
            if (field_800A6D32++ & 1) {
                stage_id = 8;
                field_800C11E0 = 8;
            } else {
                stage_id = 1;
                field_800C11E0 = 1;
            }
            input_tape_mode = -1;
            controller_clone_alloc(0x15, dispatch_stage_loader);
            controller_exit_current();
        }
        c->arg0 = sel;
        c->arg1 = (struct Pickup *)6;
        c->args[0] = 1;
        prev = PAD;
        controller_wait(1);
    }
}

/* Two-choice prompt (0x1000/0x4000 edges toggle sel, starting at 1) over a
   seven-line text page; writes sel / 4 / 0 to controller fields
   0x6F4 / 0x6F8 / 0x6FC each frame. Button 2 returns sel. The text
   asks whether to save the game. stage_save_menu_run is the menu between stages. */
int stage_save_menu_ask(Controller *self)
{
    int sel;
    int prev;

    sel = 1;
    prev = -1;
    for (;;) {
        self->arg0 = sel;
        self->arg1 = (struct Pickup *)4;
        self->args[0] = 0;
        if (PRESSED(0x1000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            sel ^= 1;
        }
        if (PRESSED(0x4000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            sel ^= 1;
        }
        if (PRESSED(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            return sel;
        }
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AEED8, 160, 60, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEEE8, 160, 75, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEEF8, 160, 100, 1, field_800B15B0, 0x3DF, 0);
        glyph_draw_aligned_text(field_800AEEFC, 160, 120, 1, field_800B15B0, 0x3DF, 0);
        glyph_draw_aligned_text(field_800AEF00, 160, 180, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEF18, 160, 195, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE9F8, 160, 210, 1, field_800B15B0, 0x3DF, 1);
        prev = PAD;
        controller_wait(1);
    }
}

/* Same list as save_load_menu after a 150-frame message. Button 2 on an
   entry opens a two-choice box (choice 0/1, toggled by 0x4000/0x1000);
   confirming choice 1 sets field_800B9BE0.fields.available[ids[sel]] = 1. The exit row
   returns 2 when any entry was changed, else 3, so the
   caller writes the pending save into a freed slot. */
int save_erase_menu(Controller *self)
{
    short w[16];
    short x[16];
    short y[16];
    short ids[16];
    int sel;
    int prev;
    int count; /* read before its first assignment, as in the ROM */
    int remaining;
    int width;
    int confirm;
    int choice;
    int changed;
    int yes;

    sel = 0;
    confirm = 0;
    choice = 0;
    changed = 0;
    for (remaining = 149; remaining != -1; remaining--) {
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AEF64, 160, 75, -1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEF7C, 160, 90, -1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEF88, 160, 105, -1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEFA0, 160, 120, -1, field_800B15B0, 0x3DF, 1);
        controller_wait(1);
    }
    prev = -1;
    self->arg1 = (struct Pickup *)-1;
    for (;;) {
        if (PRESSED(0x4000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            if (confirm != 0) {
                choice ^= 1;
            } else {
                sel++;
            }
        }
        if (PRESSED(0x1000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            if (confirm != 0) {
                choice ^= 1;
            } else {
                sel--;
            }
        }
        if (sel > count) {
            sel = 0;
        }
        if (sel < 0) {
            sel = count;
        }
        if (PRESSED(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            if (sel == count) {
                return changed ? 2 : 3;
            }
            if (confirm == 0) {
                confirm = 1;
                choice = 0;
            } else {
                confirm = 0;
                if (choice == 1) {
                    changed = 1;
                    field_800B9BE0.fields.available[ids[sel]] = choice;
                }
            }
        }
        draw_ui_texture(field_800B22DC, 0x3C0, 0, 0, 0);
        draw_ui_texture(field_800B22DC, 0x3C1, 120, 0, 0);
        draw_ui_texture(field_800B22DC, 0x3C2, 220, 0, 0);
        draw_ui_texture(field_800B22DC, 0x3C3, 0, 120, 0);
        draw_ui_texture(field_800B22DC, 0x3C4, 120, 120, 0);
        draw_ui_texture(field_800B22DC, 0x3C5, 220, 120, 0);
        glyph_draw_aligned_text(field_800AECA8, 160, 20, 1, field_800B22B8, 0x320, 1);
        count = save_draw_list(w, x, y, ids);
        width = glyph_draw_aligned_text(field_800AE9B8, 160, 210, 0, field_800B15B0, 0x3DF, 1);
        if (sel == count) {
            menu_draw_highlight(160 - (width + 4) / 2, 208, width + 4, 13);
        } else {
            menu_draw_highlight(x[sel] - 2, y[sel] - 2, w[sel] + 4, 13);
        }
        if (confirm) {
            glyph_draw_aligned_text(field_800AEFB0, 160, 80, -1, field_800B15B0, 0x3DF, 1);
            yes = glyph_draw_aligned_text(field_800AEEF8, 160, 95, -1, field_800B15B0, 0x3DF, 1);
            width = glyph_draw_aligned_text(field_800AEEFC, 160, 110, -1, field_800B15B0, 0x3DF, 1);
            if (choice == 0) {
                menu_draw_highlight(160 - (yes + 4) / 2, 93, yes + 4, 13);
            } else {
                menu_draw_highlight(160 - (width + 4) / 2, 108, width + 4, 13);
            }
        }
        prev = PAD;
        controller_wait(1);
    }
}

/* Same two-choice prompt starting at 0 with marker table 5 over a six-line
   page. Button 2 with sel 1 writes -1 to field 0x6F8 and runs note_manager_run
   (the Controller Pak note list); always returns 0. */
int save_prompt_pak_full(Controller *self)
{
    int sel;
    int prev;

    sel = 0;
    prev = -1;
    for (;;) {
        self->arg0 = sel;
        self->arg1 = (struct Pickup *)5;
        self->args[0] = 0;
        if (PRESSED(0x1000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            sel ^= 1;
        }
        if (PRESSED(0x4000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            sel ^= 1;
        }
        if (PRESSED(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            if (sel != 0) {
                self->arg1 = (struct Pickup *)-1;
                note_manager_run();
            }
            return 0;
        }
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AF088, 160, 75, -1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF0A0, 160, 90, -1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEED8, 160, 105, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF0B8, 160, 120, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEEF8, 160, 140, 1, field_800B15B0, 0x3DF, 0);
        glyph_draw_aligned_text(field_800AEEFC, 160, 155, 1, field_800B15B0, 0x3DF, 0);
        prev = PAD;
        controller_wait(1);
    }
}

/* Two-choice prompt (as save_prompt_pak_full, marker table 5, no 0x6FC write) over
   a six-line page. Button 2 returns 0 for choice 0; for choice 1 it returns
   1 unless pad_probe_accessory() == 2, in which case it returns save_prompt_repair(self). */
int save_prompt_new_pak(Controller *self)
{
    int sel;
    int prev;

    sel = 0;
    prev = -1;
    for (;;) {
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AF088, 160, 75, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF124, 160, 90, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF140, 160, 105, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF158, 160, 120, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEEF8, 160, 140, 1, field_800B15B0, 0x3DF, 0);
        glyph_draw_aligned_text(field_800AEEFC, 160, 155, 1, field_800B15B0, 0x3DF, 0);
        self->arg0 = sel;
        self->arg1 = (struct Pickup *)5;
        if (PRESSED(0x1000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            sel ^= 1;
        }
        if (PRESSED(0x4000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            sel ^= 1;
        }
        if (PRESSED(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            if (sel == 0) {
                return 0;
            }
            if (pad_probe_accessory() != 2) {
                return 1;
            }
            return save_prompt_repair(self);
        }
        prev = PAD;
        controller_wait(1);
    }
}

/* Two-choice prompt (0x1000/0x4000 edges toggle sel) over a ten-line text
   page; writes sel and 7 to controller fields 0x6F4/0x6F8. Button 2 on
   choice 0 returns 0 unless pad_probe_accessory() == 2; on choice 1 it returns 0
   when pad_repair_accessory() == 1, or when it is 0 and pad_probe_accessory() != 2.
   Otherwise a 150-frame message is shown and the prompt continues. */
int save_prompt_repair(Controller *self)
{
    int sel;
    int prev;
    int n;
    int status;

    sel = 0;
    prev = -1;
    for (;;) {
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AF16C, 160, 55, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF180, 160, 70, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF19C, 160, 85, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF1B8, 160, 100, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF1D0, 160, 115, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF1E4, 160, 130, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF1F4, 160, 145, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF210, 160, 160, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF220, 130, 185, 1, field_800B15B0, 0x3DF, 0);
        glyph_draw_aligned_text(field_800AF230, 130, 200, 1, field_800B15B0, 0x3DF, 0);
        self->arg0 = sel;
        self->arg1 = (struct Pickup *)7;
        if (PRESSED(0x1000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            sel ^= 1;
        }
        if (PRESSED(0x4000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            sel ^= 1;
        }
        if (PRESSED(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            if (sel == 0) {
                if (pad_probe_accessory() != 2) {
                    return 0;
                }
                for (n = 149; n != -1; n--) {
                    draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
                    draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
                    draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
                    draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
                    glyph_draw_aligned_text(field_800AF238, 160, 75, -1, field_800B15B0, 0x3DF, 1);
                    controller_wait(1);
                }
            } else {
                status = pad_repair_accessory();
                if (status == 1) {
                    return 0;
                }
                if (status == 0 && pad_probe_accessory() != 2) {
                    return 0;
                }
                for (n = 149; n != -1; n--) {
                    draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
                    draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
                    draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
                    draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
                    glyph_draw_aligned_text(field_800AF24C, 160, 75, -1, field_800B15B0, 0x3DF, 1);
                    controller_wait(1);
                }
            }
        }
        prev = PAD;
        controller_wait(1);
    }
}

/* Returns at once when pad_check_card_flag_clear() is nonzero, or when pad_probe_accessory()
   reports 1 (also after save_show_status for statuses >= 2 returning 0).
   Otherwise lists entries through pad_read_note_states(controller_pak,
   field_800A6D34, names, &count) / note_step_selection (cursor step) /
   note_draw_list (layout and draw); row 16 leaves. Button 2 on an entry asks
   for confirmation; choice 1 calls pad_delete_note(controller_pak,
   &field_800A6D34[sel * 32]) and rebuilds the list. The records are the note
   states of osPfsFileState and the title reads GAME NOTES. */
void note_manager_run(void)
{
    NameTable16 names;
    short w[16];
    short x[16];
    short y[16];
    int count;
    Controller *c;
    unsigned int status;
    int confirm;
    int choice;
    int prev;
    int pad;
    int sel;
    int dir;
    int width;
    int yes;

    confirm = 0;
    choice = 0;
    names = *(NameTable16 *)field_800AF298;
    count = 0;
    if (pad_check_card_flag_clear() != 0) {
        return;
    }
    prev = -1;
    g_current_controller->arg1 = (struct Pickup *)-1;
    c = controller_clone_alloc(0x100, menu_cursor_process);
    status = pad_probe_accessory();
    if ((status < 2 || save_show_status(status, c) == 0) && status == 1) {
        return;
    }
    controller_remove(c);
    pad_read_note_states(controller_pak, field_800A6D34, names.e, &count);
    sel = note_step_selection(-1, 1, names.e);
    for (;;) {
        pad = PAD;
        dir = 0;
        if (EDGE(0x4000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            confirm = 0;
            dir = 1;
        }
        if (EDGE(0x1000)) {
            gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
            confirm = 0;
            dir = -1;
        }
        if (confirm) {
            if (EDGE(0x8000)) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                choice ^= 1;
            }
            if (EDGE(0x2000)) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                choice ^= 1;
            }
        }
        sel = note_step_selection(sel, dir, names.e);
        if (EDGE(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            if (sel == 16) {
                return;
            }
            if (!confirm) {
                confirm = 1;
                choice = 0;
            } else {
                confirm = 0;
                if (choice == 1) {
                    pad_delete_note(controller_pak, &field_800A6D34[sel * 32]);
                    pad_read_note_states(controller_pak, field_800A6D34, names.e, &count);
                    sel = note_step_selection(sel - 1, 1, names.e);
                }
            }
        }
        prev = pad;
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AF2D8, 25, 20, 1, field_800B2724, 10, 0);
        glyph_draw_aligned_text(field_800AF2E4, 250, 20, 1, field_800B2724, 10, 0);
        note_draw_list(field_800A6D34, names.e, count, w, x, y);
        width = glyph_draw_aligned_text(field_800AE9B8, 160, 210, 0, field_800B2724, 10, 1);
        if (sel == 16) {
            menu_draw_highlight(160 - (width + 4) / 2, 209, width + 4, 11);
        } else {
            menu_draw_highlight(x[sel] - 2, y[sel] - 1, w[sel] + 3, 11);
        }
        if (confirm) {
            glyph_draw_aligned_text(field_800AF2EC, 25, 200, 1, field_800B2724, 10, 0);
            yes = glyph_draw_aligned_text(field_800AEEF8, 35, 210, 1, field_800B2724, 10, 1);
            width = glyph_draw_aligned_text(field_800AEEFC, 75, 210, 1, field_800B2724, 10, 1) + 4;
            if (choice == 0) {
                menu_draw_highlight(35 - (yes + 4) / 2, 209, yes + 4, 11);
            } else {
                menu_draw_highlight(75 - width / 2, 209, width, 11);
            }
        }
        controller_wait(1);
    }
}

