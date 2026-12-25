/* Private check of the game's words. Every stage runs for a while on random
 * input, the ending with its credits to the end, and each step is drawn with
 * all three kinds of text. What isn't a letter has to be the same quad with
 * the same texels at the same place of the order. A letter has to keep place,
 * colors, fade and blending. Usage: text_looks ROM [steps] */
#include "cartridge.h"
#include "queue.h"
#include "typefaces.h"
#include <byward/machine.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LOOKS = 3 };
static const float SCALE = 4.5f; /* of a window with 1080 lines */

typedef struct {
    unsigned samples, quads, letters, cut, faded, covered, wrong;
    float away, ink[LOOKS];
} Tally;
typedef struct { float x0, y0, x1, y1; } Area;

static Area area_of(const SceneQuad *q)
{
    Area a = {1e9f, 1e9f, -1e9f, -1e9f};
    for (int j = 0; j < 4; ++j) {
        a.x0 = fminf(a.x0, q->corner[j].x);
        a.x1 = fmaxf(a.x1, q->corner[j].x);
        a.y0 = fminf(a.y0, q->corner[j].y);
        a.y1 = fmaxf(a.y1, q->corner[j].y);
    }
    return a;
}

/* What of a picture is ink, in its own texels. */
static Area ink_of(const QueueView *v, const SceneQuad *q)
{
    Area a = {1e9f, 1e9f, -1e9f, -1e9f};
    for (int y = q->top; y <= q->bottom; ++y)
        for (int x = q->left; x <= q->right; ++x)
            if (v->pixels[y * QUEUE_SIDE + x] >> 24 > 127) {
                a.x0 = fminf(a.x0, (float)(x - q->left));
                a.x1 = fmaxf(a.x1, (float)(x - q->left + 1));
                a.y0 = fminf(a.y0, (float)(y - q->top));
                a.y1 = fmaxf(a.y1, (float)(y - q->top + 1));
            }
    return a;
}

static bool same_manner(const SceneQuad *a, const SceneQuad *b)
{
    bool same = a->texture == b->texture && a->light == b->light;
    for (int j = 0; j < 4; ++j) same = same && a->corner[j].tint == b->corner[j].tint && a->corner[j].z == b->corner[j].z;
    return same;
}

/* A plain quad has no texels, and what it says of them means nothing. */
static bool same_quad(const QueueView *u, const SceneQuad *a, const QueueView *v, const SceneQuad *b)
{
    bool same = same_manner(a, b);
    for (int j = 0; j < 4; ++j) same = same && a->corner[j].x == b->corner[j].x && a->corner[j].y == b->corner[j].y;
    if (!same || a->texture == SCENE_PLAIN) return same;
    same = a->right - a->left == b->right - b->left && a->bottom - a->top == b->bottom - b->top;
    for (int j = 0; j < 4; ++j)
        same = same && a->corner[j].u - a->left == b->corner[j].u - b->left && a->corner[j].v - a->top == b->corner[j].v - b->top;
    for (int y = 0; same && y <= a->bottom - a->top; ++y)
        same = !memcmp(&u->pixels[(a->top + y) * QUEUE_SIDE + a->left], &v->pixels[(b->top + y) * QUEUE_SIDE + b->left],
                       (size_t)(a->right - a->left + 1) * sizeof(uint32_t));
    return same;
}

/* How far the first and the last texel of the bitmap have moved, in pixels of
 * the window. Rounding to whole ones moves them by half of one. */
static float moved(const SceneQuad *a, const SceneQuad *b)
{
    const float across = (b->corner[1].x - b->corner[0].x) / (b->corner[1].u - b->corner[0].u) * SCALE;
    const float down = (b->corner[3].y - b->corner[0].y) / (b->corner[3].v - b->corner[0].v) * SCALE;
    const float width = (float)(a->right - a->left + 1), height = (float)(a->bottom - a->top + 1);
    const float u = (b->corner[0].u - b->left) / SCALE - LETTER_ROOM, v = (b->corner[0].v - b->top) / SCALE - LETTER_ROOM;
    const float x = b->corner[0].x - u * across, y = b->corner[0].y - v * down;
    float most = fmaxf(fabsf(x - a->corner[0].x), fabsf(y - a->corner[0].y));
    most = fmaxf(most, fabsf(x + width * across - a->corner[1].x));
    return SCALE * fmaxf(most, fabsf(y + height * down - a->corner[3].y));
}

static void compare(Tally *t, const QueueView *u, const QueueView *v, int look)
{
    bool lettered[QUEUE_LIMIT] = {false};
    if (u->count != v->count || u->missing != v->missing || u->focal != v->focal || u->half_width != v->half_width) {
        ++t->wrong;
        return;
    }
    for (unsigned i = 0; i < u->count; ++i) {
        const SceneQuad *a = &u->quads[i], *b = &v->quads[i];
        ++t->quads;
        if (!b->fine) {
            t->wrong += !same_quad(u, a, v, b);
            continue;
        }
        lettered[i] = true;
        ++t->letters;
        t->wrong += look == TEXT_ORIGINAL || a->fine || !same_manner(a, b);
        t->faded += (a->corner[0].tint & 0xffffff) != 0xffffff || a->corner[0].tint >> 24 != 255;
        if (a->corner[0].u != a->left || a->corner[0].v != a->top || b->corner[0].u > b->left + 1 || b->corner[0].v > b->top + 1 ||
            b->corner[2].u < b->right - 1 || b->corner[2].v < b->bottom - 1) {
            ++t->cut; /* by a panel */
            continue;
        }
        const float away = moved(a, b);
        t->away = fmaxf(t->away, away);
        const Area is = ink_of(v, b), was = ink_of(u, a);
        if (was.x1 < was.x0) continue;
        const float off[4] = {is.x0 / SCALE - LETTER_ROOM - was.x0, is.x1 / SCALE - LETTER_ROOM - was.x1,
                              is.y0 / SCALE - LETTER_ROOM - was.y0, is.y1 / SCALE - LETTER_ROOM - was.y1};
        for (int j = 0; j < 4; ++j) t->ink[look] = fmaxf(t->ink[look], fabsf(off[j]));
    }
    /* Something else over a letter, as when a panel or a fade covers it. */
    for (unsigned i = 0; look == TEXT_ENHANCED && i < u->count; ++i) {
        const Area a = area_of(&u->quads[i]);
        for (unsigned j = i + 1; lettered[i] && j < u->count; ++j) {
            const Area b = area_of(&u->quads[j]);
            if (lettered[j] || u->quads[j].corner[0].z != u->quads[i].corner[0].z || b.x1 <= a.x0 || b.x0 >= a.x1 || b.y1 <= a.y0 || b.y0 >= a.y1)
                continue;
            ++t->covered;
            break;
        }
    }
}

static uint16_t input(unsigned *seed, unsigned step, uint16_t *held, unsigned *until)
{
    static const uint16_t pads[] = {0x2000, 0x2004, 0x8000, 0x1000, 0x4000, 0x2080, 0x0010, 0x0020, 0, 0x0800, 0x0100, 0x0004};
    if (step >= *until) {
        *seed = *seed * 1664525u + 1013904223u;
        *held = pads[(*seed >> 16) % (sizeof(pads) / sizeof(*pads))];
        *until = step + 2 + (*seed >> 24) % (*held & 0x900 ? 2 : 30);
    }
    return *held;
}

int main(int argc, char **argv)
{
    enum { ENDING = 11, SPAN = 0x800000 };
    static const unsigned stages[] = {0, 1, 3, 2, 5, 4, 8, 9, ENDING};
    static Tally all;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE + 1), *before = malloc(SPAN);
    if (!f || !rom || !before || fread(rom, 1, ROM_SIZE + 1, f) != ROM_SIZE) return 2;
    fclose(f);
    const unsigned steps = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 0) : 900;
    Typefaces faces;
    if (!typefaces_open(&faces, NULL)) return 2;
    Queue *q[LOOKS];
    for (int i = 0; i < LOOKS; ++i) {
        q[i] = queue_open();
        if (!q[i]) return 2;
        queue_look(q[i], (QueueLook){.half_width = 640 / 3.f, .scenery = true, .edges = true, .text = (TextLook)i, .scale = SCALE,
                                     .letters = lettering_source(faces.letters)});
    }
    for (unsigned i = 0; i < sizeof(stages) / sizeof(*stages); ++i) {
        Stage *s = campaign_start(rom, ROM_SIZE, stages[i], 0, 2, CAMPAIGN_LIVE);
        Tally t = {0};
        unsigned seed = stages[i] + 1, until = 0, step = 0;
        uint16_t held = 0;
        const bool ending = stages[i] == ENDING;
        for (; s && step < (ending ? 20000 : steps) && !stage_state(s)->ended; ++step) {
            if (!stage_step(s, ending ? (step % 4 < 2 ? 2 : 0) : input(&seed, step, &held, &until))) break;
            if (step % (ending ? 16 : 3)) continue;
            const bool watch = t.samples % 50 == 0;
            if (watch) memcpy(before, stage_machine(s)->ram, SPAN);
            const QueueView *view[LOOKS];
            for (int k = 0; k < LOOKS; ++k) {
                queue_sample(q[k], s);
                view[k] = queue_present(q[k], 1);
            }
            if (watch && memcmp(before, stage_machine(s)->ram, SPAN)) ++t.wrong;
            for (unsigned j = 0; j < view[0]->count; ++j) t.wrong += view[0]->quads[j].fine;
            for (int k = 1; k < LOOKS; ++k) compare(&t, view[0], view[k], k);
            ++t.samples;
        }
        if (!s || *stage_error(s)) ++t.wrong, fprintf(stderr, "%s\n", s ? stage_error(s) : "no stage");
        /* Half a pixel each from rounding, a little for the arithmetic. Of the
         * ink only the tail of a Q reaches further than in the bitmap. */
        t.wrong += t.away > 0.55f || t.ink[TEXT_ENHANCED] > LETTER_ROOM - 0.1f || !t.letters;
        printf("Stage %2u: %5u pictures, %7u quads, %6u letters, %5u of them fading, %4u cut, %5u under something else, "
               "moved %.2f pixels at most, ink %.2f and %.2f texels, %u wrong\n",
               stages[i], t.samples, t.quads, t.letters, t.faded, t.cut, t.covered, (double)t.away, (double)t.ink[1], (double)t.ink[2], t.wrong);
        fflush(stdout);
        all.wrong += t.wrong;
        stage_close(s);
    }
    for (int i = 0; i < LOOKS; ++i) queue_close(q[i]);
    typefaces_close(&faces);
    free(before);
    free(rom);
    puts(all.wrong ? "The looks of the text differ in more than the text" : "Only the text differs");
    return all.wrong != 0;
}
