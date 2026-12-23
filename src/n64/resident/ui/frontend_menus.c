/* Boot screens, menu marks and control settings. */
#include "draw_brightness.h"
#include "action_calls.h"
#include "restart.h"
#include "actors.h"

extern void frontend_show_first_logo(void);
extern void frontend_show_second_logo(void);
extern short effects_volume;
extern short music_volume;
extern short player_buttons;
extern signed char field_800A5FAF;
extern int frame_loop_enabled;
extern void reset_frontend_state(void);
extern void wess_queue_music_level(signed char);
extern void wess_queue_sfx_level(signed char);
extern void wess_set_pan_mode(signed char);
extern void frontend_show_no_controller(void);
extern void wess_stop_all(void);
extern void audio_load_all_events(void);
extern void note_manager_run(void);
extern void title_menu_process(void);
extern void glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern byte field_800AED98[];
extern byte field_800AEDB4[];
extern byte field_800AEDC0[];
extern byte field_800AEDD8[];
extern byte field_800AEDF0[];
extern byte field_800AEE08[];
extern byte field_800AEE24[];
extern byte field_800AEE3C[];
extern byte field_800AEE54[];
extern byte field_800AEE68[];
extern byte field_800AEE80[];
extern byte field_800AEE98[];
extern byte field_800AEEA8[];
extern byte field_800B2724[];
/* Repeated calls retain the per-line addresses and individual Y positions. */
#define LINE(text, y) glyph_draw_aligned_text(text, 160, y, 1, field_800B2724, 10, 1)
extern void draw_ui_texture(byte *, int, int, int, int);
extern byte field_800B2BD4[];
extern byte field_800B29D0[];
extern int pad_query_first_port_ok(void);
extern void controller_wait(int ticks);
extern byte field_800B15B0[];
extern byte field_800B20B4[];
extern byte field_800AF25C[];
extern byte field_800AF274[];
extern byte field_800AF28C[];
typedef struct { short x, y, z, pad; short s, t; byte r, g, b, a; } Vertex;
typedef struct {
    void *next;
    int tiles;
    Vertex v[4];
    short kind, texture, palette, combine;
    int mode;
} Prim;
extern Prim *draw_peek_node(void);
extern void draw_prepend_node(int);
extern int view_focal_length;
#define VERTEX(n, vx, vy)          \
    p->v[n].x = vx;                \
    p->v[n].y = vy;                \
    p->v[n].z = z;                 \
    p->v[n].s = 0;                 \
    p->v[n].t = 0;                 \
    p->v[n].r = color[n][0];       \
    p->v[n].g = color[n][1];       \
    p->v[n].b = color[n][2];       \
    p->v[n].a = 0x60
typedef struct {
    short v[8];
} ShortRow8;
extern ShortRow8 field_800AEBEC;
extern ShortRow8 field_800AEBFC;
extern short field_801114C8[8];

int password_step_letter(char *s, int i, int d)
{
    int c = s[i] + d;

    if (c < 'B')
        return 'Z';
    if (c > 'Z')
        return 'B';
    switch (c) {
    case 'E':
    case 'I':
    case 'O':
    case 'U':
        s[i] += d;
        break;
    }
    return s[i] + d;
}

void button_map_to_rows(short *out)
{
    ShortRow8 a = field_800AEBEC;
    ShortRow8 b = field_800AEBFC;
    int i;
    int j;

    for (i = 0; i < 8; i++) {
        out[i] = 8;
        for (j = 0; j < 8; j++) {
            if ((unsigned short)field_801114C8[a.v[i]] & b.v[j]) {
                out[i] = j;
                break;
            }
        }
    }
}

void button_map_store_row(short *keys, int sel)
{
    ShortRow8 a = field_800AEBEC;
    ShortRow8 b = field_800AEBFC;

    field_801114C8[a.v[sel]] = b.v[keys[sel]];
}

void menu_draw_highlight(int x, int y, int w, int h)
{
    byte color[4][4];
    Prim *p;
    int z;
    int x1, y1;
    z = view_focal_length;
    p = draw_peek_node();
    p->kind = 1;
    p->combine = 2;
    p->tiles = 0;
    p->mode = 0x404240;
    color[0][0] = color[1][0] = color[2][0] = color[3][0] = 0x80;
    color[0][1] = color[1][1] = color[2][1] = color[3][1] = 0x80;
    color[0][2] = color[1][2] = color[2][2] = color[3][2] = 0xFF;
    x -= 0xA0;
    y -= 0x78;
    x1 = x + w;
    y1 = y + h;
    VERTEX(0, x, y);
    VERTEX(1, x1, y);
    VERTEX(2, x1, y1);
    VERTEX(3, x, y1);
    draw_prepend_node(0);
}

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

void frontend_show_no_controller(void)
{
    if (pad_query_first_port_ok() == 0) {
        for (;;) {
            draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
            draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
            draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
            draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
            glyph_draw_aligned_text(field_800AF25C, 160, 75, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AF274, 160, 90, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AF28C, 160, 105, 1, field_800B15B0, 0x3DF, 1);
            controller_wait(1);
        }
    }
    controller_wait(3);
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
