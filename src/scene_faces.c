#include "scene_geometry.h"
#include "draw_queue.h"

typedef struct { short index, s, t; u16 value; } Corner;
typedef struct { Corner corners[4]; u16 uv2, uv3; } Face;
extern DrawNode *field_802C1BB8;
extern int field_802E8234;
extern u16 field_8009F71C;

/* GCC schedules the preceding corner's depth load with the next X.
 * The last color write overlaps the search flag clear. */
#define OUT(i) (node->vertices[i])
#define CORNER(i, v, previous_depth) do { \
    short x = (v)->x;                    \
    previous_depth;                      \
    OUT(i).x = x;                        \
    OUT(i).y = (v)->y;                   \
    OUT(i).z = (v)->z;                   \
    OUT(i).s = f->corners[i].s;          \
    OUT(i).t = f->corners[i].t;          \
    OUT(i).r = color[0];                 \
    OUT(i).g = color[1];                 \
    OUT(i).b = color[2];                 \
    if ((i) == 3) found = 0;             \
    OUT(i).a = alpha;                    \
} while (0)

void func_8001B1CC(SceneObject *o, int shift, byte *tiles, u32 payload)
{
    Projected *points = (Projected *)payload;
    int layer = ((byte *)&o->flags)[1] << 5;
    byte color[16]; /* Stack window. Only the first three bytes are used. */
    int dx1, dy1, dx2, dy2, area, alpha, i, count, key, found;
    Face *f;
    int za, zb, zc, zd;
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
        dx1 = b->sx - a->sx;
        node->kind = 0;
        dx2 = c->sx - a->sx;
        node->tiles = tiles;
        dy1 = b->sy - a->sy;
        node->combine = 0;
        dy2 = c->sy - a->sy;
        node->palette = f->corners[1].value;
        /* The cross product retains only the low word. */
        area = (int)((u32)dx1 * dy2 - (u32)dy1 * dx2);
        if (area <= 0) continue;
        node->texture = f->corners[0].value;
        node->mode = 0x404240;
        alpha = *(short *)&field_8009F71C;
        CORNER(0, a, (void)0);
        CORNER(1, b, za = a->z);
        CORNER(2, c, zb = b->z);
        CORNER(3, d, zc = c->z);
        zd = d->z;
        /* The sole caller loads 8009F718, set to 2 or 4. */
        key = layer + ((za + zb + zc + zd) >> 4 >> shift);
        /* The free node is already filled, even at the queue limit. */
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
