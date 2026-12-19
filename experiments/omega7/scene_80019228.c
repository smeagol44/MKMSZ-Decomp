/* Review only. No manifest row or byte credit.
 *
 * python3 tools/workbench.py --rom "$ROM" check global 80019228 80019C24 \
 *     experiments/omega7/scene_80019228.c --dir build/scene_faces --diff
 *
 * GCC -O2 emits 2388/2556 bytes, 600 instruction edits. The stack frame,
 * FP allocation and loop schedule differ substantially. The references
 * are the transform and draw queue layouts and the call in scene_model.c
 * (a1 = 6, a2 = 0). Treat point/UV packing, winding rejection, float
 * conversions and the alternate tiles path as hypotheses. The packed
 * word casts need aliasing and alignment review. Recheck before reuse.
 */
#include "draw_queue.h"
#include "upload_queue.h"
#include "transform.h"

typedef struct { short x, y, z; u16 info; } Point;
typedef struct { Point a, b, c, d; u16 uv2, uv3; } Face;
typedef struct { u32 value[4]; } FaceColors;
typedef struct {
    int count;
    Face *faces;
    FaceColors *colors;
    byte padC[0xC];
    Transform transform;
    byte field38, depth;
} SceneModel;
typedef struct { short x, y, z, pad; } Position;
typedef struct { float x, y, z, pad; } Vector;
typedef struct { short field0, slot; byte top, left, bottom, right; } Tile;
extern DrawNode *field_802C1BB8;
extern int field_802E8234;
extern int field_8009F6F4[];
extern byte field_8009F704[];
extern int field_80111DBC;
extern float field_802C1A08;

#define SET(row) \
    if (flags & 2) { a = b = c = 0.0f; } \
    else if (flags & 1) { a = ax; b = bx; c = cx; } \
    else { a = M[row][0] * ax; b = M[row][0] * bx; c = M[row][0] * cx; } \
    flags >>= 2
#define ADD(row, col, dir) \
    if (!(flags & 2)) { \
        if (flags & 1) { a += a##dir; b += b##dir; c += c##dir; } \
        else { a += M[row][col] * a##dir; b += M[row][col] * b##dir; c += M[row][col] * c##dir; } \
    } \
    flags >>= 2
#define CALC(row, offset) \
    SET(row); \
    ADD(row, 1, y); \
    ADD(row, 2, z); \
    a += offset; b += offset; c += offset
#define VERTEX(i, pos, uv) \
    *(u32 *)&draw->vertices[i].r = color->value[i]; \
    *(u32 *)&draw->vertices[i].x = *(u32 *)&pos.x; \
    draw->vertices[i].z = pos.z; \
    draw->vertices[i].s = ((uv) & 255) * 32; \
    draw->vertices[i].t = ((uv) >> 8) * 32; \
    draw->vertices[i].a = alpha

#define M field_801114F8
#define ROW(r, offset) (M[r][0] * x + M[r][1] * y + M[r][2] * z + offset)

void func_80019228(SceneModel *model, int shift, void *tiles)
{
    Position p, q, r;
    Vector u, v, w;
    Face *face = model->faces;
    FaceColors *color = model->colors;
    Face *stop = face + model->count;
    int depth = model->depth << 5;
    for (; face < stop; face++, color++) {
        u32 flags = field_80111DBC;
        float ax = face->a.x, bx = face->b.x, cx = face->c.x;
        float ay = face->a.y, by = face->b.y, cy = face->c.y;
        float az = face->a.z, bz = face->b.z, cz = face->c.z;
        float a, b, c, x, y, z;
        float scale, x1, y1, x2, y2, x3, y3;
        int back, mode, alpha, key, found, sum;
        DrawNode *draw, *node;
        CALC(0, field_8011151C);
        u.x = a; v.x = b; w.x = c;
        CALC(1, field_80111520);
        u.y = a; v.y = b; w.y = c;
        CALC(2, field_80111524);
        u.z = a > 1.0f ? a : 1.0f;
        v.z = b > 1.0f ? b : 1.0f;
        w.z = c > 1.0f ? c : 1.0f;

        scale = field_802C1A08 / u.z;
        x1 = u.x * scale; y1 = u.y * scale;
        scale = field_802C1A08 / v.z;
        x2 = v.x * scale; y2 = v.y * scale;
        scale = field_802C1A08 / w.z;
        x3 = w.x * scale; y3 = w.y * scale;
        back = (x2 - x1) * (y3 - y1) - (y2 - y1) * (x3 - x1) <= 0.0f;
        if (back) continue;
        p.x = (int)u.x; p.y = (int)u.y; p.z = (int)u.z;
        q.x = (int)v.x; q.y = (int)v.y; q.z = (int)v.z;
        r.x = (int)w.x; r.y = (int)w.y; r.z = (int)w.z;
        draw = field_802C1BB8;
        draw->kind = 0;
        draw->tiles = tiles;
        draw->texture = face->a.info;
        if (color->value[0] & 2) {
            int slot;
            if (tiles)
                slot = ((Tile *)((byte *)tiles + 4))[(short)draw->texture - 0x800].slot;
            else
                slot = draw->texture;
            mode = (textures[slot].flags & 0x60) >> 5;
            draw->mode = field_8009F6F4[mode];
            alpha = field_8009F704[mode];
        } else {
            draw->mode = 0x0C084000;
            alpha = 0xFF;
        }
        draw->combine = 0;
        draw->palette = face->b.info;
        VERTEX(0, p, face->c.info);
        VERTEX(1, q, face->d.info);
        VERTEX(2, r, face->uv2);
        sum = p.z + q.z + r.z;
        x = face->d.x;
        y = face->d.y;
        z = face->d.z;
        p.x = (int)ROW(0, field_8011151C);
        p.y = (int)ROW(1, field_80111520);
        a = ROW(2, field_80111524);
        p.z = a > 1.0f ? (int)a : 1;
        sum += p.z;
        VERTEX(3, p, face->uv3);
        key = depth + ((sum >> 4) >> shift);
        found = 0;
        if (field_802E8234 < 999) {
            key &= 0x3FF;
            node = &field_802D0E40[key];
            while (node->next) {
                if (node->next->texture == field_802C1BB8->texture) {
                    found = 1;
                    break;
                }
                node = node->next;
            }
            if (!found) node = &field_802D0E40[key];
            field_802C1BB8->next = node->next;
            node->next = field_802C1BB8;
            field_802C1BB8++;
            field_802E8234++;
        }
    }
}
