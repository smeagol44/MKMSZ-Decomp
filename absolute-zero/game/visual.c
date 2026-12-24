/* Read-only snapshots. Simulation owns every pointer, link and animation
 * phase. Interpolation moves the camera and surviving actors, never scripts. */
#include "visual.h"
#include "guest.h"
#include "image.h"
#include <stdlib.h>
#include <math.h>

typedef struct {
    Word actor, base;
    float x, y, z, ground, sx, sy;
    int dx, dy;
    SpriteView sprite;
} Item;
typedef struct {
    ScenePose objects[SCENE_OBJECTS];
    int layer_x[LAYER_COUNT], layer_y[LAYER_COUNT];
    Item list[SPRITE_LIMIT];
    int x, y, z;
    unsigned count;
    bool visible;
} Sample;
typedef struct {
    Word image, palette;
    int w, h;
    uint32_t pixels[MAX_SIDE * MAX_SIDE];
} Slot;
struct Visual {
    Queue *queue;
    FighterMedia media[3];
    Sample previous, current;
    StageView out;
    ScenePose poses[SCENE_OBJECTS];
    Slot slots[SPRITE_LIMIT];
};

void visual_close(Visual *v)
{
    if (v) {
        queue_close(v->queue);
        for (int i = 0; i < 3; i++)
            media_close(&v->media[i]);
        free(v);
    }
}
Visual *visual_open(Stage *s)
{
    Visual *v = calloc(1, sizeof(*v));
    if (!v) return NULL;
    v->out.state = stage_state(s);
    if (s->mode != TEMPLE_REGRESSION) {
        v->queue = queue_open();
        if (!v->queue) {
            visual_close(v);
            return NULL;
        }
        return v;
    }
    if (!temple_load(&v->media[0], s->rom) ||
        !media_images(&v->media[0], s->rom + 0x748920, 0x459e0, 0x14ac) ||
        !media_images(&v->media[1], s->rom + 0x6dd470, 0x22bf0, 0x608) ||
        !media_images(&v->media[2], s->rom + 0x700060, 0xb510, 0x1e4)) {
        visual_close(v);
        return NULL;
    }
    return v;
}

/* The small pickup and effect images use different codecs. Bounded forms
 * of 8000339C (signed runs) and 80003428 (overlapping ring copies). */
static int unpack(const uint8_t *p, int size, uint8_t *out, int capacity)
{
    int at = 4, n = 0, tag = p[3] & 63;
    if (tag == 2) {
        while (at < size) {
            int code = (int8_t)p[at++], len = abs(code) + 1;
            if (len > capacity - n || (code < 0 ? 1 : len) > size - at) return 0;
            if (code < 0)
                memset(out + n, p[at++], len);
            else {
                memcpy(out + n, p + at, len);
                at += len;
            }
            n += len;
        }
        return n;
    }
    if (tag != 4 || size < 9) return 0;
    uint8_t ring[1024] = {0};
    int flag = 8, bit = 0x80;
    Word offset = p[4] | p[5] << 8 | p[6] << 16 | (Word)p[7] << 24;
    if (offset > (Word)size - 4) return 0;
    at += (int)offset;
    while (flag < size && at < size) {
        if (p[flag] & bit) {
            if (n >= capacity) return 0;
            ring[(n + 1) & 1023] = p[at];
            out[n++] = p[at++];
        } else {
            if (size - at < 2) return 0;
            int index = be16(p + at) >> 6, length = (p[at + 1] & 63) + 2;
            if (!index) return n;
            at += 2;
            if (length > capacity - n) return 0;
            for (int j = 0; j < length; j++) {
                uint8_t value = ring[(index + j) & 1023];
                ring[(n + 1) & 1023] = value;
                out[n++] = value;
            }
        }
        bit >>= 1;
        if (!bit) {
            bit = 128;
            ++flag;
        }
    }
    return 0;
}

static bool decode(Machine *s, Visual *v, Slot *slot, SpriteView *sprite)
{
    int w = sprite->w, h = sprite->h;
    Word pix = sprite->image, pal = sprite->palette;
    if (!pix || w <= 0 || h <= 0 || w > MAX_SIDE || h > MAX_SIDE) return false;
    if (slot->image == pix && slot->palette == pal && slot->w == w && slot->h == h) return true;
    slot->image = 0;
    /* Low keys name fixed textures. Guest image pointers are in KSEG0. */
    const uint8_t *fixed = temple_pickup(v->media[0].temple, pix, w, h);
    if (!fixed && pix < 0x80000000u) return false;
    const uint8_t *data = fixed ? NULL : span(s, pix, 12);
    uint32_t colors[256];
    for (int i = 0; i < 256; i++) {
        Word c = pal ? half_at(s, pal + i * 2) : 0;
        colors[i] = i ? (pal ? color((uint16_t)c) : 0x00c1bc92u) | 0xff000000u : 0;
    }
    if (fixed) {
        int pitch = (w + 3) & ~3;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                slot->pixels[y * w + x] = colors[fixed[y * pitch + x]];
    } else if (big32(data) == 0x05000000) {
        int i = 0;
        const int ids[] = {0x87, 0x89, 0x8a};
        for (; i < 3; i++) {
            Word base = stage_of(s)->host.file_address[ids[i]];
            FighterMedia *bank = &v->media[i];
            if (!base || pix - base >= bank->size) continue;
            bank->bound_colors = colors;
            bool ok = media_frame(bank, pix - base, w, h, slot->pixels);
            bank->bound_colors = NULL;
            if (!ok) return false;
            break;
        }
        if (i == 3) return false;
    } else {
        int size = data[0] | data[1] << 8 | data[2] << 16;
        if (size < 4 || size > 65536) return false;
        uint8_t temp[MAX_SIDE * MAX_SIDE];
        int n = unpack(span(s, pix, size), size, temp, sizeof(temp));
        int pitch = (w + 3) & ~3;
        if (n < w * h) return false;
        if (n < pitch * h) pitch = w;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                slot->pixels[y * w + x] = colors[temp[y * pitch + x]];
    }
    ++v->out.decoded;
    slot->image = pix;
    slot->palette = pal;
    slot->w = w;
    slot->h = h;
    return true;
}

static void capture_actor(Machine *s, Visual *v, Word a)
{
    Sample *b = &v->current;
    if (b->count == SPRITE_LIMIT) {
        ++v->out.misses;
        return;
    }
    Word base = word_at(s, a + 0x98);
    Item q = {0};
    SpriteView *p = &q.sprite;
    q.actor = a;
    q.base = base;
    if (half_at(s, a + 8) == 2 && base) {
        Word count = word_at(s, base + 12);
        if (!count || count > 256) return;
        q.x = (Signed)word_at(s, base) + (int16_t)half_at(s, base + 56);
        q.y = (Signed)word_at(s, base + 4) + (int16_t)half_at(s, base + 58);
        q.z = (Signed)word_at(s, base + 8);
        p->h = (int16_t)half_at(s, base + 58 + (count - 1) * 8) - (int16_t)half_at(s, base + 58);
        p->w = 5;
        p->rope = true;
        q.sx = 1;
        q.sy = 0.5f;
    } else {
        Word flags = word_at(s, a + 0x64), render = half_at(s, a + 0x8c), bounds = word_at(s, a + 0x7c);
        if ((flags & 0x22) != 2 || (render & 0x280) || !bounds) return;
        p->w = (int)half_at(s, a + 0x6e);
        p->h = (int)half_at(s, a + 0x70);
        if (!p->w || !p->h) return;
        q.x = (Signed)word_at(s, a + 0x2c) / 256.f;
        q.y = (Signed)word_at(s, a + 0x30) / 256.f;
        q.z = (Signed)word_at(s, a + 0x34) / 256.f;
        q.ground = (Signed)word_at(s, a + 12) / 256.f;
        if (fabsf(q.x - b->x) > 1152 || fabsf(q.y - b->y) > 900) return;
        q.sx = half_at(s, a + 0x88) / 256.f;
        q.sy = half_at(s, a + 0x8a) / 256.f;
        q.dx = (int16_t)half_at(s, bounds + 12) + (Signed)word_at(s, a + 0x50);
        q.dy = (int16_t)half_at(s, bounds + 14) + (Signed)word_at(s, a + 0x54) + (Signed)word_at(s, a + 0xd8);
        p->image = word_at(s, bounds);
        p->flip_x = !!(render & 16);
        p->flip_y = !!(render & 32);
        Word handle = half_at(s, a + 0x9e);
        if (handle < 0x240) {
            Word index = half_at(s, 0x80290a00 + handle * 8);
            if (index < 0x240) p->palette = word_at(s, 0x800b7a50 + 8 * index);
        }
        p->shadow = p->image && word_at(s, p->image) == 0x05000000 && p->h >= 60;
        if (base && p->image == base && base == stage_of(s)->host.file_address[0x60]) p->image = half_at(s, a + 0x68);
        Slot *slot = &v->slots[b->count];
        if (!decode(s, v, slot, p)) {
            ++v->out.misses;
            return;
        }
        p->rgba = slot->pixels;
    }
    b->list[b->count++] = q;
}

void visual_look(Visual *v, QueueLook look)
{
    if (v->queue) queue_look(v->queue, look);
}

bool visual_sample(Visual *v, Stage *stage)
{
    Machine *s = &stage->machine;
    if (setjmp(s->trap)) return false;
    if (v->queue) {
        queue_sample(v->queue, stage);
        const QueueView *sample = queue_present(v->queue, 1);
        v->out.decoded += sample->textures;
        v->out.misses += sample->missing;
        return true;
    }
    v->previous = v->current;
    Sample *b = &v->current;
    b->count = 0;
    Word objects = word_at(s, 0x80111ff8);
    b->visible = objects && word_at(s, 0x802e73dc) && !stage_of(s)->host.state.stage;
    if (!b->visible) return true;
    b->x = (Signed)word_at(s, 0x80111e44) >> 8;
    b->y = (Signed)word_at(s, 0x80111e48) >> 8;
    b->z = (Signed)word_at(s, 0x80111e4c) >> 8;
    Word table = word_at(s, 0x80111ea8);
    if (table)
        for (int i = 0; i < LAYER_COUNT; i++) {
            Word layer = table + word_at(s, table + 4 * i);
            b->layer_x[i] = (Signed)word_at(s, layer);
            b->layer_y[i] = (Signed)word_at(s, layer + 4);
        }
    for (int i = 0; i < SCENE_OBJECTS; i++) {
        ScenePose *p = &b->objects[i];
        Word obj = objects + i * 72;
        for (int j = 0; j < 9; j++)
            p->matrix[j] = (int16_t)half_at(s, obj + 24 + j * 2);
        p->x = (Signed)word_at(s, obj + 44);
        p->y = (Signed)word_at(s, obj + 48);
        p->z = (Signed)word_at(s, obj + 52);
        p->visible = word_at(s, obj) != 0;
    }
    int n = 0;
    for (Word a = word_at(s, 0x80111c98); a; a = word_at(s, a)) {
        if (++n > 256) machine_fail(s, "actor list", a);
        capture_actor(s, v, a);
    }
    return true;
}

static float lerp(float a, float b, float k)
{
    return a + (b - a) * k;
}

const StageView *visual_present(Visual *v, double alpha)
{
    Sample *a = &v->previous, *b = &v->current;
    StageView *out = &v->out;
    if (v->queue) {
        out->queue = queue_present(v->queue, alpha);
        out->cut = out->queue->cut;
        out->count = out->queue->count;
        return out;
    }
    out->count = 0;
    out->scene = NULL;
    out->cut = !b->visible || !a->visible || abs(b->x - a->x) > 256 || abs(b->y - a->y) > 256;
    if (!b->visible) return out;
    float k = out->cut ? 1 : (float)alpha;
    float x = lerp(a->x, b->x, k), y = lerp(a->y, b->y, k), z = lerp(a->z, b->z, k);
    for (int i = 0; i < SCENE_OBJECTS; i++) {
        ScenePose *p = &v->poses[i], *u = &a->objects[i];
        *p = b->objects[i];
        if (u->visible && abs(p->y - u->y) < 256) {
            p->x = (int)lerp(u->x, p->x, k);
            p->y = (int)lerp(u->y, p->y, k);
            p->z = (int)lerp(u->z, p->z, k);
        }
    }
    out->scene = temple_camera(v->media[0].temple, x, y, (int)z, v->poses);
    for (int i = 0; i < LAYER_PIECES; i++) {
        Backdrop p = temple_layers(v->media[0].temple)[i];
        p.x -= b->layer_x[p.layer] + 160;
        p.y -= b->layer_y[p.layer] + 120;
        out->layers[i] = p;
    }
    for (unsigned i = 0; i < b->count; i++) {
        Item q = b->list[i];
        for (unsigned j = 0; j < a->count; j++) {
            Item u = a->list[j];
            if (q.actor != u.actor || q.base != u.base || fabsf(u.x - q.x) > 200 || fabsf(u.y - q.y) > 200)
                continue;
            q.x = lerp(u.x, q.x, k);
            q.y = lerp(u.y, q.y, k);
            q.z = lerp(u.z, q.z, k);
            break;
        }
        if (q.z - z < 8) continue;
        float scale = 512.f / (q.z - z);
        SpriteView *p = &out->actors[out->count++];
        *p = q.sprite;
        p->x = ((q.x - x) * .5f - q.dx * q.sx) * scale;
        p->y = ((q.y - y) * .5f - q.dy * q.sy) * scale;
        p->ground = (q.ground - y) * .5f * scale;
        p->width = p->w * q.sx * scale;
        p->height = p->h * q.sy * scale;
    }
    return out;
}
