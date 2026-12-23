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
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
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

void screen_flash_process(void)
{
    byte color[4][4];
    Prim *p;
    int z;
    int i;
    int r, g, b, step;

    step = 0x20;
    b = g = r = 0x80;
    for (i = 0; i < 7; i++) {
        z = field_800BF304;
        p = draw_peek_node();
        p->field48 = 1;
        p->field4E = 2;
        p->field4 = 0;
        p->field50 = 0xC084000;
        color[0][0] = color[1][0] = color[2][0] = color[3][0] = r;
        color[0][1] = color[1][1] = color[2][1] = color[3][1] = g;
        color[0][2] = color[1][2] = color[2][2] = color[3][2] = b;
        VERTEX(0, -0xA0, -0x78);
        VERTEX(1, 0xA0, -0x78);
        VERTEX(2, 0xA0, 0x78);
        VERTEX(3, -0xA0, 0x78);
        draw_submit_by_texture(0);
        controller_wait(1);
        r -= step;
        g -= step;
        b -= step;
    }
    controller_exit_current();
}
