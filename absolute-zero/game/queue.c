/* Host consumer of the engine's draw_emit_buckets input. The scene, layer,
 * sprite, rope, shadow, HUD, menu and glyph producers own the draw order.
 * See src/n64/resident/render/{draw_nodes,upload_drain,draw_buckets}.c. */
#include "guest.h"
#include "queue.h"
#include <math.h>
#include <stdlib.h>

enum { SLOTS = 0x48c, HASH = 2048 };
typedef struct {
    Word id;
    int x, y, w, h;
} Image;
typedef struct {
    float x, y;
    Word actor, base;
} Anchor;
typedef struct {
    Word key;
    unsigned next;
    float x[4], y[4];
} Shape;
typedef struct {
    unsigned first[HASH], count;
    Shape shape[QUEUE_LIMIT];
    Anchor anchors[SLOTS];
    int stage;
    Word objects;
    float camera_x, camera_y;
    bool visible;
} Sample;
struct Queue {
    QueueView out;
    Word *atlas;
    Image images[HASH];
    int left, top, height;
    Sample sample[2];
    unsigned current;
    float dx[QUEUE_LIMIT][4], dy[QUEUE_LIMIT][4];
};

Queue *queue_open(void)
{
    Queue *q = calloc(1, sizeof(*q));
    if (!q) return NULL;
    q->atlas = calloc(QUEUE_SIDE * QUEUE_SIDE, sizeof(Word));
    if (!q->atlas) {
        free(q);
        return NULL;
    }
    q->out.pixels = q->atlas;
    return q;
}

void queue_close(Queue *q)
{
    if (q) {
        free(q->atlas);
        free(q);
    }
}

static int h(Machine *s, Word a)
{
    return (int16_t)half_at(s, a);
}
static float fixed(Machine *s, Word a)
{
    return (Signed)word_at(s, a) / 256.f;
}

static Word rgba(Word c)
{
    Word r = c >> 11, g = (c >> 6) & 31, b = (c >> 1) & 31;
    return ((c & 1) ? 0xff000000u : 0) | (r * 255 / 31) | ((g * 255 / 31) << 8) | ((b * 255 / 31) << 16);
}

/* Read the completed transfer, including reused slots, palette aliases and
 * animation updates. Rebuild only at simulation rate, once per slot/palette.
 * One opaque white texel at the origin also serves the untextured nodes. */
static Image *resolve(Queue *q, Machine *s, Word slot, Word palette)
{
    if (slot >= SLOTS || palette >= 0x240) return NULL;
    Word id = 1 + slot + (palette << 11);
    unsigned at = (slot * 37 + palette * 17) % HASH;
    while (q->images[at].id && q->images[at].id != id)
        at = (at + 1) % HASH;
    Image *img = &q->images[at];
    if (img->id) return img;
    Word tex = 0x802e83f0 + slot * 16;
    int w = h(s, tex + 8), height = h(s, tex + 10);
    Word pix = word_at(s, 0x800ed940 + slot * 4);
    Word index = half_at(s, 0x80290a00 + palette * 8);
    if (index >= 0x240 || w <= 0 || height <= 0 || w > 512 || height > 512 || !pix) return NULL;
    Word colors = word_at(s, 0x802e73e0 + 4 * index);
    if (!colors) return NULL;
    bool ci8 = (half_at(s, tex) & 0x180) == 0x80;
    if (q->left + w > QUEUE_SIDE) {
        q->top += q->height;
        q->left = q->height = 0;
    }
    if (q->top + height > QUEUE_SIDE) return NULL;
    *img = (Image){id, q->left, q->top, w, height};
    q->left += w;
    if (height > q->height) q->height = height;
    ++q->out.textures;
    Word pal[256];
    for (Word i = 0; i < (ci8 ? 256u : 16u); ++i)
        pal[i] = rgba(half_at(s, colors + 2 * i));
    const uint8_t *src = span(s, pix, (Word)(w * height));
    for (int y = 0; y < height; ++y) {
        Word *dst = &q->atlas[(img->y + y) * QUEUE_SIDE + img->x];
        for (int x = 0; x < w; ++x) {
            int i = y * w + x;
            unsigned v = ci8 ? src[i] : (src[i / 2] >> ((i & 1) ? 0 : 4)) & 15;
            dst[x] = pal[v];
        }
    }
    return img;
}

static unsigned shade(unsigned c, unsigned scale)
{
    unsigned value = c * scale / 128;
    return value > 255 ? 255 : value;
}

static Word tint(Machine *s, Word a, Word kind, Word mode, unsigned brightness)
{
    /* The textured polygon combiner doubles vertex RGB. Opaque modes
     * use texture coverage. Approximate the two translucent modes with
     * source alpha in the SDL pass. */
    unsigned scale = kind == 0 ? 2 * brightness : brightness;
    unsigned alpha = mode == 0x404240 || mode == 0x484340 ? byte_at(s, a + 3) : 255;
    return shade(byte_at(s, a), scale) | (shade(byte_at(s, a + 1), scale) << 8) |
           (shade(byte_at(s, a + 2), scale) << 16) | (alpha << 24);
}

static void anchors(Machine *s, Sample *b)
{
    b->stage = stage_of(s)->host.state.stage;
    b->visible = word_at(s, 0x802e73dc) != 0;
    b->objects = word_at(s, 0x80111ff8);
    b->camera_x = fixed(s, 0x80111e44);
    b->camera_y = fixed(s, 0x80111e48);
    unsigned count = 0;
    for (Word a = word_at(s, 0x80111c98); a; a = word_at(s, a)) {
        if (++count > 256) machine_fail(s, "actor chain", a);
        Word slot = half_at(s, a + 0x9c);
        if (slot >= SLOTS || !(word_at(s, a + 0x64) & 2) || !word_at(s, a + 0x7c)) continue;
        b->anchors[slot] = (Anchor){fixed(s, a + 0x38) - b->camera_x, fixed(s, a + 0x3c) - b->camera_y, a,
                                    word_at(s, a + 0x98)};
    }
}

static float coord(int origin, int size, float u)
{
    if (u < 0.5f) u = 0.5f;
    if (u > size - 0.5f) u = size - 0.5f;
    return (origin + u) / QUEUE_SIDE;
}

/* Match faces by tile and texture coordinates, then proximity. Insertion
 * order and count change as the camera passes an edge. For animation bands
 * move the whole current pose by the actor's displacement instead of
 * stretching the previous pose into it. Never interpolate a bucket key. */
static void motion(Queue *q, Sample *b, Sample *a, Word key, Word actor, float scale)
{
    unsigned n = b->count, hash = (key ^ (key >> 16)) % HASH;
    Shape *shape = &b->shape[n];
    shape->key = key;
    shape->next = b->first[hash];
    b->first[hash] = n + 1;
    if (q->out.cut) return;
    if (actor < SLOTS && b->anchors[actor].actor) {
        Anchor from = a->anchors[actor], to = b->anchors[actor];
        if (from.actor != to.actor || from.base != to.base) return;
        float dx = (from.x - to.x) * scale, dy = (from.y - to.y) * scale;
        if (fabsf(dx) > 64 || fabsf(dy) > 64) return;
        for (int j = 0; j < 4; ++j) {
            q->dx[n][j] = dx;
            q->dy[n][j] = dy;
        }
    } else {
        Shape *best = NULL;
        float bound = 48;
        for (unsigned i = a->first[hash]; i; i = a->shape[i - 1].next) {
            Shape *p = &a->shape[i - 1];
            if (p->key != key) continue;
            float distance = 0;
            for (int j = 0; j < 4; ++j)
                distance = fmaxf(distance, fabsf(shape->x[j] - p->x[j]) + fabsf(shape->y[j] - p->y[j]));
            if (distance < bound) {
                best = p;
                bound = distance;
            }
        }
        if (!best) return;
        for (int j = 0; j < 4; ++j) {
            q->dx[n][j] = best->x[j] - shape->x[j];
            q->dy[n][j] = best->y[j] - shape->y[j];
        }
    }
    ++q->out.interpolated;
}

static void emit(Queue *q, Machine *s, Word node, unsigned bucket, unsigned brightness)
{
    Sample *b = &q->sample[q->current], *a = &q->sample[q->current ^ 1];
    unsigned n = b->count;
    Word kind = half_at(s, node + 0x48), selector = half_at(s, node + 0x4a),
         palette = half_at(s, node + 0x4c);
    Word mode = word_at(s, node + 0x50), tiles = word_at(s, node + 4), slot = selector;
    if (kind == 0 && tiles) slot = half_at(s, tiles + (Word)(int16_t)selector * 8 - 0x3ffc + 2);
    Word v = node + 8;
    Shape *shape = &b->shape[n];
    QueueQuad *quad = &q->out.quads[n];
    float scale = 1;
    Word key = (selector << 16) ^ palette ^ mode;
    if (kind > 2) {
        ++q->out.missing;
        return;
    }
    float x0 = 100000, y0 = 100000, x1 = -100000, y1 = -100000;
    for (int j = 0; j < 4; ++j) {
        Word p = v + j * 16;
        if (kind == 2) {
            shape->x[j] = h(s, v + ((j == 1 || j == 2) ? 16 : 0)) - 160;
            shape->y[j] = h(s, v + 2 + (j >= 2 ? 16 : 0)) - 120;
        } else {
            int z = h(s, p + 4);
            if (z <= 0) return;
            scale = 256.f / z;
            shape->x[j] = h(s, p) * scale;
            shape->y[j] = h(s, p + 2) * scale;
        }
        float x = shape->x[j], y = shape->y[j];
        x0 = fminf(x, x0);
        y0 = fminf(y, y0);
        x1 = fmaxf(x, x1);
        y1 = fmaxf(y, y1);
    }
    if (x0 >= 160 || x1 <= -160 || y0 >= 120 || y1 <= -120) return;
    Image *img = kind == 1 ? NULL : resolve(q, s, slot, palette);
    if (kind != 1 && !img) {
        ++q->out.missing;
        return;
    }
    for (int j = 0; j < 4; ++j) {
        Word p = v + j * 16;
        QueueVertex *out = &quad->vertex[j];
        out->tint = tint(s, (kind == 2 ? v : p) + 12, kind, mode, brightness);
        if (kind == 1) {
            out->u = out->v = 0.5f / QUEUE_SIDE;
            continue;
        }
        float u = h(s, p + 8) / 32.f + 0.5f, t = h(s, p + 10) / 32.f + 0.5f;
        if (kind == 2) {
            u = h(s, v + 40) + (shape->x[j] - shape->x[0]) * h(s, v + 56);
            t = h(s, v + 42) + (shape->y[j] - shape->y[0]) * h(s, v + 58);
        } else
            key = key * 16777619u ^ word_at(s, p + 8);
        out->u = coord(img->x, img->w, u);
        out->v = coord(img->y, img->h, t);
    }
    if (kind == 0 || (kind == 2 && bucket >= 900))
        motion(q, b, a, key, kind == 0 && !tiles ? slot : SLOTS, scale);
    ++b->count;
}

void queue_sample(Queue *q, Stage *stage)
{
    Machine *s = &stage->machine;
    q->current ^= 1;
    Sample *b = &q->sample[q->current], *a = &q->sample[q->current ^ 1];
    memset(b, 0, sizeof(*b));
    memset(q->images, 0, sizeof(q->images));
    memset(q->dx, 0, sizeof(q->dx));
    memset(q->dy, 0, sizeof(q->dy));
    q->atlas[0] = 0xffffffff;
    q->left = q->height = 1;
    q->top = 0;
    q->out.textures = q->out.missing = q->out.interpolated = 0;
    anchors(s, b);
    q->out.cut = !a->visible || !b->visible || a->stage != b->stage || a->objects != b->objects ||
                 fabsf(b->camera_x - a->camera_x) > 128 || fabsf(b->camera_y - a->camera_y) > 128;
    unsigned brightness = stage->mode == CAMPAIGN_REFERENCE ? 128 : half_at(s, 0x800c1f80);
    unsigned seen = 0;
    for (int k = 1023; k >= 0; --k) {
        for (Word node = word_at(s, 0x802d0e40 + k * 0x58); node; node = word_at(s, node)) {
            if (++seen >= QUEUE_LIMIT) machine_fail(s, "draw queue", node);
            emit(q, s, node, k, brightness);
        }
    }
    q->out.count = b->count;
    q->out.rows = (unsigned)(q->top + q->height);
}

const QueueView *queue_present(Queue *q, double alpha)
{
    const Sample *b = &q->sample[q->current];
    float k = (float)(1 - alpha);
    for (unsigned i = 0; i < b->count; ++i)
        for (int j = 0; j < 4; ++j) {
            QueueVertex *v = &q->out.quads[i].vertex[j];
            v->x = b->shape[i].x[j] + k * q->dx[i][j];
            v->y = b->shape[i].y[j] + k * q->dy[i][j];
        }
    return &q->out;
}
