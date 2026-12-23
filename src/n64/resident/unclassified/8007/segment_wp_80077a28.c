#include "actors.h"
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
