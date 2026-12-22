#include "actors.h"
typedef struct { short x, y, z, pad; short s, t; byte r, g, b, a; } Vertex;
typedef struct {
    void *next;
    int field4;
    Vertex v[4];
    short field48, field4A, field4C, field4E;
    int field50;
} Prim;

extern int D_8009A904;
extern int field_8009FBF0;
extern int field_800BF304;
extern short field_800C255A;
extern u16 field_802ECE18;
extern void draw_submit_by_texture(int key);
extern Prim *draw_peek_node(void);
extern int stage_id;
extern int field_8009F6C0;

#define VERTEX(n, vx, vy)                   \
    p->v[n].x = (vx);                       \
    p->v[n].y = (vy);                       \
    p->v[n].z = field_800BF304;             \
    p->v[n].s = 0;                          \
    p->v[n].t = 0;                          \
    p->v[n].r = color[n][0];                \
    p->v[n].g = color[n][1];                \
    p->v[n].b = color[n][2];                \
    p->v[n].a = 0xFF

void draw_stage_gradient(void)
{
    byte color[4][4];
    Prim *p;
    int top;
    int bottom, offset;

    /* Retain the early stage checks before the final stage-1 test. */
    if (field_8009FBF0 > 0 && ((stage_id == 5) | (stage_id == 2)))
        return;
    if (field_800C255A || field_8009F6C0)
        return;
    if (((field_802ECE18 != 2) & (field_802ECE18 != 25)) &&
        (field_802ECE18 < 26 || field_802ECE18 > 27) && field_802ECE18 != 7)
        return;
    if (stage_id == 1) {
        p = draw_peek_node();
        p->field48 = 1;
        p->field50 = 0x0C084000;
        top = -120;
        p->field4E = 2;
        color[0][0] = color[0][1] = color[0][2] =
            color[1][0] = color[1][1] = color[1][2] = 0;
        color[2][0] = color[3][0] = 0x10;
        color[2][1] = color[3][1] = 0x16;
        color[2][2] = color[3][2] = 0x1C;
        offset = (u32)D_8009A904 - 136;
        VERTEX(0, -160, top);
        VERTEX(1, 160, top);
        bottom = top - (u32)offset;
        VERTEX(2, 160, bottom);
        VERTEX(3, -160, bottom);
        draw_submit_by_texture(0x3FF);

        p = draw_peek_node();
        p->field48 = 1;
        p->field50 = 0x0C084000;
        p->field4E = 2;
        color[0][0] = color[1][0] = 0x3D;
        color[0][1] = color[1][1] = 0x48;
        color[0][2] = color[1][2] = 0x54;
        color[2][0] = color[3][0] = 0x30;
        color[2][1] = color[3][1] = 0x39;
        color[2][2] = color[3][2] = 0x43;
        top = 101U - D_8009A904;
        VERTEX(0, -160, top);
        VERTEX(1, 160, top);
        VERTEX(2, 160, 120);
        VERTEX(3, -160, 120);
        draw_submit_by_texture(0x3FF);
    }
}
