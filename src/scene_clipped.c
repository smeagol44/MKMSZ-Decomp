#include "scene_geometry.h"
#include "draw_queue.h"
#include "upload_queue.h"

extern DrawNode *field_802C1BB8;
extern int field_802E8234;
extern int field_8009F6F4[];
extern byte field_8009F704[];

/* Pair each depth read with the following corner's X. Order the
 * second alpha store after blue. Clear the search flag and start
 * the depth sum during the final color write. */
#define OUT(i) (node->vertices[i])
#define CORNER(i, v, previous_depth) do {           \
    short x = (v)->x;                               \
    previous_depth;                                 \
    OUT(i).x = x;                                   \
    OUT(i).y = (v)->y;                              \
    OUT(i).z = (v)->z;                              \
    OUT(i).s = f->corners[i].s;                     \
    OUT(i).t = f->corners[i].t;                     \
    OUT(i).r = (*color)[i][0];                      \
    OUT(i).g = (*color)[i][1];                      \
    OUT(i).b = (*color)[i][2];                      \
    if ((i) == 1) __asm__("" ::: "memory");         \
    if ((i) == 3) { found = 0; za += zb; }          \
    OUT(i).a = alpha;                               \
} while (0)

void func_8001ACF4(SceneObject *o, int shift, byte *tiles, u32 payload)
{
    Projected *points = (Projected *)payload;
    SceneFace *f = o->faces;
    int layer = ((byte *)&o->flags)[1] << 5;
    SceneExtra *color = o->extra;
    SceneFace *end = f + o->count;
    int dx1, dy1, dx2, dy2, area, alpha, key, found;
    int za, zb, zc;
    short zd;
    int xmin, xmax, ymin, ymax;
    Projected *a, *b, *c, *d;
    DrawNode *p, *node;
    int id, mode;

    for (; f < end; f++, color++) {
        a = &points[f->corners[0].index];
        b = &points[f->corners[1].index];
        c = &points[f->corners[2].index];
        d = &points[f->corners[3].index];
        node = field_802C1BB8;
        xmin = xmax = d->sx;
        dx1 = b->sx - a->sx;
        if (a->sx < xmin) xmin = a->sx;
        if (a->sx > xmax) xmax = a->sx;
        /* Keep the projection, first corner and palette source live
         * while comparing the partial horizontal bounds. */
        __asm__("" : : "r"(points), "r"(a), "m"(a->x), "m"(a->y), "m"(a->z));
        __asm__("" : : "r"(xmin), "m"(f->corners[1].value));
        node->kind = 0;
        if (b->sx < xmin) xmin = b->sx;
        if (b->sx > xmax) xmax = b->sx;
        dx2 = c->sx - a->sx;
        if (c->sx < xmin) xmin = c->sx;
        if (c->sx > xmax) xmax = c->sx;
        __asm__("" : : "r"(xmin));
        node->tiles = tiles;
        ymin = ymax = d->sy;
        dy1 = b->sy - a->sy;
        if (a->sy < ymin) ymin = a->sy;
        if (a->sy > ymax) ymax = a->sy;
        if (b->sy < ymin) ymin = b->sy;
        if (b->sy > ymax) ymax = b->sy;
        node->combine = 0;
        dy2 = c->sy - a->sy;
        if (c->sy < ymin) ymin = c->sy;
        if (c->sy > ymax) ymax = c->sy;
        /* Preserve wraparound in both products and their difference. */
        area = (u32)dx1 * dy2;
        area -= (u32)dy1 * dx2;
        node->palette = f->corners[1].value;
        if (area < 0) continue;
        if (xmin > 160 || xmax < -160) continue;
        if (ymin > 120 || ymax < -120) continue;
        node->texture = f->corners[0].value;
        if ((*color)[0][3] & 2) {
            if (tiles) {
                /* Tile IDs start at 0x800. The signed slot is at +2. */
                u32 entries = (u32)tiles + 4;
                id = *(short *)(entries + (short)node->texture * 8 - 0x3FFE);
            } else id = node->texture;
            mode = (textures[id].flags & 0x60) >> 5;
            node->mode = field_8009F6F4[mode];
            alpha = field_8009F704[mode];
        } else {
            node->mode = 0xC084000;
            alpha = 255;
        }
        CORNER(0, a, (void)0);
        CORNER(1, b, za = a->z);
        CORNER(2, c, zb = b->z);
        CORNER(3, d, zc = c->z);
        zd = d->z;
        __asm__("" : : "r"(za));
        /* The walker passes one or the stock shift at 8009F718. */
        key = layer + ((za + zc + zd) >> 4 >> shift);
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
