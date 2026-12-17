#include "actors.h"
typedef struct { short x, y, z, pad; short s, t; byte r, g, b, a; } Vertex;
typedef struct {
    void *next;
    int field4;
    Vertex v[4];
    short field48, field4A, field4C, field4E;
    int field50;
} Prim;
typedef struct { unsigned short width; short pad2[2]; short height; byte pad8[8]; } Glyph;
extern Prim *func_8002018C(void);
extern void func_8001EAE4(int);
extern Glyph glyphs[];
extern int field_800ED930, field_802ECD98, field_802C0FEC;

#define VERTEX(n, vx, vy, vs, vt)  \
    p->v[n].x = vx;                \
    p->v[n].y = vy;                \
    p->v[n].z = 0;                 \
    p->v[n].s = vs;                \
    p->v[n].t = vt;                \
    p->v[n].r = color[0][0];       \
    p->v[n].g = color[0][1];       \
    p->v[n].b = color[0][2];       \
    p->v[n].a = 0xFF

void func_8001D520(int index, int layer)
{
    int glyph = index;
    byte color[4][4];
    Prim *p;
    int i, w, h;

    for (i = 0; i < 4; i++) {
        color[i][0] = 0xFF;
        color[i][1] = 0xFF;
        color[i][2] = 0xFF;
    }
    w = glyphs[glyph].width >> 8;
    h = glyphs[glyph].height;
    p = func_8002018C();
    p->field48 = 2;
    p->field4 = 0;
    p->field4A = glyph;
    p->field4C = layer - 0x80;
    p->field50 = 0x0C087008;
    p->field4E = 1;
    VERTEX(0, field_800ED930, field_802ECD98, 0, 0);
    VERTEX(1, field_800ED930 + w, field_802ECD98 + h, w, h);
    VERTEX(2, 0, 0, 0, 0);
    VERTEX(3, 0, 0, 1, 1);
    func_8001EAE4(0);
    field_800ED930 += w + field_802C0FEC;
}
