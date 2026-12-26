/* Host consumer of the engine's draw_emit_buckets input. The scene, layer,
 * sprite, rope, shadow, HUD, menu and glyph producers own the draw order.
 * See src/n64/resident/render/{draw_nodes,upload_drain,draw_buckets}.c. */
#include "guest.h"
#include "queue.h"
#include "scenery.h"
#include <math.h>
#include <stdlib.h>

enum { SLOTS = 0x48c, HASH = 2048 };
typedef struct {
    Word id;
    int x, y, w, h;
    const Glyph *glyph;                 /* NULL if it isn't a letter to draw anew */
    int fine_x, fine_y, fine_w, fine_h; /* where the new one is */
} Image;
typedef struct {
    float at[3];
    Word actor, base;
} Anchor;
/* On the console's screen, to find a face again, and in view space. */
typedef struct {
    Word key;
    unsigned next;
    float x[4], y[4], at[4][3];
} Shape;
typedef struct {
    unsigned first[HASH], count;
    Shape shape[QUEUE_LIMIT];
    Anchor anchors[SLOTS];
    View view;
    int stage;
    Word objects;
    bool visible;
} Sample;
struct Queue {
    QueueView out;
    Word *atlas;
    Image images[HASH];
    int left, top, height;
    Sample sample[2];
    unsigned current;
    float moved[QUEUE_LIMIT][4][3]; /* back to where each corner was one step ago */
    float zoomed;                   /* and the focal length */
    float lean, leaned;             /* of the camera to its right, now and one step ago */
    float speed, goal;
    bool edges; /* bars move out, except over the inventory */
    unsigned held, mark[2];
    bool leans[QUEUE_LIMIT];        /* whether a quad is in the world and not on the screen or in the sky */
    QueueLook look;
    Scenery scenery;
    Letters *letters;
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
    q->look.half_width = 160;
    return q;
}

void queue_close(Queue *q)
{
    if (q) {
        letters_close(q->letters);
        free(q->atlas);
        free(q);
    }
}

static int h(Machine *s, Word a)
{
    return (int16_t)half_at(s, a);
}

/* game_frame_loop installs the transform of the camera and
 * actor_update_and_draw_list copies it before it draws. */
static View view(Machine *s)
{
    View v;
    for (Word i = 0; i < 9; ++i) v.turn[i / 3][i % 3] = h(s, 0x802c0f58 + 2 * i) / 4096.f;
    for (Word i = 0; i < 3; ++i) v.move[i] = (Signed)word_at(s, 0x802c0f6c + 4 * i);
    v.focal = (Signed)word_at(s, 0x800bf304);
    if (v.focal < 1) machine_fail(s, "focal length", word_at(s, 0x800bf304));
    return v;
}

/* Where a still point of the scenery was one step ago. */
static void still(const View *before, const View *now, const float at[3], float out[3])
{
    float world[3];
    for (int j = 0; j < 3; ++j) {
        world[j] = -now->move[j];
        for (int i = 0; i < 3; ++i) world[j] += now->turn[i][j] * at[i];
    }
    view_turn(before, world, out);
}

static Word rgba(Word c)
{
    Word r = c >> 11, g = (c >> 6) & 31, b = (c >> 1) & 31;
    return ((c & 1) ? 0xff000000u : 0) | (r * 255 / 31) | ((g * 255 / 31) << 8) | ((b * 255 / 31) << 16);
}

/* A free place of the atlas. */
static bool place(Queue *q, int w, int height, int *x, int *y)
{
    if (q->left + w > QUEUE_SIDE) {
        q->top += q->height;
        q->left = q->height = 0;
    }
    if (w > QUEUE_SIDE || q->top + height > QUEUE_SIDE) return false;
    *x = q->left;
    *y = q->top;
    q->left += w;
    if (height > q->height) q->height = height;
    return true;
}

/* The same letter in full resolution. Without a place for it the bitmap
 * stays. */
static void redraw(Queue *q, Machine *s, Image *img, Word slot, const Drawing *shown, const Word colors[256])
{
    if (!q->letters) q->letters = letters_open(stage_of(s)->clean);
    const Glyph *g = letters_find(q->letters, slot, shown);
    if (!g) return;
    const Letter a = letter_of(g, q->look.text, colors, q->look.scale);
    const uint32_t *pixels = q->look.letters.draw(q->look.letters.context, &a);
    if (!pixels || !place(q, a.width, a.height, &img->fine_x, &img->fine_y)) return;
    for (int y = 0; y < a.height; ++y)
        memcpy(&q->atlas[(img->fine_y + y) * QUEUE_SIDE + img->fine_x], pixels + y * a.width, (size_t)a.width * sizeof(Word));
    img->fine_w = a.width;
    img->fine_h = a.height;
    img->glyph = g;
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
    int left, top;
    if (!place(q, w, height, &left, &top)) return NULL;
    *img = (Image){.id = id, .x = left, .y = top, .w = w, .h = height};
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
    if (q->look.text != TEXT_ORIGINAL) {
        const Drawing shown = {src, (uint16_t)w, (uint16_t)w, (uint16_t)height, !ci8};
        redraw(q, s, img, slot, &shown, pal);
    }
    return img;
}

/* Put the new letter where the bitmap is, with the room around it. Its pixels
 * are those of the window: move it to the nearest whole one. A letter that a
 * panel cuts off stays cut there. */
static void letter(Queue *q, const Image *img, Shape *shape, SceneQuad *quad)
{
    const float scale = q->look.scale, reach = q->look.half_width;
    const float x0 = shape->at[0][0], x1 = shape->at[1][0], y0 = shape->at[0][1], y1 = shape->at[3][1];
    const float u0 = quad->corner[0].u - (float)img->x, u1 = quad->corner[1].u - (float)img->x;
    const float v0 = quad->corner[0].v - (float)img->y, v1 = quad->corner[3].v - (float)img->y;
    if (x1 <= x0 || y1 <= y0 || u1 <= u0 || v1 <= v0) return;
    const float across = (x1 - x0) / (u1 - u0), down = (y1 - y0) / (v1 - v0);
    const float width = img->glyph->width, height = img->glyph->height;
    const float left = u0 > 0.01f ? u0 : -LETTER_ROOM, right = u1 < width - 0.01f ? u1 : width + LETTER_ROOM;
    const float top = v0 > 0.01f ? v0 : -LETTER_ROOM, bottom = v1 < height - 0.01f ? v1 : height + LETTER_ROOM;
    float dx = 0, dy = 0;
    if (fabsf(across - 1) < 0.001f && fabsf(down - 1) < 0.001f) {
        const float x = (x0 - u0 - LETTER_ROOM + reach) * scale, y = (y0 - v0 - LETTER_ROOM + 120) * scale;
        dx = (roundf(x) - x) / scale;
        dy = (roundf(y) - y) / scale;
    }
    for (int j = 0; j < 4; ++j) {
        const float u = j == 1 || j == 2 ? right : left, v = j >= 2 ? bottom : top;
        shape->at[j][0] = x0 + (u - u0) * across + dx;
        shape->at[j][1] = y0 + (v - v0) * down + dy;
        quad->corner[j].u = (float)img->fine_x + (u + LETTER_ROOM) * scale;
        quad->corner[j].v = (float)img->fine_y + (v + LETTER_ROOM) * scale;
    }
    quad->left = (uint16_t)img->fine_x;
    quad->top = (uint16_t)img->fine_y;
    quad->right = (uint16_t)(img->fine_x + img->fine_w - 1);
    quad->bottom = (uint16_t)(img->fine_y + img->fine_h - 1);
    quad->fine = 1;
}

static unsigned shade(unsigned c, unsigned scale)
{
    unsigned value = c * scale / 128;
    return value > 255 ? 255 : value;
}

/* draw_state turns the mode of a node into the RDP's render mode. Only two
 * of them blend by the alpha of the corners, one as usual and one by adding
 * to the frame (0x005A4340: color times alpha plus memory times one). The
 * others write what the texture covers. MODE_HARD also turns filtering off. */
enum { MODE_BLEND = 0x404240, MODE_LIGHT = 0x484340, MODE_HARD = 0xc087008 };

/* The combiners multiply texel and vertex color as they are. What doubles
 * them on the way is in the game's own code (draw_brighten_quad_rgb). The
 * brightness of fades belongs to draw_emit_buckets, which this replaces. */
static Word tint(Machine *s, Word a, Word mode, unsigned brightness)
{
    unsigned alpha = mode == MODE_BLEND || mode == MODE_LIGHT ? byte_at(s, a + 3) : 255;
    return shade(byte_at(s, a), brightness) | (shade(byte_at(s, a + 1), brightness) << 8) |
           (shade(byte_at(s, a + 2), brightness) << 16) | (alpha << 24);
}

static void anchors(Machine *s, Sample *b)
{
    b->stage = stage_of(s)->host.state.stage;
    b->visible = word_at(s, 0x802e73dc) != 0;
    b->objects = word_at(s, 0x80111ff8);
    b->view = view(s);
    unsigned count = 0;
    for (Word a = word_at(s, 0x80111c98); a; a = word_at(s, a)) {
        if (++count > 256) machine_fail(s, "actor chain", a);
        Word slot = half_at(s, a + 0x9c);
        if (slot >= SLOTS || !(word_at(s, a + 0x64) & 2) || !word_at(s, a + 0x7c)) continue;
        /* The saved position is the drawn one. */
        float world[3];
        for (Word i = 0; i < 3; ++i) world[i] = (Signed)word_at(s, a + 0x38 + 4 * i) >> 8;
        view_turn(&b->view, world, b->anchors[slot].at);
        b->anchors[slot].actor = a;
        b->anchors[slot].base = word_at(s, a + 0x98);
    }
}

static uint16_t inside(int origin, int size, int texel)
{
    return (uint16_t)(origin + (texel < 0 ? 0 : texel >= size ? size - 1 : texel));
}

/* Match faces by tile and texture coordinates, then proximity. Insertion
 * order and count change as the camera passes an edge. Scenery is looked
 * for where it was if it stands still, and taken to stand still if it is
 * new or was cut differently. For animation bands move the whole current
 * pose by the actor's displacement instead of stretching the previous pose
 * into it. Never interpolate a bucket key. */
static void motion(Queue *q, Sample *b, Sample *a, Word key, Word actor, bool scenery)
{
    unsigned n = b->count, hash = (key ^ (key >> 16)) % HASH;
    Shape *shape = &b->shape[n];
    shape->key = key;
    shape->next = b->first[hash];
    b->first[hash] = n + 1;
    if (q->out.cut) return;
    if (actor < SLOTS && b->anchors[actor].actor) {
        Anchor *from = &a->anchors[actor], *to = &b->anchors[actor];
        if (from->actor != to->actor || from->base != to->base) return;
        float d[3], scale = b->view.focal / shape->at[0][2];
        for (int k = 0; k < 3; ++k) d[k] = from->at[k] - to->at[k];
        if (fabsf(d[0] * scale) > 64 || fabsf(d[1] * scale) > 64) return;
        for (int j = 0; j < 4; ++j) memcpy(q->moved[n][j], d, sizeof(d));
    } else {
        Shape *best = NULL;
        float bound = 48, was[4][3], x[4], y[4];
        for (int j = 0; j < 4; ++j) {
            memcpy(was[j], shape->at[j], sizeof(was[j]));
            if (scenery) still(&a->view, &b->view, shape->at[j], was[j]);
            if (was[j][2] < 1) was[j][2] = 1;
            x[j] = was[j][0] * a->view.focal / was[j][2];
            y[j] = was[j][1] * a->view.focal / was[j][2];
        }
        for (unsigned i = a->first[hash]; i; i = a->shape[i - 1].next) {
            Shape *p = &a->shape[i - 1];
            if (p->key != key) continue;
            float distance = 0;
            for (int j = 0; j < 4; ++j)
                distance = fmaxf(distance, fabsf(x[j] - p->x[j]) + fabsf(y[j] - p->y[j]));
            if (distance < bound) {
                best = p;
                bound = distance;
            }
        }
        if (!best && !scenery) return;
        for (int j = 0; j < 4; ++j)
            for (int k = 0; k < 3; ++k) q->moved[n][j][k] = (best ? best->at[j][k] : was[j][k]) - shape->at[j][k];
    }
    ++q->out.interpolated;
}

/* The part of a texture that bind_texture loads. Reads outside of it give
 * its nearest texel. */
static void bounds(Machine *s, Word node, Word kind, Word tiles, const Image *img, SceneQuad *quad)
{
    int left, top, right, bottom;
    if (kind == 2) {
        left = h(s, node + 16), top = h(s, node + 18);
        right = h(s, node + 32) - 1, bottom = h(s, node + 34) - 1;
    } else if (tiles) {
        Word tile = tiles + (Word)h(s, node + 0x4a) * 8 - 0x3ffc;
        top = (int)byte_at(s, tile + 4), left = (int)byte_at(s, tile + 5);
        bottom = (int)byte_at(s, tile + 6), right = (int)byte_at(s, tile + 7);
    } else {
        left = top = 256, right = bottom = 0;
        for (Word p = node + 16; p < node + 0x48; p += 16) {
            int u = h(s, p) >> 5, v = h(s, p + 2) >> 5;
            if (u < left) left = u;
            if (u > right) right = u;
            if (v < top) top = v;
            if (v > bottom) bottom = v;
        }
    }
    quad->left = inside(img->x, img->w, left);
    quad->right = inside(img->x, img->w, right);
    quad->top = inside(img->y, img->h, top);
    quad->bottom = inside(img->y, img->h, bottom);
}

/* Find a place in a wider picture for what the game puts on its screen of
 * 320 x 240. Returns how far a bar moved. */
static float widen(Queue *q, Shape *shape, Word kind, Word texture, float x0, float x1, float y1)
{
    const float more = q->look.half_width - 160;
    if (kind == 1 && (x0 <= -159 || x1 >= 159)) {
        /* Fades and flashes reach from edge to edge. The water of a flood
         * starts at a place in the world and reaches to an edge. */
        for (int j = 0; j < 4; ++j) {
            float *x = &shape->at[j][0];
            if (*x <= -159) *x -= more;
            else if (*x >= 159) *x += more;
            else *x -= q->lean * more / fmaxf(q->scenery.room, 1);
        }
        return 0;
    }
    /* The bars of gameplay_hud.c: frames 0x12 to 0x16, the digit for the
     * lives and the untextured fills between them. */
    const bool frame = kind == 2 && ((texture >= 0x12 && texture <= 0x16) || (texture >= 0x35c && texture <= 0x365));
    if (!q->edges || y1 > -80 || x1 - x0 > 130 || !(frame || kind == 1)) return 0;
    const float move = x0 < 20 ? -more : more;
    for (int j = 0; j < 4; ++j) shape->at[j][0] += move;
    return move;
}

static void emit(Queue *q, Machine *s, Word node, unsigned bucket, unsigned brightness)
{
    Sample *b = &q->sample[q->current], *a = &q->sample[q->current ^ 1];
    unsigned n = b->count;
    Word kind = half_at(s, node + 0x48), selector = half_at(s, node + 0x4a),
         palette = half_at(s, node + 0x4c);
    Word mode = word_at(s, node + 0x50), tiles = kind == 0 ? word_at(s, node + 4) : 0, slot = selector;
    if (tiles) slot = half_at(s, tiles + (Word)(int16_t)selector * 8 - 0x3ffc + 2);
    Word v = node + 8;
    Shape *shape = &b->shape[n];
    SceneQuad *quad = &q->out.quads[n];
    Word key = (selector << 16) ^ palette ^ mode;
    if (kind > 2 || n == QUEUE_LIMIT) {
        ++q->out.missing;
        return;
    }
    float x0 = 100000, y0 = 100000, x1 = -100000, y1 = -100000;
    bool screen = true; /* bars, words and pictures are placed at the focal length */
    for (int j = 0; j < 4; ++j) {
        Word p = v + (Word)j * 16;
        float *at = shape->at[j];
        if (kind == 2) {
            at[0] = h(s, v + ((j == 1 || j == 2) ? 16 : 0)) - 160;
            at[1] = h(s, v + 2 + (j >= 2 ? 16 : 0)) - 120;
            at[2] = b->view.focal;
        } else {
            for (Word k = 0; k < 3; ++k) at[k] = h(s, p + 2 * k);
            if (at[2] <= 0) return;
        }
        screen &= at[2] == b->view.focal;
    }
    /* A fighter can stand right at that distance. */
    screen &= !tiles && !(kind == 0 && slot < SLOTS && b->anchors[slot].actor);
    q->leans[n] = !screen && !(kind == 2 && bucket >= 900);
    for (int j = 0; j < 4; ++j) {
        const float *at = shape->at[j], x = shape->x[j] = at[0] * b->view.focal / at[2],
                    y = shape->y[j] = at[1] * b->view.focal / at[2];
        x0 = fminf(x, x0);
        y0 = fminf(y, y0);
        x1 = fmaxf(x, x1);
        y1 = fmaxf(y, y1);
    }
    if (q->look.local && !stage_of(s)->host.state.inventory && screen && y1 <= -80 && x1 - x0 <= 130 &&
        (kind == 1 || (kind == 2 && ((selector >= 0x12 && selector <= 0x16) || (selector >= 0x35c && selector <= 0x365)))))
        return;
    if (screen && q->look.half_width > 160) {
        const float move = widen(q, shape, kind, selector, x0, x1, y1);
        x0 += move, x1 += move;
        /* Panels have pieces that the console's screen cuts. */
        if (kind == 2 && bucket < 900 && move == 0) {
            if (x0 >= 160 || x1 <= -160) return;
            for (int j = 0; j < 4; ++j)
                shape->x[j] = shape->at[j][0] = fmaxf(-160, fminf(160, shape->at[j][0]));
        }
    }
    if (q->leans[n]) {
        /* Not further than its nearest corner moves. */
        float most = 0;
        for (int j = 0; j < 4; ++j) most = fmaxf(most, fabsf(q->lean) * b->view.focal / shape->at[j][2]);
        if (q->lean > 0) x0 -= most;
        else x1 += most;
    }
    if (x0 >= q->look.half_width || x1 <= -q->look.half_width || y0 >= 120 || y1 <= -120) return;
    Image *img = kind == 1 ? NULL : resolve(q, s, slot, palette);
    if (kind != 1 && !img) {
        ++q->out.missing;
        return;
    }
    const bool hard = kind == 2 || mode == MODE_HARD;
    quad->texture = kind == 1 ? SCENE_PLAIN : hard ? SCENE_HARD : SCENE_SOFT;
    quad->light = mode == MODE_LIGHT;
    quad->fine = 0;
    if (img) bounds(s, node, kind, tiles, img, quad);
    for (int j = 0; j < 4; ++j) {
        Word p = v + (Word)j * 16;
        SceneCorner *out = &quad->corner[j];
        out->tint = tint(s, (kind == 2 ? v : p) + 12, mode, brightness);
        out->u = out->v = 0;
        if (kind == 1) continue;
        /* The console takes texel n for n up to n + 1 where it doesn't
         * filter, and blends around n where it does. */
        float u = h(s, p + 8) / 32.f + (hard ? 0 : 0.5f), t = h(s, p + 10) / 32.f + (hard ? 0 : 0.5f);
        if (kind == 2) {
            u = h(s, v + 40) + (shape->x[j] - (h(s, v) - 160)) * h(s, v + 56);
            t = h(s, v + 42) + (shape->y[j] - shape->y[0]) * h(s, v + 58);
        } else
            key = key * 16777619u ^ word_at(s, p + 8);
        out->u = img->x + u;
        out->v = img->y + t;
    }
    /* The console's microcode (F3DLX.Rej, clip ratio 4) doesn't cut triangles.
     * It drops those that reach beyond four screens. Here one of the pair
     * shrinks to a line. */
    bool beyond[4];
    for (int j = 0; j < 4; ++j) beyond[j] = kind != 2 && (fabsf(shape->x[j]) > 640 || fabsf(shape->y[j]) > 480);
    if (beyond[1] || beyond[3] || (beyond[0] && beyond[2])) return;
    if (kind == 2 && img->glyph) letter(q, img, shape, quad);
    /* Only for faces that stay: a dropped one's place is used again. */
    if (kind == 0 || (kind == 2 && bucket >= 900)) motion(q, b, a, key, kind == 0 && !tiles ? slot : SLOTS, tiles != 0);
    if (screen)
        for (int j = 0; j < 4; ++j) q->moved[n][j][2] = q->zoomed;
    for (int j = 0; j < 4; j += 2)
        if (beyond[j]) {
            memcpy(shape->at[j], shape->at[1], sizeof(shape->at[j]));
            memcpy(q->moved[n][j], q->moved[n][1], sizeof(q->moved[n][j]));
        }
    if (q->look.local && !tiles && !kind && slot < SLOTS && b->anchors[slot].actor) {
        if (b->anchors[slot].actor == word_at(s, 0x2e73dc)) q->mark[0] = n + 1;
        if (b->anchors[slot].actor == word_at(s, 0x2e83dc)) q->mark[1] = n + 1;
    }
    ++b->count;
}

/* The same for a face that scenery_walk found. */
static void emit_face(Queue *q, Machine *s, const Face *f, unsigned brightness)
{
    Sample *b = &q->sample[q->current];
    const unsigned n = b->count;
    SceneQuad *quad = &q->out.quads[n];
    Word slot = f->texture;
    int left = 0, top = 0, right = 511, bottom = 511;
    if (f->tiles) {
        const Word tile = f->tiles + (Word)(int16_t)slot * 8 - 0x3ffc;
        slot = half_at(s, tile + 2);
        top = (int)byte_at(s, tile + 4), left = (int)byte_at(s, tile + 5);
        bottom = (int)byte_at(s, tile + 6), right = (int)byte_at(s, tile + 7);
    }
    const Image *img = resolve(q, s, slot, f->palette);
    if (!img || n == QUEUE_LIMIT) {
        ++q->out.missing;
        return;
    }
    const bool blends = f->mode == MODE_BLEND || f->mode == MODE_LIGHT;
    const float middle = f->mode == MODE_HARD || f->layer ? 0 : 0.5f, unit = f->layer ? 1 : 1 / 32.f;
    quad->texture = f->mode == MODE_HARD || f->layer ? SCENE_HARD : SCENE_SOFT;
    quad->light = f->mode == MODE_LIGHT;
    quad->fine = 0;
    quad->left = inside(img->x, img->w, left);
    quad->right = inside(img->x, img->w, right);
    quad->top = inside(img->y, img->h, top);
    quad->bottom = inside(img->y, img->h, bottom);
    for (int j = 0; j < 4; ++j) {
        SceneCorner *c = &quad->corner[j];
        c->u = (float)img->x + (float)f->s[j] * unit + middle;
        c->v = (float)img->y + (float)f->t[j] * unit + middle;
        c->tint = shade(f->rgb[j][0], brightness) | shade(f->rgb[j][1], brightness) << 8 |
                  shade(f->rgb[j][2], brightness) << 16 | (blends ? (Word)f->alpha : 255) << 24;
        for (int k = 0; k < 3; ++k) {
            b->shape[n].at[j][k] = f->at[j][k];
            q->moved[n][j][k] = f->was[j][k] - f->at[j][k];
        }
    }
    q->leans[n] = !f->layer;
    q->out.interpolated += !q->out.cut;
    ++b->count;
}

/* Follow like a spring that doesn't swing, and return only after the view
 * didn't need it for a while. */
static void lean(Queue *q, float to)
{
    enum { HOLD = 45 };
    const float pull = 0.1f;
    const bool less = q->goal > 0 ? to >= 0 && to < q->goal : to <= 0 && to > q->goal;
    q->held = less ? q->held + 1 : 0;
    if (!less || q->held > HOLD || q->out.cut) q->goal = to;
    if (q->out.cut) {
        q->lean = q->leaned = to;
        q->speed = 0;
        return;
    }
    q->leaned = q->lean;
    q->speed += pull * (pull * (q->goal - q->lean) - 2 * q->speed);
    q->lean += q->speed;
}

void queue_sample(Queue *q, Stage *stage)
{
    Machine *s = &stage->machine;
    q->current ^= 1;
    Sample *b = &q->sample[q->current], *a = &q->sample[q->current ^ 1];
    memset(b, 0, sizeof(*b));
    memset(q->images, 0, sizeof(q->images));
    memset(q->moved, 0, sizeof(q->moved));
    q->atlas[0] = 0xffffffff;
    q->left = q->height = 1;
    q->top = 0;
    q->out.textures = q->out.missing = q->out.interpolated = 0;
    q->mark[0] = q->mark[1] = 0;
    anchors(s, b);
    q->out.cut = !a->visible || !b->visible || a->stage != b->stage || a->objects != b->objects ||
                 fabsf(b->view.move[0] - a->view.move[0]) > 128 || fabsf(b->view.move[1] - a->view.move[1]) > 128;
    q->zoomed = q->out.cut ? 0 : a->view.focal - b->view.focal;
    unsigned brightness = stage->mode == CAMPAIGN_REFERENCE ? 128 : half_at(s, 0x800c1f80);
    q->edges = q->look.edges && !stage->host.state.inventory;
    unsigned seen = 0;
    if (q->look.scenery) {
        scenery_walk(&q->scenery, s, &b->view, q->out.cut ? NULL : &a->view, q->look.half_width);
        lean(q, scenery_lean(&q->scenery, &b->view, q->look.half_width));
    } else
        q->lean = q->leaned = q->speed = q->goal = 0;
    for (int k = BUCKETS - 1; k >= 0; --k) {
        unsigned at = q->look.scenery ? q->scenery.first[k] : 0;
        for (Word node = word_at(s, 0x802d0e40 + k * 0x58); node; node = word_at(s, node)) {
            if (++seen >= NODE_LIMIT) machine_fail(s, "draw queue", node);
            if (q->look.scenery && scenery_owns(s, node, (unsigned)k)) continue;
            while (at && q->scenery.face[at - 1].time > node) {
                emit_face(q, s, &q->scenery.face[at - 1], brightness);
                at = q->scenery.face[at - 1].next;
            }
            emit(q, s, node, k, brightness);
        }
        for (; at; at = q->scenery.face[at - 1].next) emit_face(q, s, &q->scenery.face[at - 1], brightness);
    }
    q->out.count = b->count;
    q->out.rows = (unsigned)(q->top + q->height);
}

bool queue_looks_equal(const QueueLook *a, const QueueLook *b)
{
    return a->half_width == b->half_width && a->scenery == b->scenery && a->local == b->local && a->edges == b->edges && a->text == b->text &&
           a->scale == b->scale && a->letters.draw == b->letters.draw && a->letters.context == b->letters.context;
}

void queue_look(Queue *q, QueueLook look)
{
    /* Letters of fewer than two pixels to a texel would only blur them. */
    if (!look.letters.draw || look.scale < 2) look.text = TEXT_ORIGINAL;
    q->look = look;
}

const QueueView *queue_present(Queue *q, double alpha)
{
    const Sample *b = &q->sample[q->current];
    float k = (float)(1 - alpha);
    q->out.focal = b->view.focal + k * q->zoomed;
    q->out.half_width = q->look.half_width;
    const float lean = q->lean + k * (q->leaned - q->lean);
    for (unsigned i = 0; i < b->count; ++i)
        for (int j = 0; j < 4; ++j) {
            SceneCorner *c = &q->out.quads[i].corner[j];
            const float *at = b->shape[i].at[j], *back = q->moved[i][j];
            c->x = at[0] + k * back[0] - (q->leans[i] ? lean : 0);
            c->y = at[1] + k * back[1];
            c->z = at[2] + k * back[2];
        }
    for (unsigned side = 0; side < 2; side++) {
        q->out.mark[side].shown = q->mark[side] != 0;
        if (!q->mark[side]) continue;
        q->out.mark[side].index = q->mark[side] - 1;
        const SceneQuad *face = &q->out.quads[q->mark[side] - 1];
        float x = 0, y = 120;
        for (unsigned k = 0; k < 4; k++) {
            const SceneCorner *c = face->corner + k;
            x += c->x * q->out.focal / c->z;
            y = fminf(y, c->y * q->out.focal / c->z);
        }
        q->out.mark[side].x = x / 4;
        q->out.mark[side].y = y;
    }
    return &q->out;
}
