#include "action_calls.h"

/* Task 8B W4: resident code between 80072000 and 8007C620 (neutral unit name;
   the subsystem is not established). */

extern unsigned int lives;
extern int g_live_inventory[];
extern int inventory_item_count(void);
extern void presentation_setup(int x, int y, int arg);
extern void func_8001D474(int, int, int, byte *);
extern void func_80073CEC(byte *, int, int, int, int);
extern void func_80073DE0(int, int, int, int, int);
extern void func_80073E74(byte *, int, int, int, byte *);
extern void func_800741EC(void);
extern void func_800742B8(int, int);
extern void func_80074800(u16, int, int);
extern void func_800749E8(int, int, int);
extern void func_80074D90(void);
extern byte field_800B15B0[], field_800B1D80[], field_800B1DC4[], field_800B1E20[];
extern byte field_800AE914[], field_800AE918[], field_800AE91C[], field_800AE920[];
extern byte field_800AE928[], field_800AE92C[], field_800AE938[];
extern byte *field_800A60F0[];
extern int field_800A61AC[];
extern short field_800BF30A, field_800EEC22;
typedef struct { unsigned short width; byte pad[14]; } Glyph;
extern unsigned short width_space, width_comma, width_dash, width_dot, width_apostrophe, width_question;
extern Glyph glyphs[];
typedef struct { short x, y, z, pad; short s, t; byte r, g, b, a; } Vertex;
typedef struct {
    void *next;
    int field4;
    Vertex v[4];
    short field48, field4A, field4C, field4E;
    int field50;
} Prim;
extern Prim *draw_peek_node(void);
extern void draw_submit_by_texture(int);
extern int func_80074FBC(int);
extern int field_800C1248, field_802C1BA4, field_800BF304;
extern int field_800A5FB0[];
extern byte field_800B1B28[];

#define VERTEX(n, vx, vy)          \
    p->v[n].x = vx;                \
    p->v[n].y = vy;                \
    p->v[n].z = z;                 \
    p->v[n].s = 0;                 \
    p->v[n].t = 0;                 \
    p->v[n].r = color[n][0];       \
    p->v[n].g = color[n][1];       \
    p->v[n].b = color[n][2];       \
    p->v[n].a = 0xC0

/* Draws a fixed layout of tiles through func_80073CEC/func_80073DE0 with
   func_80073E74 text-like calls. Shows min(lives, 9) through func_8001D474;
   arg0 indexes g_live_inventory when at least one item is held; arg2 selects
   between two field_800AE9xx records and gates the func_800742B8 calls. */
void func_800728B0(int arg0, int arg1, int arg2)
{
    int shown;
    int item;

    presentation_setup(0x14, 0x15, 1);
    shown = lives;
    if (shown >= 10) {
        shown = 9;
    }
    func_8001D474(shown, 1, 0x35C, field_800B15B0);
    func_80073DE0(0x90, 0x15, 0x13, 0xE, 0x13);
    func_80073DE0(0x90, 0x16, 0x14, 0x2E, 0x1C);
    func_80074800(g_player_controller->field656, 0x30, 0x20);
    func_800749E8(g_player_controller->field654, 0x2F, 0x16);
    func_80073DE0(0x90, 0x12, 9, 0x2D, 0x13);
    func_80073DE0(0x90, 0x13, 0xA, 0x39, 0x13);
    func_80073DE0(0x90, 0x13, 0xA, 0x43, 0x13);
    func_80073DE0(0x90, 0x13, 0xA, 0x4D, 0x13);
    func_80073DE0(0x90, 0x13, 0xA, 0x57, 0x13);
    func_80073DE0(0x90, 0x13, 0xA, 0x61, 0x13);
    func_80073DE0(0x90, 0x13, 0xA, 0x6B, 0x13);
    func_80073DE0(0x90, 0x13, 0xA, 0x75, 0x13);
    func_80073DE0(0x90, 0x13, 0xA, 0x7F, 0x13);
    func_80073DE0(0x90, 0x14, 0xB, 0x89, 0x13);
    func_80073CEC(field_800B1D80, 0x3B6, 0xD, 0xE3, 0);
    func_80073CEC(field_800B1D80, 0x3B6, 0x2D, 0xE3, 0);
    func_80073CEC(field_800B1D80, 0x3B6, 0x4D, 0xE3, 0);
    func_80073CEC(field_800B1D80, 0x3B8, 0xD, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B7, 0xD, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B7, 0x2D, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B7, 0x4D, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B8, 0x6D, 0xA0, 0);
    func_80073E74(field_800AE914, 0x14, 0xA9, 2, field_800B1E20);
    func_80073E74(field_800AE918, 0x14, 0xBE, 2, field_800B1E20);
    func_80073E74(field_800AE91C, 0x14, 0xD3, 2, field_800B1E20);
    func_80073E74(field_800AE920, 0x22, 0xA9, 2, field_800B1E20);
    func_80073E74(field_800AE928, 0x22, 0xBE, 2, field_800B1E20);
    if (arg2 == 0) {
        func_80073E74(field_800AE92C, 0x22, 0xD3, 2, field_800B1E20);
    } else {
        func_80073E74(field_800AE938, 0x22, 0xD3, 2, field_800B1E20);
    }
    func_80073CEC(field_800B1D80, 0x3C2, 0xE, 0xA2, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0xE, 0xC2, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0x2E, 0xA2, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0x2E, 0xC2, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0x4E, 0xA2, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0x4E, 0xC2, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x35, 0xA5, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x136, 0xA5, 0);
    func_80074D90();
    func_80073CEC(field_800B1D80, 0x3B6, 0x75, 0xE3, 0);
    func_80073CEC(field_800B1D80, 0x3B6, 0x95, 0xE3, 0);
    func_80073CEC(field_800B1D80, 0x3B6, 0xB5, 0xE3, 0);
    func_80073CEC(field_800B1D80, 0x3B6, 0xD5, 0xE3, 0);
    func_80073CEC(field_800B1D80, 0x3B6, 0xF5, 0xE3, 0);
    func_80073CEC(field_800B1D80, 0x3B6, 0x115, 0xE3, 0);
    func_80073CEC(field_800B1D80, 0x3B8, 0x75, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B7, 0x75, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B7, 0x95, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B7, 0xB5, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B7, 0xD5, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B7, 0xF5, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B7, 0x115, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3B8, 0x135, 0xA0, 0);
    func_80073CEC(field_800B1D80, 0x3C7, 0x76 - field_800EEC22, 0xB8, 0);
    func_80073CEC(field_800B1D80, 0x3C7, 0x96 - field_800EEC22, 0xB8, 0);
    func_80073CEC(field_800B1D80, 0x3C7, 0xB6 - field_800EEC22, 0xB8, 0);
    func_80073CEC(field_800B1D80, 0x3C7, 0xD6 - field_800EEC22, 0xB8, 0);
    func_80073CEC(field_800B1D80, 0x3C7, 0xF6 - field_800EEC22, 0xB8, 0);
    func_80073CEC(field_800B1D80, 0x3C7, 0x116 - field_800EEC22, 0xB8, 0);
    func_80073CEC(field_800B1D80, 0x3C7, 0x136 - field_800EEC22, 0xB8, 0);
    func_80073CEC(field_800B1D80, 0x3C7, 0x156 - field_800EEC22, 0xB8, 0);
    func_80073CEC(field_800B1D80, 0x3C7, 0x176 - field_800EEC22, 0xB8, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0x76, 0xA2, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0x96, 0xA2, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0xB6, 0xA2, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0xD6, 0xA2, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0xF6, 0xA2, 0);
    func_80073CEC(field_800B1D80, 0x3C2, 0x116, 0xA2, 0);
    if (inventory_item_count() > 0) {
        func_800741EC();
    }
    func_80073CEC(field_800B1D80, 0x3BA, 0xC, 0x26, 1);
    func_80073CEC(field_800B1D80, 0x3BA, 0x30, 0x26, 0);
    func_80073CEC(field_800B1D80, 0x3BC, 0x54, 0x56, 0);
    if ((field_800BF30A == 0) && (inventory_item_count() > 0)) {
        item = g_live_inventory[arg0];
        func_80073CEC(field_800A60F0[item], field_800A61AC[item], 0x6D, 0x49, 0);
    }
    func_80073CEC(field_800B1D80, 0x3BB, 0x6B, 0x48, 0);
    func_80073CEC(field_800B1D80, 0x3BB, 0x7F, 0x48, 1);
    if (arg2 == 0) {
        if (field_800BF30A == 0) {
            if (inventory_item_count() > 0) {
                func_800742B8(arg0, 0);
            }
        } else {
            field_800BF30A--;
        }
    } else {
        func_800742B8(arg1, 1);
    }
    func_80073CEC(field_800B1DC4, 0x3BD, 0xA8, 0x12, 0);
    func_80073CEC(field_800B1DC4, 0x3BD, 0xE8, 0x12, 0);
    func_80073CEC(field_800B1DC4, 0x3BD, 0xA8, 0x52, 0);
    func_80073CEC(field_800B1DC4, 0x3BD, 0xE8, 0x52, 0);
    func_80073CEC(field_800B1DC4, 0x3C0, 0x9E, 6, 2);
    func_80073CEC(field_800B1DC4, 0x3BF, 0x9E, 0x12, 0);
    func_80073CEC(field_800B1DC4, 0x3BE, 0x9E, 0x32, 0);
    func_80073CEC(field_800B1DC4, 0x3BF, 0x9E, 0x52, 0);
    func_80073CEC(field_800B1DC4, 0x3BF, 0x9E, 0x72, 0);
    func_80073CEC(field_800B1DC4, 0x3C0, 0x9E, 0x92, 0);
    func_80073CEC(field_800B1DC4, 0x410, 0xA8, 6, 0);
    func_80073CEC(field_800B1DC4, 0x40F, 0xC8, 6, 0);
    func_80073CEC(field_800B1DC4, 0x40F, 0xE8, 6, 0);
    func_80073CEC(field_800B1DC4, 0x410, 0x108, 6, 0);
    func_80073CEC(field_800B1DC4, 0x3C0, 0x128, 6, 3);
    func_80073CEC(field_800B1DC4, 0x3BE, 0x128, 0x12, 1);
    func_80073CEC(field_800B1DC4, 0x3BF, 0x128, 0x32, 1);
    func_80073CEC(field_800B1DC4, 0x3BE, 0x128, 0x52, 1);
    func_80073CEC(field_800B1DC4, 0x3BF, 0x128, 0x72, 1);
    func_80073CEC(field_800B1DC4, 0x3C0, 0x128, 0x92, 1);
    func_80073CEC(field_800B1DC4, 0x40F, 0xA8, 0x92, 2);
    func_80073CEC(field_800B1DC4, 0x40F, 0xC8, 0x92, 2);
    func_80073CEC(field_800B1DC4, 0x410, 0xE8, 0x92, 2);
    func_80073CEC(field_800B1DC4, 0x410, 0x108, 0x92, 2);
    func_80073CEC(field_800B1D80, 0x3C1, 0, 0, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0, 0x40, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0, 0x80, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0, 0xC0, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x40, 0, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x40, 0x40, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x40, 0x80, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x40, 0xC0, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x80, 0, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x80, 0x40, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x80, 0x80, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x80, 0xC0, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0xC0, 0, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0xC0, 0x40, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0xC0, 0x80, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0xC0, 0xC0, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x100, 0, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x100, 0x40, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x100, 0x80, 0);
    func_80073CEC(field_800B1D80, 0x3C1, 0x100, 0xC0, 0);
}

/* Draws a NUL-terminated string with func_80073CEC(sheet, glyph, x, y, 0),
   advancing x by the glyph width's high byte (signed) plus spacing. Space
   advances by width_space >> 8 only; ',' '-' '.' are drawn 6/3/6 lower;
   '\'' and '?' have their own glyphs; '0' is glyph 0x3F5, '1'..'9' are
   c + 0x3BB and other characters c + 0x391 (widths from glyphs[]). The
   same character map as text_width (src/text.c) except for the digits. */
void func_80073E74(byte *text, int x, int y, int spacing, byte *sheet)
{
    int space = width_space >> 8;
    int c;
    int i;

    while ((c = *(signed char *)text++)) {
        if (c == ' ') {
            x += space;
        } else if (c == ',') {
            y += 6;
            func_80073CEC(sheet, 0x3F6, x, y, 0);
            y -= 6;
            x += (signed char)(width_comma >> 8) + spacing;
        } else if (c == '-') {
            /* The do/while (0) (a macro body, perhaps) is required: GCC 2.7.2
               weights references inside it as loop references, which gives
               sheet s4 and text s5 as in the ROM. */
            do {
                y += 3;
                func_80073CEC(sheet, 0x401, x, y, 0);
            } while (0);
            y -= 3;
            x += (signed char)(width_dash >> 8) + spacing;
        } else if (c == '.') {
            y += 6;
            func_80073CEC(sheet, 0x3F7, x, y, 0);
            y -= 6;
            x += (signed char)(width_dot >> 8) + spacing;
        } else if (c == 39) {
            func_80073CEC(sheet, 0x403, x, y, 0);
            x += (signed char)(width_apostrophe >> 8) + spacing;
        } else if (c == '?') {
            func_80073CEC(sheet, 0x3F8, x, y, 0);
            x += (signed char)(width_question >> 8) + spacing;
        } else if (c == '0') {
            func_80073CEC(sheet, 0x3F5, x, y, 0);
            x += (signed char)(glyphs[0x3F5].width >> 8) + spacing;
        } else {
            if (c >= '0' && c <= '9') {
                i = c + 0x3BB;
            } else {
                i = c + 0x391;
            }
            func_80073CEC(sheet, i, x, y, 0);
            x += (signed char)(glyphs[i].width >> 8) + spacing;
        }
    }
}

/* Sets field_800C1248 = min(func_80074FBC(arg0), 9). When field_802C1BA4 is
   nonzero, queues a four-vertex primitive (draw_peek_node / draw_submit_by_texture(0),
   as in scroll_panels.c) from (x - 160, y - 120) to (x - 160 + w, y - 114),
   w = min(field_802C1BA4 - field_800EEC22, 190), black on the first two
   vertices and (0x5A, 0xAA, 0x82) on the others, alpha 0xC0: a bar
   (hypothesis). Then draws field_800C1248 sprites field_800A5FB0[i] from
   field_800B1B28 at x = 32 * i - (field_800EEC22 - 120), y = 196. */
void func_800750F0(int arg0, int x, int y)
{
    byte color[4][4];
    Prim *p;
    int z;
    int w;
    int x0, y0, x1, y1;
    int i;
    int offset;

    field_800C1248 = func_80074FBC(arg0);
    if (field_800C1248 >= 10) {
        field_800C1248 = 9;
    }
    if (field_802C1BA4 != 0) {
        z = field_800BF304;
        p = draw_peek_node();
        p->field48 = 1;
        p->field4E = 2;
        p->field4 = 0;
        p->field50 = 0x404240;
        color[2][0] = color[3][0] = 0x5A;
        color[2][1] = color[3][1] = 0xAA;
        color[0][0] = color[0][1] = color[0][2] = color[1][0] = color[1][1] = color[1][2] = 0;
        color[2][2] = color[3][2] = 0x82;
        x0 = x - 0xA0;
        y0 = y - 0x78;
        w = field_802C1BA4 - field_800EEC22;
        if (w >= 0xBF) {
            w = 0xBE;
        }
        x1 = x0 + w;
        y1 = y - 0x72;
        VERTEX(0, x0, y0);
        VERTEX(1, x1, y0);
        VERTEX(2, x1, y1);
        VERTEX(3, x0, y1);
        draw_submit_by_texture(0);
    }
    for (i = 0; i < field_800C1248; i++) {
        offset = field_800EEC22 - 0x78;
        func_80073CEC(field_800B1B28, field_800A5FB0[i], (i << 5) - offset, 0xC4, 0);
    }
}
