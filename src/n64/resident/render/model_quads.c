#include "scene_model.h"
#include "draw_queue.h"
#include "upload_queue.h"

typedef struct {
    union { struct { short x, y; } v; u32 word; } pair;
    short z, pad;
} Position;
typedef struct { float x, y, z, pad; } Vector;
enum { COEFF_UNIT = 1, COEFF_ZERO = 2 };

extern int blend_modes[];
extern byte blend_alphas[];
extern int field_80111DBC;
extern float field_802C1A08;

/* Keep packed XY and RGBA intact through their word stores. The low
 * UV byte is S, the high byte T. Only alpha overrides the input color. */
static inline void model_vertex(DrawQuad *quad, int i, u32 rgba_in,
                                u32 input_xy, short input_z, u16 uv, int alpha)
{
    register u32 rgba __asm__("$8") = rgba_in;
    register u32 word __asm__("$6") = input_xy;
    register short tz __asm__("$4") = input_z;
    register u32 packed __asm__("$3") = uv;
    register unsigned lo __asm__("$2") = packed & 255;
    register int tex_s __asm__("$7") = lo << 5;
    register int tex_t __asm__("$5") = (packed >> 8) << 5;
    /* A pointer to the word keeps the last XY store ahead of alpha. */
    quad->packed[i].rgba = rgba;
    { u32 *xy = &quad->packed[i].xy; *xy = word; }
    quad->fields[i].z = tz;
    quad->fields[i].s = tex_s;
    quad->fields[i].t = tex_t;
    quad->fields[i].a = alpha;
}

/* Truncate to a word before taking the signed low half. A direct
 * float-to-short conversion would be undefined beyond signed range.
 * The short result keeps GCC's halfword temporary at the first nine stores. */
static inline short narrow_position(float value)
{
    return (int)value;
}

/* Keep this operation inline but distinct. GCC otherwise hoists a
 * matrix base register and changes the schedule of all four corners. */
static inline void model_position(RawCorner *v, Position *p)
{
    register float x __asm__("$f8");
    float out_y, y, z;
    x = v->x;
    y = v->y;
    z = v->z;
    p->pair.v.x = narrow_position(installed_rotation[0][0] * x + installed_rotation[0][1] * y
                                  + installed_rotation[0][2] * z + installed_translation_x);
    out_y = installed_rotation[1][0] * x;
    /* After its final use as input X, f8 holds output Z. */
    x = installed_rotation[2][0] * x;
    out_y += installed_rotation[1][1] * y;
    x += installed_rotation[2][1] * y;
    out_y += installed_rotation[1][2] * z;
    x += installed_rotation[2][2] * z;
    out_y += installed_translation_y;
    x += installed_translation_z;
    p->pair.v.y = narrow_position(out_y);
    if (x > 1.0f) p->z = narrow_position(x);
    else p->z = 1;
}

/* Positive projected area passes. Input depths already have the near clamp. */
static inline int model_reject_winding(Vector *a, Vector *b, Vector *c)
{
    register float x1 __asm__("$f8");
    float scale, y1, x2, y2, x3, y3;
    float z = a->z;
    scale = field_802C1A08 / z;
    x1 = a->x;
    x1 *= scale;
    y1 = a->y;
    y1 *= scale;
    scale = field_802C1A08 / b->z;
    x2 = b->x;
    x2 *= scale;
    y2 = b->y;
    y2 *= scale;
    scale = field_802C1A08 / c->z;
    y3 = c->y;
    y3 *= scale;
    x3 = c->x;
    x2 -= x1;
    x3 *= scale;
    y3 -= y1;
    y2 -= y1;
    x2 *= y3;
    x3 -= x1;
    y2 *= x3;
    return x2 - y2 <= 0.0f;
}

void scene_emit_model_quads(SceneModel *model, int shift, void *tiles)
{
    Position p, q, r;
    Vector u, v, w;
    byte scratch[8]; /* Unused part of the stock 88-byte local area. */
    int depth = model->layer << 5;
    RawFace *face = model->faces;
    ModelColors *color = model->colors;
    RawFace *stop = face + model->count;

    for (; face < stop; face++, color++) {
        register u32 first_xy __asm__("$6");
        int mode, alpha, key, found, sum;
        DrawNode *draw, *node;
        Vector *pu = &u, *pv = &v, *pw = &w;
        u32 entries;

        /* Apply each row to the first three corners in parallel.
         * transform_install_rotation publishes a pair of flags per
         * coefficient. Unit entries add the input and zero entries skip
         * it. The separate statements preserve GCC -g FP scheduling. */
        {
            u32 flags = field_80111DBC;
            float ax = face->corners[0].x, bx = face->corners[1].x, cx = face->corners[2].x;
            float ay = face->corners[0].y, by = face->corners[1].y, cy = face->corners[2].y;
            float az = face->corners[0].z, bz = face->corners[1].z, cz = face->corners[2].z;
            float a, b, c;
            float one = 1.0f;
            /* Form this integer base beside the three clamp addresses. */
            entries = (u32)tiles + 4;

            if (flags & COEFF_ZERO) {
                c = a = b = 0.0f;
            } else if (flags & COEFF_UNIT) {
                a = ax; b = bx; c = cx;
            } else {
                float m = installed_rotation[0][0]; a = m * ax; b = m * bx; c = m * cx;
            }
            flags >>= 2;
            if (!(flags & COEFF_ZERO)) {
                if (flags & COEFF_UNIT) {
                    a += ay; b += by; c += cy;
                } else {
                    float m = installed_rotation[0][1]; a += m * ay;
                    b += m * by; c += m * cy;
                }
            }
            flags >>= 2;
            if (!(flags & COEFF_ZERO)) {
                if (flags & COEFF_UNIT) {
                    a += az; b += bz; c += cz;
                } else {
                    float m = installed_rotation[0][2]; a += m * az;
                    b += m * bz; c += m * cz;
                }
            }
            flags >>= 2;
            a += installed_translation_x; b += installed_translation_x; c += installed_translation_x;
            u.x = a; v.x = b; w.x = c;

            if (flags & COEFF_ZERO) {
                c = a = b = 0.0f;
            } else if (flags & COEFF_UNIT) {
                a = ax; b = bx; c = cx;
            } else {
                float m = installed_rotation[1][0]; a = m * ax; b = m * bx; c = m * cx;
            }
            flags >>= 2;
            if (!(flags & COEFF_ZERO)) {
                if (flags & COEFF_UNIT) {
                    a += ay; b += by; c += cy;
                } else {
                    float m = installed_rotation[1][1]; a += m * ay;
                    b += m * by; c += m * cy;
                }
            }
            flags >>= 2;
            if (!(flags & COEFF_ZERO)) {
                if (flags & COEFF_UNIT) {
                    a += az; b += bz; c += cz;
                } else {
                    float m = installed_rotation[1][2]; a += m * az;
                    b += m * bz; c += m * cz;
                }
            }
            flags >>= 2;
            a += installed_translation_y; b += installed_translation_y; c += installed_translation_y;
            u.y = a; v.y = b; w.y = c;

            if (flags & COEFF_ZERO) {
                c = a = b = 0.0f;
            } else if (flags & COEFF_UNIT) {
                a = ax; b = bx; c = cx;
            } else {
                float m = installed_rotation[2][0]; a = m * ax; b = m * bx; c = m * cx;
            }
            flags >>= 2;
            if (!(flags & COEFF_ZERO)) {
                if (flags & COEFF_UNIT) {
                    a += ay; b += by; c += cy;
                } else {
                    float m = installed_rotation[2][1]; a += m * ay;
                    b += m * by; c += m * cy;
                }
            }
            flags >>= 2;
            if (!(flags & COEFF_ZERO)) {
                if (flags & COEFF_UNIT) {
                    a += az; b += bz; c += cz;
                } else {
                    float m = installed_rotation[2][2]; a += m * az;
                    b += m * bz; c += m * cz;
                }
            }
            a += installed_translation_z; b += installed_translation_z; c += installed_translation_z;
            /* The clamp arms address the same locals via their bases. */
            if (a > one) u.z = a; else pu->z = one;
            if (b > one) v.z = b; else pv->z = one;
            if (c > one) w.z = c; else pw->z = one;
        }

        if (model_reject_winding(&u, &v, &w)) continue;
        p.z = narrow_position(u.z);
        q.z = narrow_position(v.z);
        r.z = narrow_position(w.z);
        p.pair.v.x = narrow_position(u.x);
        p.pair.v.y = narrow_position(u.y);
        q.pair.v.x = narrow_position(v.x);
        q.pair.v.y = narrow_position(v.y);
        r.pair.v.x = narrow_position(w.x);
        r.pair.v.y = narrow_position(w.y);

        draw = draw_node_cursor;
        draw->kind = DRAW_TEXTURED_QUAD;
        draw->tiles = tiles;
        draw->texture = face->corners[0].value;
        if (((byte *)color)[3] & 2) {
            /* The direct caller supplies no tiles. For a table the
             * biased ID selects an eight-byte entry and slot at +2. */
            int slot;
            if (tiles)
                slot = *(short *)(entries + (short)draw->texture * 8 - 0x3FFE);
            else
                slot = draw->texture;
            mode = (textures[slot].flags & 0x60) >> 5;
            draw->mode = blend_modes[mode];
            alpha = blend_alphas[mode];
        } else {
            draw->mode = 0x0C084000;
            alpha = 0xFF;
        }

        first_xy = p.pair.word;
        draw->combine = 0;
        draw->palette = face->corners[1].value;
        model_vertex(&draw->vertices, 0, color->rgba[0], first_xy, p.z,
                     face->corners[2].value, alpha);
        model_vertex(&draw->vertices, 1, color->rgba[1], q.pair.word, q.z,
                     face->corners[3].value, alpha);
        model_vertex(&draw->vertices, 2, color->rgba[2], r.pair.word, r.z, face->uv2, alpha);
        sum = p.z + q.z + r.z;

        /* Corner 3 always uses all nine products. Reuse the first
         * stack slot after including its narrowed depth in the sum. */
        model_position(&face->corners[3], &p);
        sum += p.z;
        model_vertex(&draw->vertices, 3, color->rgba[3], p.pair.word, p.z, face->uv3, alpha);

        sum >>= 4;
        key = depth + (sum >> shift);
        found = 0;

        /* At capacity the last writable node is populated but stays
         * unlinked. Otherwise insert before the first texture match
         * or at the head when none is present. */
        if (draw_node_count < DRAW_SUBMIT_LIMIT) {
            key &= DRAW_BUCKET_MASK;
            node = &draw_buckets[key];
            while (node->next) {
                if (node->next->texture == ((volatile DrawNode *)draw_node_cursor)->texture) {
                    found = 1;
                    break;
                }
                node = node->next;
            }
            if (!found) node = &draw_buckets[key];
            draw_node_cursor->next = node->next;
            node->next = draw_node_cursor;
            draw_node_cursor++;
            draw_node_count++;
        }
    }
}
