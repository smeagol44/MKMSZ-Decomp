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

void func_80074698(int idx)
{
    byte color[4][4];
    Prim *p;
    int z;
    int x0, x1;

    z = field_800BF304;
    p = draw_peek_node();
    p->field48 = 1;
    p->field4 = 0;
    p->field4E = 2;
    p->field50 = 0x404240;
    color[0][0] = color[0][1] = color[1][0] = color[1][1] = color[2][0] = color[2][1] = color[3][0] = color[3][1] = 0;
    color[0][2] = color[1][2] = color[2][2] = color[3][2] = 0x80;
    x0 = (idx << 5) - 0x2A;
    x1 = (idx << 5) - 0xA;
    VERTEX(0, x0, 0x47);
    VERTEX(1, x1, 0x47);
    VERTEX(2, x1, 0x6B);
    VERTEX(3, x0, 0x6B);
    draw_submit_by_texture(0);
}
