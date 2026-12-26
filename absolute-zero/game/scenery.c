/* See scenery.h. The original is in src/n64/resident/render: scene_tree.c,
 * scene_vertices.c, scene_clipped.c, scene_faces.c and scene_layers.c. */
#include "scenery.h"
#include "guest.h"
#include <math.h>
#include <stdlib.h>

enum { NODE = 0x58, SKY_BUCKET = 1000 };
#define QUEUE 0x802d0e40u /* the heads of the buckets */
#define NODES 0x800c2950u

static int h(Machine *s, Word a)
{
    return (int16_t)half_at(s, a);
}
static int w(Machine *s, Word a)
{
    return (Signed)word_at(s, a);
}

void view_turn(const View *v, const float world[3], float out[3])
{
    for (int i = 0; i < 3; ++i) {
        out[i] = 0;
        for (int j = 0; j < 3; ++j) out[i] += v->turn[i][j] * (world[j] + v->move[j]);
    }
}

bool scenery_owns(Machine *s, Word node, unsigned bucket)
{
    const Word kind = half_at(s, node + 0x48);
    return (kind == 0 && word_at(s, node + 4)) || (kind == 2 && bucket == SKY_BUCKET);
}

/* Insert as draw_insert_by_texture does, before the first of the same
 * texture or else at the front, and as draw_prepend_node for the sky. */
static void put(Scenery *y, Word bucket)
{
    Face *f = &y->face[y->faces++];
    unsigned *link = &y->first[bucket & (BUCKETS - 1)];
    if (!f->layer)
        for (unsigned *at = link; *at; at = &y->face[*at - 1].next)
            if (y->face[*at - 1].texture == f->texture && !y->face[*at - 1].layer) {
                link = at;
                break;
            }
    f->next = *link;
    *link = y->faces;
}

/* The place in the world of one object of a leaf model. */
static void place(Machine *s, Word actor, Word object, Placed *p)
{
    float own[3][3];
    for (Word i = 0; i < 9; ++i) own[i / 3][i % 3] = h(s, object + 0x18 + 2 * i) / 4096.f;
    for (Word i = 0; i < 3; ++i) p->at[i] = w(s, object + 0x2c + 4 * i);
    p->object = object;
    p->actor = actor;
    if (!actor || !(word_at(s, actor + 0x64) & 0x40)) {
        memcpy(p->turn, own, sizeof(own));
        return;
    }
    /* Models that turn and scale with their actor. */
    const float angle = (float)-(Signed)half_at(s, actor + 0xae) * 6.283185307f / 4096;
    const float c = cosf(angle), n = sinf(angle);
    const float yaw[3][3] = {{c, 0, n}, {0, 1, 0}, {-n, 0, c}};
    const float scale[3] = {h(s, actor + 0x88) / 256.f, h(s, actor + 0x8a) / 256.f, h(s, actor + 0x8a) / 256.f};
    float at[3];
    for (int i = 0; i < 3; ++i) at[i] = p->at[i] * scale[i];
    for (int i = 0; i < 3; ++i) {
        p->at[i] = (float)(w(s, actor + 0x2c + 4 * (Word)i) >> 8);
        for (int j = 0; j < 3; ++j) {
            p->at[i] += yaw[i][j] * at[j];
            p->turn[i][j] = 0;
            for (int k = 0; k < 3; ++k) p->turn[i][j] += yaw[i][k] * own[k][j];
            p->turn[i][j] *= scale[j];
        }
    }
}

static void point(const Placed *p, const View *v, const int in[3], float out[3])
{
    float world[3];
    for (int i = 0; i < 3; ++i)
        world[i] = p->turn[i][0] * in[0] + p->turn[i][1] * in[1] + p->turn[i][2] * in[2] + p->at[i];
    view_turn(v, world, out);
}

/* Whether a face with these corners can show, on a screen that is a little
 * larger because it also moves between two steps. */
static bool shows(float at[4][3], const View *v, float half_width, float room, bool strict)
{
    const float right = (half_width + 24) / v->focal, down = (120 + 24) / v->focal;
    int out[5] = {0};
    for (int j = 0; j < 4; ++j) {
        const float *p = at[j];
        out[0] += p[0] < -right * p[2] - room;
        out[1] += p[0] > right * p[2] + room;
        out[2] += p[1] < -down * p[2];
        out[3] += p[1] > down * p[2];
        out[4] += p[2] < 1;
    }
    for (int i = 0; i < 5; ++i)
        if (out[i] == 4) return false;
    /* The first three corners decide which side is seen. */
    const float *a = at[0], *b = at[1], *c = at[2];
    const float side = a[0] * (b[1] * c[2] - b[2] * c[1]) + a[1] * (b[2] * c[0] - b[0] * c[2]) +
                       a[2] * (b[0] * c[1] - b[1] * c[0]);
    if (strict ? side > 0 : side >= 0) return true;
    /* The console rounds to whole pixels and so keeps some that turn away. */
    int x[3], y[3];
    for (int j = 0; j < 3; ++j) {
        const float scale = v->focal / (at[j][2] > 1 ? at[j][2] : 1);
        x[j] = (int16_t)(int)(at[j][0] * scale);
        y[j] = (int16_t)(int)(at[j][1] * scale);
    }
    const int area = (x[1] - x[0]) * (y[2] - y[0]) - (y[1] - y[0]) * (x[2] - x[0]);
    return strict ? area > 0 : area >= 0;
}

typedef struct {
    Word vertices, tiles;
    unsigned shift;
    bool dust;
} Source;

static void object(Scenery *y, Machine *s, Word actor, Word at, Word id, const Source *from, const View *now,
                   const View *before, float half_width, Word time)
{
    const unsigned mine = y->now;
    if (y->count[mine] == SCENERY_OBJECTS) return;
    /* Objects come in the same order most of the time. */
    const unsigned slot = y->count[mine]++, known = y->count[mine ^ 1];
    Placed *p = &y->placed[mine][slot], old = {0};
    place(s, actor, at, p);
    bool seen = false;
    for (unsigned i = 0; before && i < known && !seen; ++i) {
        const Placed *o = &y->placed[mine ^ 1][(slot + i) % known];
        if (o->object == at && o->actor == actor) {
            old = *o;
            seen = true;
        }
    }
    for (int i = 0; seen && i < 3; ++i) seen = fabsf(old.at[i] - p->at[i]) < 96;
    if (!seen) old = *p;

    const Word faces = word_at(s, at + 4), colors = word_at(s, at + 8), flags = half_at(s, at + 0x38);
    const Word points = word_at(s, word_at(s, from->vertices) + 4 * id);
    const Word layer = (flags & 255) << 5;
    const int count = w(s, at);
    for (int i = 0; i < count; ++i) {
        if (y->faces == FACE_LIMIT) {
            y->full = true;
            return;
        }
        const Word face = faces + 36 * (Word)i, color = colors + 16 * (Word)i;
        Face *f = &y->face[y->faces];
        int in[4][3];
        for (Word j = 0; j < 4; ++j) {
            const Word v = points + 6 * (Word)h(s, face + 8 * j);
            for (Word k = 0; k < 3; ++k) in[j][k] = h(s, v + 2 * k);
            if (now) point(p, now, in[j], f->at[j]);
            else for (int k = 0; k < 3; ++k) f->at[j][k] = in[j][k];
        }
        if (now && !shows(f->at, now, half_width, y->room, from->dust)) continue;
        int depth = 0;
        for (Word j = 0; j < 4; ++j) {
            depth += f->at[j][2] > 1 ? (int)f->at[j][2] : 1;
            if (now) point(&old, before ? before : now, in[j], f->was[j]);
            f->s[j] = (int16_t)h(s, face + 8 * j + 2);
            f->t[j] = (int16_t)h(s, face + 8 * j + 4);
            for (Word k = 0; k < 3; ++k) f->rgb[j][k] = from->dust ? 255 : (uint8_t)byte_at(s, color + 4 * j + k);
        }
        f->tiles = from->tiles;
        f->texture = (uint16_t)half_at(s, face + 6);
        f->palette = half_at(s, face + 14);
        f->layer = false;
        f->time = time;
        if (from->dust) {
            f->mode = 0x404240;
            f->alpha = (uint8_t)half_at(s, 0x8009f71c);
        } else if (byte_at(s, color + 3) & 2) {
            Word texture = f->texture;
            if (f->tiles) texture = half_at(s, f->tiles + (Word)(int16_t)texture * 8 - 0x3ffc + 2);
            const Word mode = (half_at(s, 0x802e83f0 + 16 * texture) & 0x60) >> 5;
            f->mode = word_at(s, 0x8009f6f4 + 4 * mode);
            f->alpha = (uint8_t)byte_at(s, 0x8009f704 + mode);
        } else {
            f->mode = 0xc084000;
            f->alpha = 255;
        }
        if (now) put(y, layer + (Word)(depth >> 4 >> from->shift));
        else ++y->faces;
    }
}

/* The leaves of the tree list what the game draws while the camera is in
 * them. Take every leaf from which the wider picture sees something. */
typedef struct {
    Machine *s;
    Word tree, ids;
    int depth, reach, x, y;
    unsigned count;
    Word id[SCENERY_OBJECTS];
    uint8_t taken[65536 / 8];
} Leaves;

static void leaf(Leaves *l, Word number)
{
    const Word packed = word_at(l->s, l->tree + 24 + 4 * number);
    for (Word i = 0; i < packed >> 24; ++i) {
        const Word id = half_at(l->s, l->ids + 2 * (packed & 0xffffff) + 2 * i);
        if (l->taken[id / 8] & 1u << id % 8 || l->count == SCENERY_OBJECTS) continue;
        l->taken[id / 8] |= (uint8_t)(1u << id % 8);
        l->id[l->count++] = id;
    }
}

static void branch(Leaves *l, int level, Word number, int left, int bottom, int right, int top)
{
    if (level == l->depth) {
        leaf(l, number);
        return;
    }
    const Word high = number | 1u << (l->depth - 1 - level);
    if (level & 1) {
        const int middle = bottom + ((top - bottom) >> 1);
        if (middle < l->y) branch(l, level + 1, high, left, middle, right, top);
        else branch(l, level + 1, number, left, bottom, right, middle);
    } else {
        const int middle = left + ((right - left) >> 1);
        if (middle < l->x + l->reach) branch(l, level + 1, high, middle, bottom, right, top);
        if (middle >= l->x - l->reach) branch(l, level + 1, number, left, bottom, middle, top);
    }
}

static void model(Scenery *y, Machine *s, Word actor, const View *now, const View *before, float half_width, Word *time)
{
    if (word_at(s, 0x8009a924)) return;
    static Leaves l; /* one thread draws */
    memset(&l, 0, sizeof(l));
    l.s = s;
    l.tree = word_at(s, actor + 0x98);
    l.depth = w(s, l.tree);
    if (l.depth < 1 || l.depth > 16) return;
    l.ids = l.tree + 24 + (4u << l.depth);
    l.x = -(int)now->move[0];
    l.y = -(int)now->move[1];
    const int box[4] = {w(s, l.tree + 8), w(s, l.tree + 12), w(s, l.tree + 16), w(s, l.tree + 20)};
    /* First what the game takes, in its order. */
    branch(&l, 0, 0, box[0], box[1], box[2], box[3]);
    if (half_width > 160) {
        l.reach = (int)((half_width - 160) * 8);
        branch(&l, 0, 0, box[0], box[1], box[2], box[3]);
    }

    const int stage = w(s, 0x8009a910);
    Source from = {0x800bf28c, 0, (unsigned)w(s, 0x8009f718), false};
    const Word tiles = word_at(s, 0x802e82b4);
    from.tiles = tiles;
    if (actor == word_at(s, 0x802c1900)) {
        from = (Source){0x802c1a00, word_at(s, 0x800c271c), 1, false};
    } else if (actor == word_at(s, 0x802c19c8)) {
        from = (Source){0x801ae680, word_at(s, 0x800c25c4), 1, false};
    } else if (stage == 2 || (stage == 5 && h(s, 0x802c18f8) != stage))
        from.shift = 1;
    /* Take the place in the queue of what the game drew for this model. */
    Word first = 0;
    const Word end = word_at(s, 0x802c1bb8);
    for (Word node = NODES; node < end && !first; node += NODE)
        if (node > *time && half_at(s, node + 0x48) == 0 && word_at(s, node + 4) == from.tiles && from.tiles) first = node;
    if (first) *time = first;

    const Word objects = word_at(s, actor + 0x7c);
    /* In other stages the camera only moves, and the game leaves out its turn. */
    View here = *now, there = before ? *before : *now;
    if (!word_at(s, 0x8009f720) && !word_at(s, 0x8009a90c))
        for (int i = 0; i < 9; ++i) here.turn[i / 3][i % 3] = there.turn[i / 3][i % 3] = i % 4 == 0;
    Word sheet[SCENERY_OBJECTS];
    for (unsigned i = 0; i < l.count; ++i) sheet[i] = word_at(s, objects + 0x48 * l.id[i] + 4);
    for (unsigned i = 0; i < l.count; ++i) {
        if (l.id[i] == UINT32_MAX || !word_at(s, objects + 0x48 * l.id[i])) continue;
        const Word shared = sheet[i];
        for (unsigned j = i; j < l.count; ++j) {
            if (sheet[j] != shared || l.id[j] == UINT32_MAX) continue;
            const Word at = objects + 0x48 * l.id[j];
            Source o = from;
            if (o.vertices == 0x800bf28c && o.shift != 1 && half_at(s, at + 0x38) & 0x100) {
                o.dust = true;
                if (!half_at(s, 0x8009f71c)) o.vertices = 0;
            }
            if (o.vertices)
                object(y, s, actor, at, l.id[j], &o, &here, before ? &there : NULL, half_width, *time);
            l.id[j] = UINT32_MAX;
        }
    }
}

/* The part of the screen that a piece of the sky covers. */
typedef struct {
    int left, right, top, bottom;
} Patch;
static Patch patch(Machine *s, Word piece, int x, int y)
{
    const Word sheet = 0x802e83f0 + 16 * half_at(s, piece + 22);
    Patch p = {.left = (int16_t)(w(s, piece + 4) - (int)half_at(s, piece + 12) - x),
               .top = (int16_t)(w(s, piece + 8) - (int)half_at(s, piece + 14) - y)};
    /* draw_sprite_rect_bands: images can be padded on the right. */
    const int full = (int)half_at(s, sheet + 8), used = (int)half_at(s, sheet + 4);
    p.right = p.left + (full == 256 || used == 256 || !(used >> 8 & 255) ? full : used >> 8 & 255);
    p.bottom = p.top + (int)half_at(s, sheet + 10);
    return p;
}

/* From where to where the pieces beside this one reach. */
static Patch band(Machine *s, Word first, Patch of, int x, int y)
{
    for (Word piece = first; !byte_at(s, piece + 3); piece += 24) {
        const Patch p = patch(s, piece, x, y);
        if (p.bottom <= of.top || p.top >= of.bottom) continue;
        if (p.left < of.left) of.left = p.left;
        if (p.right > of.right) of.right = p.right;
    }
    return of;
}

static void sky(Scenery *y, Machine *s, Word actor, const View *now, const View *before, float half_width, Word *time)
{
    const Word offsets = word_at(s, actor + 0x98), table = word_at(s, 0x80111ea8);
    unsigned mine = y->now;
    Word mode = 0;
    for (Word node = word_at(s, QUEUE + SKY_BUCKET * NODE), first = 0; node; node = word_at(s, node))
        if (scenery_owns(s, node, SKY_BUCKET) && (!first || node < first)) *time = first = node;
    y->sky[mine].table = table;
    const bool known = before && y->sky[mine ^ 1].table == table;
    for (Word i = 0; i < SCENERY_LAYERS; ++i) {
        const Word layer = table + word_at(s, offsets + 4 * i);
        const int x = y->sky[mine].x[i] = w(s, layer), top = y->sky[mine].y[i] = w(s, layer + 4);
        const int back_x = known ? x - y->sky[mine ^ 1].x[i] : 0, back_y = known ? top - y->sky[mine ^ 1].y[i] : 0;
        const bool moves = abs(back_x) < 64 && abs(back_y) < 64;
        const Word pieces = layer + 16;
        /* Bands are cut to fill the original screen at every place of the
         * camera and no more. Beyond an end they go on as in a mirror. */
        for (int turn = 0; turn < (half_width > 160 ? 3 : 1); ++turn)
        for (Word piece = pieces; !byte_at(s, piece + 3); piece += 24) {
            const Word texture = half_at(s, piece + 22), flags = word_at(s, piece + 16);
            Patch p = patch(s, piece, x, top);
            if (p.top > 264 || p.bottom < -24) continue;
            if (turn) {
                const Patch all = band(s, pieces, p, x, top);
                const int end = turn == 1 ? all.right : all.left, left = 2 * end - p.right;
                const bool outside = turn == 1 ? end >= 320 : end <= 0;
                if (all.right - all.left < (outside ? 256 : 320)) continue; /* a cloud or the moon */
                p.right = 2 * end - p.left;
                p.left = left;
            }
            if ((float)p.left - 160 > half_width + 24 || (float)p.right - 160 < -half_width - 24) continue;
            if (y->faces == FACE_LIMIT) {
                y->full = true;
                return;
            }
            Face *f = &y->face[y->faces];
            for (int j = 0; j < 4; ++j) {
                const bool far = j == 1 || j == 2, low = j >= 2;
                f->at[j][0] = f->was[j][0] = (float)(far ? p.right : p.left) - 160;
                f->at[j][1] = f->was[j][1] = (float)(low ? p.bottom : p.top) - 120;
                f->at[j][2] = now->focal;
                f->was[j][2] = before ? before->focal : now->focal;
                if (moves) f->was[j][0] += (float)back_x, f->was[j][1] += (float)back_y;
                f->s[j] = (int16_t)(far != (turn > 0) ? p.right - p.left : 0);
                f->t[j] = (int16_t)(low ? p.bottom - p.top : 0);
            }
            /* draw_brighten_quad_rgb */
            int rgb[3], peak = 0;
            for (Word k = 0; k < 3; ++k) {
                rgb[k] = (int)((byte_at(s, piece + k) + byte_at(s, actor + 0xa0 + 4 * k)) & 255);
                if (rgb[k] > peak) peak = rgb[k];
            }
            const int scale = peak < 128 ? 2 << 16 : 0xff0000 / peak;
            for (int j = 0; j < 4; ++j)
                for (int k = 0; k < 3; ++k) f->rgb[j][k] = (uint8_t)(rgb[k] * scale >> 16);
            f->mode = 0xc087008;
            f->alpha = 255;
            if (flags & 15) {
                switch (flags & 15) {
                case 1: mode = 1; break;
                case 2: mode = 0; break;
                case 4: mode = 3; break;
                case 8: mode = 2; break;
                }
                f->mode = word_at(s, 0x8009f6f4 + 4 * mode);
                f->alpha = (uint8_t)byte_at(s, 0x8009f704 + mode);
            }
            f->tiles = 0;
            f->texture = (uint16_t)texture;
            f->palette = half_at(s, piece + 20) - 128;
            f->layer = true;
            f->time = *time;
            put(y, SKY_BUCKET);
        }
    }
}

void scenery_walk(Scenery *y, Machine *s, const View *now, const View *before, float half_width)
{
    y->now ^= 1;
    y->count[y->now] = 0;
    y->sky[y->now].table = 0;
    y->faces = 0;
    y->full = false;
    memset(y->first, 0, sizeof(y->first));
    /* view_scale is the distance at which the fighters stand. */
    y->room = (half_width - 160) * (float)w(s, 0x802c1bb4) / now->focal;
    if (y->room < 0 || y->room > 400) y->room = 0;
    /* stage_gradients.c: plain skies behind everything */
    memset(y->plain, 0, sizeof(y->plain));
    for (Word node = word_at(s, QUEUE + (BUCKETS - 1) * NODE), n = 0; node && n < 64; node = word_at(s, node), ++n)
        if (half_at(s, node + 0x48) == 1 && h(s, node + 8) <= -159 && h(s, node + 40) >= 159)
            for (int r = 0; r < COVER_ROWS; ++r) {
                const int at = (2 * r + 1) * 120 / COVER_ROWS - 120;
                y->plain[r] |= at >= h(s, node + 10) && at < h(s, node + 42);
            }
    unsigned seen = 0;
    Word time = 0;
    for (Word a = word_at(s, 0x80111c98); a; a = word_at(s, a)) {
        if (++seen > 256) machine_fail(s, "actor chain", a);
        const Word render = half_at(s, a + 0x8c);
        if (h(s, a + 8) == 2) continue;
        if (render & 0x80) {
            if (half_at(s, a + 0x8e) && !(word_at(s, a + 0x64) & 0x20)) model(y, s, a, now, before, half_width, &time);
        } else if (render & 0x200 && !word_at(s, 0x8009fbf0))
            sky(y, s, a, now, before, half_width, &time);
    }
}

/* Which part of the picture's outermost column on one side is covered when
 * the camera moves. */
static float covered(const Scenery *y, float focal, float slope, float lean)
{
    enum { ROWS = COVER_ROWS };
    uint8_t row[ROWS];
    memcpy(row, y->plain, sizeof(row));
    for (unsigned i = 0; i < y->faces; ++i) {
        const Face *f = &y->face[i];
        /* Some stages end in walls that fade to black. */
        int lit = 0;
        for (int j = 0; j < 12; ++j) lit |= f->rgb[j / 3][j % 3] > 8;
        if (!lit) continue;
        float d[4], low = 1e9f, high = -1e9f;
        for (int j = 0; j < 4; ++j) d[j] = f->at[j][0] - (f->layer ? 0 : lean) - slope * f->at[j][2];
        for (int j = 0; j < 4; ++j) {
            const int k = (j + 1) & 3;
            if ((d[j] < 0) == (d[k] < 0)) continue;
            const float t = d[j] / (d[j] - d[k]), z = f->at[j][2] + t * (f->at[k][2] - f->at[j][2]);
            if (z < 1) continue;
            const float at = (f->at[j][1] + t * (f->at[k][1] - f->at[j][1])) / z;
            low = fminf(low, at);
            high = fmaxf(high, at);
        }
        if (high < low) continue;
        const float unit = ROWS / 240.f * focal;
        const int from = (int)fmaxf(0, ceilf(low * unit + ROWS / 2 - .5f)),
                  to = (int)fminf(ROWS - 1, floorf(high * unit + ROWS / 2 - .5f));
        for (int r = from; r <= to; ++r) row[r] = 1;
    }
    unsigned sum = 0;
    for (int r = 0; r < ROWS; ++r) sum += row[r];
    return (float)sum / ROWS;
}

float scenery_lean(const Scenery *y, const View *now, float half_width)
{
    const float enough = 0.55f, slope = half_width / now->focal;
    if (y->room < 1 || !y->faces) return 0;
    const bool left = covered(y, now->focal, -slope, 0) >= enough, right = covered(y, now->focal, slope, 0) >= enough;
    if (left == right) return 0;
    const float side = left ? -1 : 1; /* away from the gap */
    float bad = 0, good = 0;
    for (int i = 1; i <= 8 && good == 0; ++i) {
        const float lean = side * y->room * (float)i / 8;
        if (covered(y, now->focal, -side * slope, lean) >= enough) good = lean;
        else bad = lean;
    }
    if (good == 0) return 0;
    for (int i = 0; i < 4; ++i) {
        const float lean = (bad + good) / 2;
        if (covered(y, now->focal, -side * slope, lean) >= enough) good = lean;
        else bad = lean;
    }
    /* Not if that opens a gap on the other side. */
    return covered(y, now->focal, side * slope, good) >= enough ? good : 0;
}

bool scenery_model(Scenery *y, Machine *s, unsigned id)
{
    if (id >= word_at(s, 0x8009a630)) return false;
    const Source from = {0x800bf28c, word_at(s, 0x802e82b4), 0, false};
    y->count[y->now] = y->faces = 0;
    y->full = false;
    object(y, s, 0, word_at(s, 0x80111ff8) + id * 72, id, &from, NULL, NULL, 0, 0);
    return y->faces && !y->full;
}

bool scenery_visible(float at[4][3], const View *v, float half_width)
{
    return shows(at, v, half_width, 0, false);
}
