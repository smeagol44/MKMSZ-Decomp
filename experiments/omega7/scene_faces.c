/* Unmatched 8001B1CC compiler experiment. */
#include "draw_queue.h"

typedef struct { short index, s, t; u16 value; } Corner;
typedef struct { Corner corners[4]; u32 word; } Face;
typedef struct {
    int count;
    Face *faces;
    byte pad8[0x31], field39;
    byte pad3A[0xE];
} SceneObject;
typedef struct { short x, y, z, sx, sy; } Projected;
extern DrawNode *field_802C1BB8;
extern int field_802E8234;
extern u16 field_8009F71C;

#define OUT(i) (node->vertices[i])
#define CORNER(i, v) do {    \
    OUT(i).x = v->x;          \
    OUT(i).y = v->y;          \
    OUT(i).z = v->z;          \
    OUT(i).s = f->corners[i].s; \
    OUT(i).t = f->corners[i].t; \
    OUT(i).r = color[0];      \
    OUT(i).g = color[1];      \
    OUT(i).b = color[2];      \
    OUT(i).a = alpha; \
} while(0)

void func_8001B1CC(SceneObject *o, int shift, byte *tiles, u32 payload)
{
    Projected *points = (Projected *)payload;
    int layer = o->field39 << 5;
    byte color[16];
    int dx1, dy1, dx2, dy2, area, alpha, i, count, key, found;
    Face *f;
    Projected *a, *b, *c, *d;
    DrawNode *p, *node;

    color[2] = color[1] = color[0] = 255;
    f = o->faces;
    count = o->count;
    for (i = 0; i < count; i++, f++) {
        node = field_802C1BB8;
        a = &points[f->corners[0].index];
        b = &points[f->corners[1].index];
        c = &points[f->corners[2].index];
        d = &points[f->corners[3].index];
        dx2 = c->sx - a->sx;
        node->kind = 0;
        dx1 = b->sx - a->sx;
        node->tiles = tiles;
        dy1 = b->sy - a->sy;
        node->combine = 0;
        dy2 = c->sy - a->sy;
        node->palette = f->corners[1].value;
        area = (int)((u32)dx1 * dy2 - (u32)dy1 * dx2);
        if (area <= 0) continue;
        node->texture = f->corners[0].value;
        node->mode = 0x404240;
        alpha = *(short *)&field_8009F71C;
        CORNER(0, a);
        CORNER(1, b);
        CORNER(2, c);
        CORNER(3, d);
        /* Unverified shift domain. No promotion before writer audit. */
        key = layer + ((a->z + b->z + c->z + d->z) >> 4 >> shift);
        found = 0;
        if (field_802E8234 < 999) {
            key &= 0x3FF;
            p = &field_802D0E40[key];
            while (p->next) {
                if (p->next->texture == ((volatile DrawNode *)field_802C1BB8)->texture) {
                    found = 1;
                    break;
                }
                p = p->next;
            }
            if (!found) p = &field_802D0E40[key];
            field_802C1BB8->next = p->next;
            p->next = field_802C1BB8;
            field_802C1BB8++;
            field_802E8234++;
        }
    }
}
