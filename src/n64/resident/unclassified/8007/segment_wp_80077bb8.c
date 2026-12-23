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

void menu_draw_level_bar(int x, int y, int w, int h)
{
    byte color[4][4];
    Prim *p;
    int z;
    int x1, y1;
    z = field_800BF304;
    p = draw_peek_node();
    p->field48 = 1;
    p->field4E = 2;
    p->field4 = 0;
    p->field50 = 0x484340;
    color[0][0] = color[1][0] = color[2][0] = color[3][0] = 0xFF;
    color[0][1] = color[1][1] = color[2][1] = color[3][1] = 0xF0;
    color[0][2] = color[1][2] = color[2][2] = color[3][2] = 0;
    x -= 0xA0;
    y -= 0x78;
    x1 = x + w;
    y1 = y + h;
    VERTEX(0, x, y);
    VERTEX(1, x1, y);
    VERTEX(2, x1, y1);
    VERTEX(3, x, y1);
    draw_submit_by_texture(0);
}
