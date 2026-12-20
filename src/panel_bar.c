#include "actors.h"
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
extern int field_800BF304;
extern byte *field_80291C10;

#define VERTEX(n, vx, vy)          \
    p->v[n].x = vx;                \
    p->v[n].y = vy;                \
    p->v[n].z = z;                 \
    p->v[n].s = 0;                 \
    p->v[n].t = 0;                 \
    p->v[n].r = color[n][0];       \
    p->v[n].g = color[n][1];       \
    p->v[n].b = color[n][2];       \
    p->v[n].a = 0x80

void func_800749E8(int value, int x, int y)
{
    byte color[4][4];
    Prim *p;
    int z, width, ratio, h;
    int x0, y0, y1;
    byte *base = field_80291C10;
    byte red, cyan;

    h = *(short *)(base + *(int *)(base + *(int *)(base + *(int *)(base + 0xFA8))) + 4);
    /* Keep these expressions on one line for the original multiply scheduling. */
    ratio = ((value << 8) / 166) * 10; width = (int)((u32)h * ratio) >> 8;
    if (width == 0)
        return;
    z = field_800BF304;
    p = draw_peek_node();
    p->field48 = 1;
    p->field4 = 0;
    p->field50 = 0x404240;
    p->field4E = 2;
    color[0][0] = color[0][1] = color[0][2] =
        color[1][0] = color[1][1] = color[1][2] = 0;
    red = (int)(((u32)(166 - value) << 8) * 255) / 166 >> 8;
    cyan = (int)(((u32)value << 8) * 200) / 166 >> 8;
    color[2][0] = color[3][0] = red;
    color[2][1] = color[3][1] = color[2][2] = color[3][2] = cyan;
    x0 = x - 160;
    y0 = y - 125;
    y1 = y - 119;
    VERTEX(0, x0, y0);
    VERTEX(1, x0 + width, y0);
    VERTEX(2, x0 + width, y1);
    VERTEX(3, x0, y1);
    draw_submit_by_texture(0);

    p = draw_peek_node();
    p->field48 = 1;
    p->field4 = 0;
    p->field50 = 0x404240;
    p->field4E = 2;
    color[0][0] = color[1][0] = red;
    color[0][1] = color[1][1] = color[0][2] = color[1][2] = cyan;
    color[2][0] = color[2][1] = color[2][2] =
        color[3][0] = color[3][1] = color[3][2] = 0;
    y0 = y - 120;
    y1 = y - 114;
    VERTEX(0, x0, y0);
    VERTEX(1, x0 + width, y0);
    VERTEX(2, x0 + width, y1);
    VERTEX(3, x0, y1);
    draw_submit_by_texture(0);
}
