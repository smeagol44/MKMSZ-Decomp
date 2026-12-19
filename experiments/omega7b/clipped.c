/*
 * Research only. Requires scene_geometry.h from the alternate-face match.
 * python3 tools/workbench.py check global 8001ACF4 8001B1CC \
 *     experiments/omega7b/clipped.c --debug --diff
 *
 * The scene walker passes either 1 or the global 8009F718 shift.
 * Unlike 8001B1CC this path admits a zero cross product and checks
 * the screen bounds. The 16-byte extra is installed by 80002588.
 * Before promotion, check the optional tile lookup, including biased
 * indices, signed loads and the resolved texture table bounds.
 * GCC 2.7.2 -O2 -g needs separate products for the hazard gap.
 * Remaining differences include swapped t5/t8 (projected corner
 * versus color stride), load order and depth sum scheduling.
 */
#include "scene_geometry.h"
#include "draw_queue.h"

typedef struct { short index, s, t; u16 value; } Corner;
typedef struct { Corner corners[4]; u16 uv2, uv3; } Face;
extern DrawNode *field_802C1BB8;
extern int field_802E8234;
#include "upload_queue.h"
extern int field_8009F6F4[];
extern byte field_8009F704[];
typedef byte Extra[4][4];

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
    OUT(i).r = (*color)[i][0];                 \
    OUT(i).g = (*color)[i][1];                 \
    OUT(i).b = (*color)[i][2];                 \
    if ((i) == 3) found = 0;             \
    OUT(i).a = alpha;                    \
} while (0)

void func_8001ACF4(SceneObject *o, int shift, byte *tiles, u32 payload)
{
    Projected *points = (Projected *)payload;
    Extra *color = *(Extra **)((byte *)o + 8);
    int layer = ((byte *)&o->flags)[1] << 5;
    Face *f = o->faces;
    Face *end = f + o->count;
    int dx1, dy1, dx2, dy2, area, alpha, key, found;
    int za, zb, zc;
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
        /* Keep both values live across the kind store. */
        __asm__("" : : "r"(a));
        __asm__("" : : "r"(xmin));
        node->kind = 0;
        if (b->sx < xmin) xmin = b->sx;
        if (b->sx > xmax) xmax = b->sx;
        dx2 = c->sx - a->sx;
        if (c->sx < xmin) xmin = c->sx;
        if (c->sx > xmax) xmax = c->sx;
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
        area = (u32)dx1 * dy2;
        area -= (u32)dy1 * dx2;
        node->palette = f->corners[1].value;
        if (area < 0) continue;
        if (xmin > 160 || xmax < -160) continue;
        if (ymin > 120 || ymax < -120) continue;
        node->texture = f->corners[0].value;
        if ((*color)[0][3] & 2) {
            if (tiles) {
                u32 entries = (u32)tiles + 4;
                id = *(short *)(entries + (short)node->texture * 8 - 0x3FFE);
            }
            else id = node->texture;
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
        key = layer + ((za + zb + zc + d->z) >> 4 >> shift);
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
