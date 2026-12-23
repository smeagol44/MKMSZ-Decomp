/* Contact between one actor and one scene floor.
 *
 * The caller tries every enabled floor in order and stops at the first
 * nonzero result. A floor marked 0x300 carries the actor (+E8 holds its
 * index), 0x800 has ends the player can grab (+E8 holds the complement).
 * See docs/campaigns/sigma/sigma4.md. */
#include "action_calls.h"
#include "floor_contact.h"
#include "matrix_ops.h"
extern void sfx_play_panned(int slot, int arg, int value);
extern int sqrt_unsigned_via_float(unsigned int);
extern int stage_id;
extern int field_802C1884, stage_lower_bound, field_80111E20;
extern void func_80025E48(void);

typedef struct { int x, y, z, w; } Vec4;

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define FLOOR_LEFT(f) ((f)->x + (f)->points[0].dx)
#define FLOOR_RIGHT(f) ((f)->x + (f)->points[(f)->point_count - 1].dx)

int actor_resolve_floor_contact(ContactFloor *f, Actor *a, Controller *c,
                                int index)
{
    Vec4 delta, dir, pos, top;
    /* Stock leaves these words untouched. */
    int unused[24];
    int margin, depth, dist, d, dz, i, y, left, right, v, far;
    u32 e;

    if ((int)a->phase < 0 || (c->field6B0 != 0 && stage_id != 0)) {
        c->floor_y = 0x7D0000;
        a->fieldE8 = 0;
        return 1;
    }
    margin = 0;
    if ((f->flags & 0xFF) == 0x77)
        margin = f->step;
    pos.x = a->x >> 8;
    pos.y = a->y >> 8;
    depth = margin;
    pos.z = a->z >> 8;
    if (margin < 0)
        depth = -margin;
    top.x = pos.x;
    top.y = pos.y - a->fieldD8 * 2;
    top.z = pos.z;
    e = a->fieldE8;
    if (e == 0) {
        if ((f->flags & 0x300) == 0x300 && (int)a->phase > 0) {
            dist = sqrt_unsigned_via_float((pos.x - f->x) * (pos.x - f->x) + (pos.z - f->z) * (pos.z - f->z));
            if (dist < 0x60) {
                delta.x = f->x - pos.x;
                delta.y = 0;
                delta.z = f->z - pos.z;
                vector_normalize_q12_word(&delta.x, &dir.x);
                dist >>= 1;
                a->x = (pos.x + ((dir.x * dist) >> 12)) << 8;
                a->z = (pos.z + ((dir.z * dist) >> 12)) << 8;
            }
        }
        if ((f->flags & 0x300) == 0x200 && (int)a->phase > 0) {
            dist = sqrt_unsigned_via_float((pos.x - f->x) * (pos.x - f->x) + (pos.z - f->z) * (pos.z - f->z));
            if (dist < 200) {
                int dz2 = pos.z - f->z;

                dist = sqrt_unsigned_via_float(dz2 * dz2);
                dist >>= 2;
                delta.x = 0;
                delta.y = 0;
                delta.z = f->z - pos.z;
                vector_normalize_q12_word(&delta.x, &dir.x);
                a->y = (pos.y + ((dir.y * dist) >> 12)) << 8;
                a->z = (pos.z + ((dir.z * dist) >> 12)) << 8;
            }
        }
        if ((f->flags & 0x300) == 0x100 && (int)a->phase > 0) {
            d = pos.x - f->x;
            dist = sqrt_unsigned_via_float(d * d);
            if (dist < 0x100) {
                int dz2 = pos.z - f->z;

                dist = sqrt_unsigned_via_float(dz2 * dz2) >> 2;
                delta.x = 0;
                delta.y = 0;
                delta.z = f->z - pos.z;
                vector_normalize_q12_word(&delta.x, &dir.x);
                a->z = (pos.z + ((dir.z * dist) >> 12)) << 8;
            }
        }
        dz = pos.z - f->z;
        if (dz < 0)
            dz = f->z - pos.z;
        if (dz > 0x80)
            return 0;
        if ((f->flags & 0x800) && c->action == 0x308) {
            if (pos.x < FLOOR_LEFT(f) - 0x20)
                return 0;
        } else if ((f->flags & 0x800) && !(a->render & 0x10)) {
            if (pos.x < FLOOR_LEFT(f) - 0x20)
                return 0;
        } else if (pos.x < FLOOR_LEFT(f))
            return 0;
        if ((f->flags & 0x800) && c->action == 0x308) {
            if (FLOOR_RIGHT(f) + 0x20 < pos.x)
                return 0;
        } else if ((f->flags & 0x800) && (a->render & 0x10)) {
            if (FLOOR_RIGHT(f) + 0x20 < pos.x)
                return 0;
        } else if (FLOOR_RIGHT(f) < pos.x)
            return 0;
        e = a->fieldE8;
        if (e == 0)
            goto search;
    }
    if ((int)e > 0) {
        if (e != index)
            return 0;
    } else if (~e != index)
        return 0;
search:
    /* With no point to the right, i ends at the count and stock reads the
     * entry there: at the exact right end, in the grab margin, and for a
     * carried or hanging actor. Every stock floor holds zero there, so y is
     * the floor's own height. */
    for (i = 0; i < f->point_count; i++) {
        if (pos.x < f->x + f->points[i].dx)
            break;
    }
    y = f->y + f->points[i].dy;
    if (a->fieldE8 == 0) {
        if (!(f->flags & 0x8000) && y < pos.y && y < (a->field3C >> 8) && y < top.y
            && y < (a->field3C >> 8) - a->fieldD8 * 2)
            return 0;
        if (y < field_802C1884)
            field_802C1884 = y;
    }
    if ((int)a->fieldE8 < 0) {
        c->floor_y = (y + a->fieldD8 * 2) << 8;
        if (ABS(pos.x - FLOOR_LEFT(f)) < ABS(pos.x - FLOOR_RIGHT(f)))
            a->field38 = a->x = FLOOR_LEFT(f) << 8;
        else
            a->field38 = a->x = FLOOR_RIGHT(f) << 8;
        a->fieldDC = 0;
        a->field40 = a->z = f->z << 8;
        a->field3C = a->y = (y + a->fieldD8 * 2) << 8;
        a->fieldE8 = ~index;
        a->step = 0;
        a->phase = 0;
        a->fieldB0 = 0;
        a->fieldAE = 0;
        a->fieldAC = 0x1000;
        return 1;
    }
    if (a->step == 0 && c->field6B2 == 0) {
        if (pos.x < FLOOR_LEFT(f))
            return 0;
        if (FLOOR_RIGHT(f) < pos.x)
            return 0;
        /* delta may be unwritten here, so stock can copy a stale stack
         * word. No later instruction reads the copy. It is kept only to
         * match the N64 code: a native version should drop it. */
        dir.x = delta.x;
        dir.y = 0;
        dir.z = 0;
        v = y;
        far = depth + 16 < ABS(y - pos.y);
        if (far && a->fieldE8 == 0)
            return 0;
        if (c->field6B2 != 0) {
            c->floor_y = v << 8;
            c->field6B2 = 0;
            return 0;
        }
        if (c->field6B0 != 0 && c->field644->field668 >= c->field644->field66C) {
            c->floor_y = v << 8;
            c->field644->field69C = 0x100;
        }
        c->floor_y = v << 8;
        a->fieldDC = 0;
        if (a->fieldE8 != 0 && a == player_actor) {
            a->x = f->x << 8;
            a->y = f->y << 8;
            a->z = f->z << 8;
        } else {
            a->field40 = a->z = f->z << 8;
            a->field3C = a->y = v << 8;
        }
        a->step = 0;
        a->phase = 0;
        if ((f->flags & 0x300) == 0x300 && a != player_actor)
            a->fieldE8 = index;
        a->fieldB0 = 0;
        a->fieldAE = 0;
        a->fieldAC = 0x1000;
        c->field6D2 = index;
        if ((f->flags & 0x4000) && c == g_player_controller) {
            stage_lower_bound = f->lower_bound << 8;
            if (f->field98 == 0)
                field_80111E20 = f->lower_bound << 8;
        }
        return 1;
    }
    delta.y = (a->y - a->field3C) >> 8;
    y = f->y + f->points[i].dy;
    if (delta.y > 0) {
        if ((a->field3C >> 8) <= y - margin && y <= (a->y >> 8)) {
            if (pos.x < FLOOR_LEFT(f))
                return 0;
            if (FLOOR_RIGHT(f) < pos.x)
                return 0;
            a->fieldDC = 0;
            a->field40 = a->z = f->z << 8;
            a->y = a->field3C = y << 8;
            a->step = 0;
            a->phase = 0;
            if (c->field6B0 != 0 && c->field644->field668 >= c->field644->field66C) {
                c->floor_y = y << 8;
                c->field644->field69C = 0x100;
            }
            c->floor_y = y << 8;
            c->field6B2 = 0;
            a->fieldB0 = 0;
            a->fieldAE = 0;
            a->fieldAC = 0x1000;
            if ((f->flags & 0x300) == 0x300) {
                a->fieldE8 = index;
                a->x = f->x << 8;
                a->y = f->y << 8;
                a->z = f->z << 8;
            }
            return 1;
        }
        left = FLOOR_LEFT(f);
        if (pos.x >= left) {
            right = FLOOR_RIGHT(f);
            if (right >= pos.x && y >= (a->field3C >> 8) - a->fieldD8 * 2
                && (a->y >> 8) - a->fieldD8 * 2 >= y && (f->flags & 0x800))
                a->x = ((int)a->field14 > 0 ? left - 1 : right + 1) << 8;
        }
    }
    if (a != player_actor)
        return 0;
    if (delta.y > 0) {
        Controller *saved;

        if (c->action == 0x50A)
            return 0;
        if ((a->field3C >> 8) - a->fieldD8 * 2 > y - margin)
            return 0;
        if ((a->y >> 8) - a->fieldD8 * 2 < y)
            return 0;
        if (f->flags & 0x800) {
            if (ABS(pos.x - FLOOR_LEFT(f)) < ABS(pos.x - FLOOR_RIGHT(f))) {
                a->field38 = a->x = FLOOR_LEFT(f) << 8;
                a->render &= ~0x10;
            } else {
                a->field38 = a->x = FLOOR_RIGHT(f) << 8;
                a->render |= 0x10;
            }
            a->fieldDC = 0;
            saved = g_current_controller;
            a->field40 = a->z = f->z << 8;
            a->y = a->field3C = (y + a->fieldD8 * 2) << 8;
            a->step = 0;
            a->phase = 0;
            c->field6B2 = 0;
            g_current_controller = c;
            c->floor_y = (y + a->fieldD8 * 2) << 8;
            a->fieldAC = 0x1000;
            a->fieldB0 = 0;
            a->fieldAE = 0;
            a->fieldE8 = ~index;
            sfx_play_panned(0x13, 0, sfx_pan_from_view());
            g_current_controller = saved;
            install_action(c, func_80025E48);
            return 1;
        }
        return 0;
    }
    return 0;
}
