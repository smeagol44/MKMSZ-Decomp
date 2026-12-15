#include "action_calls.h"
/* Scrolling picture panels. Each panel process copies one 0x50-byte layout
 * record, uploads two or three images of a book entry into textures, then
 * redraws the entry's text lines, scrolls the images and masks four screen
 * rectangles with black quads every second frame. A new press of button
 * bit 2 or the frame count ends it. Field roles are observations. */

typedef struct { short flags, field2, width, height, draw_w, draw_h, storage, busy; } Texture;
typedef struct { int x, y, w, h; } Rect;
typedef struct { short x, y, z, pad; short s, t; byte r, g, b, a; } Vertex;
/* 0x58-byte draw node returned by func_8002018C and linked by func_8001EBB8. */
typedef struct {
    void *next;
    int field4;
    Vertex v[4];
    short field48, field4A, field4C, field4E;
    int field50;
} Prim;
typedef struct { int field0, field4, field8, fieldC, field10, field14; } Line;
typedef struct { int image, field4, field8, fieldC, field10, count, field18; Line *lines; } Page;
typedef struct { byte pad[8]; Page *pages; } Book;
typedef struct { int base, field4, palette; } Entry;
/* Words 0, 10 and 11 are offsets into the entry's data; 6/7, 14/15 and
 * 16/17 are image widths and heights; 19 (and 18) divide the scroll count. */
typedef struct { int w[20]; } Layout;

extern Texture textures[];
extern Layout field_800AD23C[];
extern Rect field_8009F67C[];
/* Read twice per frame; the reloads and the extra zero extension of the
 * second read show a volatile access. */
extern volatile u16 field_800BF2EE;
extern int field_800BF304;
extern byte *field_80112014, *field_800EEB8C;
extern int texture_acquire(short, short);
extern int palette_acquire(byte *, short, short);
extern void texture_release(int), palette_release(short);
extern byte *func_8000322C(int);
extern void func_8001D6EC(int, byte *, int, int, int), func_8001D7F0(int);
extern void func_8001CA88(int, int, int, int, int, int, int);
extern void func_80020384(int, int, int, int, int, int, int);
extern Prim *func_8002018C(void);
extern void func_8001EBB8(int);

#define DRAW_LINES()                                                                          \
    for (i = 0; i < book->pages[index].count; i++)                                            \
        func_8001CA88(book->pages[index].lines[i].field14, book->pages[index].lines[i].field0, \
                      book->pages[index].lines[i].field4, 0,                                  \
                      book->pages[index].lines[i].field10, book->pages[index].lines[i].fieldC, \
                      book->pages[index].lines[i].field8)

#define VERTEX(n, vx, vy)                                                                     \
    p->v[n].x = vx;                                                                           \
    p->v[n].y = vy;                                                                           \
    p->v[n].z = z;                                                                            \
    p->v[n].s = 0;                                                                            \
    p->v[n].t = 0;                                                                            \
    p->v[n].r = color[n][0];                                                                  \
    p->v[n].g = color[n][1];                                                                  \
    p->v[n].b = color[n][2];                                                                  \
    p->v[n].a = 0xFF

/* Four black quads over the rectangles at 8009F67C, screen-centred. */
#define DRAW_MASKS()                                                                          \
    for (j = 0; j < 4; j++) {                                                                 \
        z = field_800BF304;                                                                   \
        p = func_8002018C();                                                                  \
        p->field48 = 1;                                                                       \
        p->field4 = 0;                                                                        \
        p->field50 = 0x0C084000;                                                              \
        p->field4E = 2;                                                                       \
        color[0][1] = color[1][1] = color[2][1] = color[3][1] = 0;                            \
        color[0][2] = color[1][2] = color[2][2] = color[3][2] = 0;                            \
        color[0][0] = color[1][0] = color[2][0] = color[3][0] = 0;                            \
        x0 = field_8009F67C[j].x - 0xA0;                                                      \
        y0 = field_8009F67C[j].y - 0x78;                                                      \
        x1 = x0 + field_8009F67C[j].w;                                                        \
        y1 = y0 + field_8009F67C[j].h;                                                        \
        VERTEX(0, x0, y0);                                                                    \
        VERTEX(1, x1, y0);                                                                    \
        VERTEX(2, x1, y1);                                                                    \
        VERTEX(3, x0, y1);                                                                    \
        func_8001EBB8(0);                                                                     \
    }

/* Layout 0: two images scrolled vertically for 300 frames, and a third image
 * with its own palette scrolled at the rate in word 18. */
void func_80020410(Book *book, Entry *entries, int index)
{
    byte color[4][4];
    Layout info;
    int tex3, tex1, tex2, palette, prev, limit, scroll, count, i, j, z, top, bottom, third, width, height;
    Prim *p;
    int x0, y0, x1, y1;
    prev = -1;
    scroll = 0;
    info = field_800AD23C[0];
    limit = info.w[17];
    tex1 = texture_acquire(info.w[16], info.w[17]);
    textures[tex1].draw_w = info.w[16];
    func_8001D6EC(1, func_8000322C(entries[index].base + book->pages[index].image), tex1,
                  info.w[16], info.w[17]);
    func_8001D7F0(1);
    limit += info.w[7];
    field_800EEB8C = field_80112014;
    tex2 = texture_acquire(info.w[6], info.w[7]);
    textures[tex2].draw_w = info.w[6];
    func_8001D6EC(1, func_8000322C(entries[index].base + info.w[0]), tex2, info.w[6], info.w[7]);
    func_8001D7F0(1);
    field_800EEB8C = field_80112014;
    width = info.w[14];
    height = info.w[15];
    tex3 = texture_acquire(info.w[14], info.w[15]);
    textures[tex3].draw_w = width;
    palette = palette_acquire((byte *)(entries[index].base + info.w[11] + 4), 0x100, 0);
    func_8001D6EC(1, func_8000322C(entries[index].base + info.w[10]), tex3, width, height);
    func_8001D7F0(1);
    field_800EEB8C = field_80112014;
    for (count = 0x12B; count != -1; count--) {
        if ((field_800BF2EE & 2) && !(prev & 2)) break;
        prev = field_800BF2EE;
        DRAW_LINES();
        top = scroll / info.w[19];
        bottom = info.w[3] - top;
        third = info.w[13] - scroll / info.w[18];
        func_80020384(tex1, entries[index].palette - 0x80, 0x44, -top + 0x19, 5, -1, 0x0C084000);
        func_80020384(tex2, entries[index].palette - 0x80, 0x44, bottom + 0x19, 5, -1, 0x0C084000);
        func_80020384(tex3, palette - 0x80, 0x44, third + 0x19, 2, -1, 0x0C084000);
        DRAW_MASKS();
        scroll += scroll < (limit - 0x78) * info.w[19];
        controller_wait(2);
    }
    texture_release(tex1);
    texture_release(tex2);
    texture_release(tex3);
    controller_wait(3);
}

/* Layout 1: two images scrolled horizontally for 270 frames while a third
 * image with its own palette moves right and down every second frame. */
void func_80020A14(Book *book, Entry *entries, int index)
{
    byte color[4][4];
    /* Palette bias 0x80 held in a u16 local: only this form makes the first
     * and third calls rebuild the constant as the ROM does (permuter find). */
    u16 bias;
    Layout info;
    int tex3, tex1, tex2, palette, prev, limit, scroll, count, i, j, z, top, bottom, width, height;
    int x, y;
    Prim *p;
    int x0, y0, x1, y1;
    prev = -1;
    scroll = 0;
    info = field_800AD23C[1];
    x = 0x5E;
    limit = info.w[16];
    tex1 = texture_acquire(info.w[16], info.w[17]);
    textures[tex1].draw_w = info.w[16];
    func_8001D6EC(1, func_8000322C(entries[index].base + book->pages[index].image), tex1,
                  info.w[16], info.w[17]);
    func_8001D7F0(1);
    limit += info.w[6];
    field_800EEB8C = field_80112014;
    tex2 = texture_acquire(info.w[6], info.w[7]);
    textures[tex2].draw_w = info.w[6];
    func_8001D6EC(1, func_8000322C(entries[index].base + info.w[0]), tex2, info.w[6], info.w[7]);
    func_8001D7F0(1);
    field_800EEB8C = field_80112014;
    width = info.w[14];
    height = info.w[15];
    tex3 = texture_acquire(info.w[14], info.w[15]);
    bias = 0x80;
    textures[tex3].draw_w = width;
    y = 0x14;
    palette = palette_acquire((byte *)(entries[index].base + info.w[11] + 4), 0x100, 0);
    func_8001D6EC(1, func_8000322C(entries[index].base + info.w[10]), tex3, width, height);
    func_8001D7F0(1);
    field_800EEB8C = field_80112014;
    for (count = 0x10D; count != -1; count--) {
        if ((field_800BF2EE & 2) && !(prev & 2)) break;
        prev = field_800BF2EE;
        DRAW_LINES();
        top = scroll / info.w[19];
        bottom = info.w[2] - top;
        func_80020384(tex1, entries[index].palette - bias, -top + 0x44, 0x19, 5, -1, 0x0C084000);
        func_80020384(tex2, entries[index].palette - 0x80, bottom + 0x44, 0x19, 5, -1, 0x0C084000);
        func_80020384(tex3, palette - bias, x, y + 0x19, 2, -1, 0x0C084000);
        DRAW_MASKS();
        if (scroll < (limit - 0xB7) * info.w[19]) {
            scroll++;
            if (!(count & 1)) {
                x += 2;
                y++;
            }
        } else if (!(count & 1)) {
            x += 4;
            y++;
        }
        controller_wait(2);
    }
    texture_release(tex1);
    texture_release(tex2);
    texture_release(tex3);
    controller_wait(3);
}

/* Layouts 2-4: two images scrolled horizontally for 240 frames. */
#define HSCROLL_PANEL(name, layout)                                                           \
    void name(Book *book, Entry *entries, int index)                                          \
    {                                                                                         \
        byte color[4][4];                                                                     \
        Layout info;                                                                          \
        int tex1, prev, limit, scroll, tex2, count, i, j, z, top, bottom;                     \
        Prim *p;                                                                              \
        int x0, y0, x1, y1;                                                                   \
        prev = -1;                                                                            \
        scroll = 0;                                                                           \
        info = field_800AD23C[layout];                                                        \
        limit = info.w[16];                                                                   \
        tex1 = texture_acquire(info.w[16], info.w[17]);                                       \
        textures[tex1].draw_w = info.w[16];                                                   \
        func_8001D6EC(1, func_8000322C(entries[index].base + book->pages[index].image), tex1,  \
                      info.w[16], info.w[17]);                                                \
        func_8001D7F0(1);                                                                     \
        limit += info.w[6];                                                                   \
        field_800EEB8C = field_80112014;                                                      \
        tex2 = texture_acquire(info.w[6], info.w[7]);                                         \
        textures[tex2].draw_w = info.w[6];                                                    \
        func_8001D6EC(1, func_8000322C(entries[index].base + info.w[0]), tex2, info.w[6],     \
                      info.w[7]);                                                             \
        func_8001D7F0(1);                                                                     \
        field_800EEB8C = field_80112014;                                                      \
        for (count = 0xEF; count != -1; count--) {                                            \
            if ((field_800BF2EE & 2) && !(prev & 2)) break;                                   \
            prev = field_800BF2EE;                                                            \
            DRAW_LINES();                                                                     \
            top = scroll / info.w[19];                                                        \
            bottom = info.w[2] - top;                                                         \
            func_80020384(tex1, entries[index].palette - 0x80, -top + 0x44, 0x19, 5, -1,      \
                          0x0C084000);                                                        \
            func_80020384(tex2, entries[index].palette - 0x80, bottom + 0x44, 0x19, 5, -1,    \
                          0x0C084000);                                                        \
            DRAW_MASKS();                                                                     \
            scroll += scroll < (limit - 0xB7) * info.w[19];                                   \
            controller_wait(2);                                                               \
        }                                                                                     \
        texture_release(tex1);                                                                \
        texture_release(tex2);                                                                \
        controller_wait(3);                                                                   \
    }

HSCROLL_PANEL(func_80021014, 2)

/* Fixed-size variant: two images at fixed entry offsets, the second with
 * its own palette, scrolled down by 0x50 lines for 600 frames. */
void func_80021520(Book *book, Entry *entries, int index)
{
    byte color[4][4];
    int tex1, palette, prev;
    int tex2, scroll, count, i, j, z, x2;
    Prim *p;
    int x0, y0, x1, y1;
    prev = -1;
    x2 = 0x43; /* kept as a variable: the ROM rebuilds 0x87 as 0x43 + 0x44 */
    tex1 = texture_acquire(0x6C, 0xB6);
    textures[tex1].draw_w = 0x6C;
    func_8001D6EC(1, func_8000322C(entries[index].base + 0x60370), tex1, 0x6C, 0xB6);
    func_8001D7F0(1);
    scroll = 0x50;
    field_800EEB8C = field_80112014;
    palette = palette_acquire((byte *)(entries[index].base + 0x64F38), 0x100, 0);
    tex2 = texture_acquire(0x74, 0xC8);
    textures[tex2].draw_w = 0x74;
    func_8001D6EC(1, func_8000322C(entries[index].base + 0x6124C), tex2, 0x74, 0xC8);
    func_8001D7F0(1);
    for (count = 0x257; count != -1; count--) {
        if ((field_800BF2EE & 2) && !(prev & 2)) break;
        prev = field_800BF2EE;
        DRAW_LINES();
        func_80020384(tex1, entries[index].palette - 0x80, 0x44, -(scroll / 2) + 0x19, 5, -1, 0x0C084000);
        func_80020384(tex2, palette - 0x80, x2 + 0x44, -scroll + 0x19, 2, -1, 0x0C084000);
        DRAW_MASKS();
        scroll -= scroll > 0;
        controller_wait(2);
    }
    texture_release(tex1);
    texture_release(tex2);
    palette_release(palette);
}


HSCROLL_PANEL(func_800219A8, 3)
HSCROLL_PANEL(func_80021EB4, 4)

/* Layout 5: like layouts 2-4 but the two images start scrolled to the end
 * and scroll back to the start. */
void func_800223C0(Book *book, Entry *entries, int index)
{
    byte color[4][4];
    Layout info;
    /* count is set before the uploads and the wait length is a variable:
     * both shift register priorities to the ROM's s7/fp choice. */
    int tex1, prev, limit, scroll, tex2, count, i, j, z, top, bottom, wait;
    Prim *p;
    int x0, y0, x1, y1;
    prev = -1;
    info = field_800AD23C[5];
    count = 0xEF;
    limit = info.w[16];
    tex1 = texture_acquire(info.w[16], info.w[17]);
    textures[tex1].draw_w = info.w[16];
    func_8001D6EC(1, func_8000322C(entries[index].base + book->pages[index].image), tex1,
                  info.w[16], info.w[17]);
    func_8001D7F0(1);
    limit += info.w[6];
    field_800EEB8C = field_80112014;
    tex2 = texture_acquire(info.w[6], info.w[7]);
    textures[tex2].draw_w = info.w[6];
    func_8001D6EC(1, func_8000322C(entries[index].base + info.w[0]), tex2, info.w[6], info.w[7]);
    wait = 2;
    func_8001D7F0(1);
    field_800EEB8C = field_80112014;
    scroll = (limit - 0xB7) * info.w[19];
    for (; count != -1; count--) {
        if ((field_800BF2EE & 2) && !(prev & 2)) break;
        prev = field_800BF2EE;
        DRAW_LINES();
        top = scroll / info.w[19];
        bottom = info.w[2] - top;
        func_80020384(tex1, entries[index].palette - 0x80, -top + 0x44, 0x19, 5, -1, 0x0C084000);
        func_80020384(tex2, entries[index].palette - 0x80, bottom + 0x44, 0x19, 5, -1, 0x0C084000);
        DRAW_MASKS();
        scroll -= 0 < scroll;
        controller_wait(wait);
    }
    texture_release(tex1);
    texture_release(tex2);
    controller_wait(3);
}

/* Fixed three-image variant: entry offsets 3ACE8, 3C430 and 3CE40, the third
 * with its own palette. The scroll starts at 0x170 except for index 1 and
 * counts up to 0x170 for 600 frames. x2, x3 and y3 are kept as variables:
 * the ROM rebuilds 0x100, 0x189 and 8 in registers before adding to them. */
void func_80022C58(Book *book, Entry *entries, int index)
{
    byte color[4][4];
    int tex1, tex2, palette, count, prev, tex3, scroll, i, j, z, half, x2, x3, y3;
    Prim *p;
    int x0, y0, x1, y1;
    prev = -1;
    tex1 = texture_acquire(0x100, 0x78);
    func_8001D6EC(1, func_8000322C(entries[index].base + 0x3ACE8), tex1, 0x100, 0x78);
    func_8001D7F0(1);
    field_800EEB8C = field_80112014;
    tex2 = texture_acquire(0x70, 0x78);
    textures[tex2].draw_w = 0x70;
    func_8001D6EC(1, func_8000322C(entries[index].base + 0x3C430), tex2, 0x70, 0x78);
    func_8001D7F0(1);
    field_800EEB8C = field_80112014;
    palette = palette_acquire((byte *)(entries[index].base + 0x46AF0), 0x100, 0);
    tex3 = texture_acquire(0x84, 0x70);
    textures[tex3].draw_w = 0x84;
    func_8001D6EC(1, func_8000322C(entries[index].base + 0x3CE40), tex3, 0x84, 0x70);
    func_8001D7F0(1);
    scroll = index == 1 ? 0 : 0x170;
    x2 = 0x100;
    x3 = 0x189;
    y3 = 8;
    for (count = 0x257; count != -1; count--) {
        if ((field_800BF2EE & 2) && !(prev & 2)) break;
        prev = field_800BF2EE;
        DRAW_LINES();
        half = scroll / 2;
        func_80020384(tex1, entries[index].palette - 0x80, -half + 0x44, 0x19, 5, -1, 0x0C084000);
        func_80020384(tex2, entries[index].palette - 0x80, x2 - half + 0x44, 0x19, 5, -1, 0x0C084000);
        func_80020384(tex3, palette - 0x80, x3 - scroll + 0x44, y3 + 0x19, 2, -1, 0x0C084000);
        DRAW_MASKS();
        scroll += scroll < 0x170;
        controller_wait(2);
    }
    texture_release(tex1);
    texture_release(tex2);
    texture_release(tex3);
    palette_release(palette);
}
