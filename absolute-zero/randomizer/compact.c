/* Recode an enemy file with 16 colours in place of 64, after the method that
 * the MKMSZ-Randomizer proved in Water. All of it is made from the owner's
 * file. The bit streams, dictionaries and choices are the reference's, so the
 * outcome is the same file byte for byte.
 *
 * A picture is made of blocks, 4 pixels wide and 2 high. A shared dictionary
 * holds the blocks of two models, by how often they occur, and a picture is a
 * list of dictionary numbers: a 4-bit class, then as many bits as that class
 * has. Classes 13 to 15 stand for runs of empty blocks instead. */
#include "image.h"
#include <stdlib.h>
#include <string.h>

enum { CLASSES = 13, RUNS = 3, MODELS = 2, ROWS = 2, BLOCK = 4 * ROWS, MODEL_SIZE = 104, SHAPE = 20, LONGEST = 0x8000 };
typedef struct {
    uint32_t patterns, depth;
    uint32_t bits[CLASSES], base[CLASSES], run_bits[RUNS], run_base[RUNS];
} Model;
typedef struct {
    uint8_t pixels[BLOCK];
    uint32_t count, first; /* uses, and when it was seen first */
} Pattern;
typedef struct {
    Pattern *list;
    uint32_t count;
    uint32_t *slots; /* open addressing, 0: free */
} Dictionary;
enum { SLOTS = 1 << 16 };
typedef struct {
    uint32_t shape, image, width, height, model, bytes;
    uint8_t *blocks; /* BLOCK bytes each */
} Frame;

/* 64 colours to 16, by the body parts that share a shade. */
static const uint8_t shade[64] = {0,  1,  1,  2,  2,  2,  2,  3,  3,  3,  4,  4,  5,  5,  5,  6,  6,  6,  6,  7,  7,  7,
                                  8,  8,  8,  9,  9,  9,  10, 10, 10, 10, 10, 11, 11, 11, 11, 9,  12, 12, 9,  12, 12, 12,
                                  10, 12, 12, 13, 13, 13, 13, 13, 14, 14, 14, 14, 14, 15, 15, 15, 15, 15, 15, 15};
static const uint8_t kept[15] = {2, 4, 8, 11, 13, 16, 20, 23, 26, 29, 34, 45, 49, 54, 58};

static uint32_t get(const uint8_t *p, unsigned bytes)
{
    uint32_t n = 0;
    while (bytes--) n = n << 8 | *p++;
    return n;
}

static void set(uint8_t *p, uint32_t n)
{
    for (int i = 0; i < 4; ++i) p[i] = (uint8_t)(n >> (24 - 8 * i));
}

typedef struct {
    uint8_t *data;
    uint32_t at; /* in bits */
} Bits;

static uint32_t take(Bits *b, uint32_t count)
{
    uint32_t n = 0;
    for (; count--; ++b->at) n = n << 1 | (b->data[b->at >> 3] >> (7 - (b->at & 7)) & 1);
    return n;
}

static void write(Bits *b, uint32_t value, uint32_t count)
{
    for (; count--; ++b->at)
        if (value >> count & 1) b->data[b->at >> 3] |= (uint8_t)(0x80 >> (b->at & 7));
}

static void read_model(const uint8_t *row, Model *m)
{
    m->patterns = get(row, 4);
    m->depth = get(row + 4, 2);
    for (int i = 0; i < CLASSES; ++i) {
        m->bits[i] = get(row + 6 + 2 * i, 2);
        m->base[i] = get(row + 40 + 4 * i, 4);
    }
    for (int i = 0; i < RUNS; ++i) {
        m->run_bits[i] = get(row + 32 + 2 * i, 2);
        m->run_base[i] = get(row + 92 + 4 * i, 4);
    }
}

static bool empty(const uint8_t *block)
{
    static const uint8_t none[BLOCK];
    return !memcmp(block, none, BLOCK);
}

static uint32_t *slot_of(const Dictionary *d, const uint8_t *block)
{
    uint32_t hash = 2166136261u;
    for (int i = 0; i < BLOCK; ++i) hash = (hash ^ block[i]) * 16777619u;
    hash ^= hash >> 15;
    uint32_t at = hash % SLOTS;
    while (d->slots[at] && memcmp(d->list[d->slots[at] - 1].pixels, block, BLOCK)) at = (at + 1) % SLOTS;
    return &d->slots[at];
}

static bool count_block(Dictionary *d, const uint8_t *block)
{
    uint32_t *slot = slot_of(d, block);
    if (!*slot) {
        if (d->count == SLOTS / 2) return false;
        memcpy(d->list[d->count].pixels, block, BLOCK);
        d->list[d->count].count = 0;
        d->list[d->count].first = d->count;
        *slot = ++d->count;
    }
    ++d->list[*slot - 1].count;
    return true;
}

static int most_used(const void *a, const void *b)
{
    const Pattern *x = a, *y = b;
    if (x->count != y->count) return x->count < y->count ? 1 : -1;
    return x->first < y->first ? -1 : 1;
}

static void sort_patterns(Dictionary *d)
{
    qsort(d->list, d->count, sizeof *d->list, most_used);
    memset(d->slots, 0, SLOTS * sizeof *d->slots);
    for (uint32_t i = 0; i < d->count; ++i) *slot_of(d, d->list[i].pixels) = i + 1;
}

/* Blocks of a picture in the shades that it will have. */
static bool read_frame(const uint8_t *file, uint32_t size, uint32_t patterns, const Model *models, Frame *f)
{
    const uint8_t *image = file + f->image;
    f->height = get(image + 8, 2);
    f->width = get(image + 10, 2);
    const uint32_t total = f->width / 4 * (f->height / ROWS);
    Bits in = {(uint8_t *)(uintptr_t)(image + 12), 0};
    f->model = take(&in, 6);
    if (f->model >= MODELS || total > LONGEST || f->width % 4 || f->height % ROWS) return false;
    const Model *m = &models[f->model];
    if (m->depth != 4 && m->depth != 6) return false;
    f->blocks = calloc(total ? total : 1, BLOCK);
    if (!f->blocks) return false;
    for (uint32_t i = 0; i < total;) {
        if (f->image + 16 + in.at / 8 > size) return false;
        const uint32_t kind = take(&in, 4);
        if (kind >= CLASSES) {
            i += m->run_base[kind - CLASSES] + take(&in, m->run_bits[kind - CLASSES]) + 1;
            if (i > total) return false;
            continue;
        }
        const uint32_t number = m->base[kind] + take(&in, m->bits[kind]), bytes = BLOCK * m->depth / 8;
        const uint32_t at = patterns + m->patterns + number * bytes;
        if (at + bytes > size) return false;
        Bits pattern = {(uint8_t *)(uintptr_t)(file + at), 0};
        for (int k = 0; k < BLOCK; ++k) {
            const uint32_t pixel = take(&pattern, m->depth);
            f->blocks[BLOCK * i + (unsigned)k] = m->depth == 6 ? shade[pixel] : (uint8_t)pixel;
        }
        ++i;
    }
    f->bytes = (in.at + 7) / 8;
    return true;
}

/* The cheapest way to write a run of each length: the first choice for it and
 * the bits that the whole takes. */
typedef struct {
    uint32_t cost;
    uint32_t extra;
    uint8_t kind;
} Step;

static void plan_runs(const Model *m, Step *steps, uint32_t longest)
{
    steps[0] = (Step){0};
    for (uint32_t left = 1; left <= longest; ++left) {
        Step best = {.cost = UINT32_MAX};
        for (uint8_t kind = 0; kind < RUNS; ++kind)
            for (uint32_t extra = 0; extra < 1u << m->run_bits[kind]; ++extra) {
                const uint32_t length = m->run_base[kind] + extra + 1;
                if (length > left) break;
                if (steps[left - length].cost == UINT32_MAX) continue;
                const uint32_t cost = 4 + m->run_bits[kind] + steps[left - length].cost;
                if (cost < best.cost) best = (Step){cost, extra, kind};
            }
        steps[left] = best;
    }
}

static bool write_frame(const Frame *f, const Model *m, const Dictionary *d, const Step *steps, Bits *out)
{
    const uint32_t total = f->width / 4 * (f->height / ROWS);
    write(out, f->model, 6);
    for (uint32_t i = 0; i < total;) {
        const uint8_t *block = f->blocks + BLOCK * i;
        if (empty(block)) {
            uint32_t run = 1;
            while (i + run < total && empty(block + BLOCK * run)) ++run;
            i += run;
            while (run) {
                if (steps[run].cost == UINT32_MAX) return false;
                const Step *s = &steps[run];
                write(out, CLASSES + s->kind, 4);
                write(out, s->extra, m->run_bits[s->kind]);
                run -= m->run_base[s->kind] + s->extra + 1;
            }
            continue;
        }
        const uint32_t number = *slot_of(d, block) - 1;
        uint32_t kind = 0;
        while (kind < CLASSES && (number < m->base[kind] || number >= m->base[kind] + (1u << m->bits[kind]))) ++kind;
        if (kind == CLASSES) return false;
        write(out, kind, 4);
        write(out, number - m->base[kind], m->bits[kind]);
        ++i;
    }
    return true;
}

typedef struct {
    uint32_t file, table, size;
    /* Resident words that name one of the file's palettes, and which. */
    struct {
        uint32_t at, palette;
    } sites[4];
} Source;
static const Source sources[] = {
    {0x8e, 0x580, 0x1a148, {{0xb2020, 0}, {0xb2098, 1}, {0xb2188, 2}, {0, 0}}},
    {0x8f, 0x4a4, 0x17138, {{0xb2024, 0}, {0xb218c, 0}, {0xa1c14, 1}, {0xb209c, 2}}},
    {0x90, 0x3a0, 0x16ac0, {{0xb2028, 0}, {0xb2190, 0}, {0xa1c18, 1}, {0xb20a0, 2}}},
    {0x91, 0x3b4, 0x102f0, {{0xb202c, 0}, {0xb2194, 0}, {0xa1c1c, 1}, {0xb20a4, 2}}},
};
enum { FRAMES = 1024, PALETTES = 64 };
typedef struct {
    Frame frames[FRAMES];
    uint32_t frame_count, palette_count;
    uint32_t moved[2 * FRAMES + PALETTES][2]; /* offsets before and after */
    uint32_t moved_count;
    Dictionary words[MODELS];
    Step *steps;
} Work;

static void move(Work *w, uint32_t from, uint32_t to)
{
    w->moved[w->moved_count][0] = from;
    w->moved[w->moved_count++][1] = to;
}

/* A frame's record leads to the pixels behind it: {self + 8, 0, pixels, size,
 * ...}, and those begin with their kind. */
static void find_frames(const uint8_t *file, uint32_t size, Work *w)
{
    for (uint32_t at = 0; at + 20 < size && w->frame_count < FRAMES; at += 4) {
        const uint32_t image = get(file + at + 8, 4), width = get(file + at + 12, 2), height = get(file + at + 14, 2);
        if (get(file + at, 4) != at + 8 || get(file + at + 4, 4) || image < at + SHAPE || image >= size - 16) continue;
        if (!width || width > 512 || !height || height > 512 || get(file + image, 4) != 0x05000000) continue;
        w->frames[w->frame_count].shape = at;
        w->frames[w->frame_count++].image = image;
    }
}

/* Returns the new size, or 0. `out` has room for the old one. */
static uint32_t recode(const uint8_t *file, uint32_t size, uint32_t table, uint8_t *out, Work *w, uint32_t *palettes)
{
    if (get(file + table, 2) != ROWS || get(file + table + 2, 2) != MODELS) return 0;
    const uint32_t patterns = table + 4 + MODELS * MODEL_SIZE;
    Model models[MODELS];
    for (unsigned i = 0; i < MODELS; ++i) read_model(file + table + 4 + MODEL_SIZE * i, &models[i]);
    find_frames(file, size, w);
    if (!w->frame_count) return 0;
    for (uint32_t i = 0; i < w->frame_count; ++i) {
        Frame *f = &w->frames[i];
        if (!read_frame(file, size, patterns, models, f)) return 0;
        for (uint32_t k = 0; k < f->width / 4 * (f->height / ROWS); ++k)
            if (!empty(f->blocks + BLOCK * k) && !count_block(&w->words[f->model], f->blocks + BLOCK * k)) return 0;
    }

    /* The dictionary, at 4 bits a pixel. */
    memcpy(out, file, patterns);
    uint32_t at = patterns;
    for (unsigned i = 0; i < MODELS; ++i) {
        Dictionary *d = &w->words[i];
        sort_patterns(d);
        if (at + d->count * BLOCK / 2 > size) return 0;
        set(out + table + 4 + MODEL_SIZE * i, at - patterns);
        out[table + 4 + MODEL_SIZE * i + 4] = 0;
        out[table + 4 + MODEL_SIZE * i + 5] = 4;
        for (uint32_t k = 0; k < d->count; ++k)
            for (int p = 0; p < BLOCK; p += 2) out[at++] = (uint8_t)(d->list[k].pixels[p] << 4 | d->list[k].pixels[p + 1]);
    }
    while (at % 4) out[at++] = 0;

    for (unsigned m = 0; m < MODELS; ++m) plan_runs(&models[m], w->steps + m * (LONGEST + 1), LONGEST);
    for (uint32_t i = 0; i < w->frame_count; ++i) {
        const Frame *f = &w->frames[i];
        const uint32_t shape = at, image = at + SHAPE;
        if (image + 12 + f->bytes + 4 > size) return 0;
        move(w, f->shape, shape);
        move(w, f->image, image);
        memcpy(out + shape, file + f->shape, SHAPE);
        set(out + shape, shape + 8);
        set(out + shape + 8, image);
        set(out + image, 0x05000000);
        set(out + image + 4, table - image);
        memcpy(out + image + 8, file + f->image + 8, 4);
        Bits bits = {out + image + 12, 0};
        if (!write_frame(f, &models[f->model], &w->words[f->model], w->steps + f->model * (LONGEST + 1), &bits)) return 0;
        at = image + 12 + ((bits.at + 7) / 8 + 3) / 4 * 4;
    }

    /* Palettes follow the last frame, then whatever else the file has. */
    const Frame *last = &w->frames[w->frame_count - 1];
    uint32_t from = last->shape + 32 + (last->bytes + 3) / 4 * 4;
    while (from + 4 <= size && w->palette_count < PALETTES) {
        const uint32_t count = get(file + from, 4);
        if (count != 16 && count != 63 && count != 64) break;
        if (from + 4 + 2 * count > size || at + 36 > size) return 0;
        palettes[w->palette_count++] = from;
        move(w, from, at);
        set(out + at, 16);
        for (unsigned i = 0; i < 16; ++i)
            memcpy(out + at + 4 + 2 * i, file + from + 4 + 2 * (count == 16 || !i ? i : kept[i - 1]), 2);
        at += 36;
        from = (from + 4 + 2 * count + 3) & ~3u;
    }
    if (from > size || at + (size - from) > size) return 0;
    memcpy(out + at, file + from, size - from);
    at += size - from;
    while (at % 8) out[at++] = 0;
    for (uint32_t i = 0; i + 4 <= table; i += 4)
        for (uint32_t k = w->moved_count; k--;)
            if (get(file + i, 4) == w->moved[k][0]) {
                set(out + i, w->moved[k][1]);
                break;
            }
    return at;
}

void image_compact(Image *image, uint32_t number)
{
    const Source *source = sources;
    while (source < sources + sizeof sources / sizeof *sources && source->file != number) ++source;
    uint32_t start, end, palettes[PALETTES];
    image_file(image, number, &start, &end);
    if (*image->error) return;
    const uint32_t size = end - start;
    Work *w = calloc(1, sizeof *w);
    uint8_t *file = malloc(size), *out = calloc(1, size + 8);
    bool room = w && file && out && (w->steps = malloc(MODELS * (LONGEST + 1) * sizeof *w->steps)) != NULL;
    for (unsigned i = 0; room && i < MODELS; ++i)
        room = (w->words[i].list = malloc(SLOTS / 2 * sizeof(Pattern))) && (w->words[i].slots = calloc(SLOTS, sizeof(uint32_t)));
    if (room) {
        memcpy(file, image->data + start, size);
        const uint32_t now = recode(file, size, source->table, out, w, palettes);
        if (now != source->size)
            image_fail(image, "unexpected enemy file", number);
        else {
            for (unsigned i = 0; i < 4 && source->sites[i].at; ++i) {
                const uint32_t old = palettes[source->sites[i].palette];
                uint32_t to = 0;
                for (uint32_t k = 0; k < w->moved_count; ++k)
                    if (w->moved[k][0] == old) to = w->moved[k][1];
                image_expect(image, source->sites[i].at, old, to);
            }
            if (!*image->error) {
                memcpy(image->data + start, out, now);
                memset(image->data + start + now, 0, size - now);
            }
            image_put(image, 0xa5010 + 12 * number + 4, start + now);
        }
    } else
        image_fail(image, "no memory", size);
    for (unsigned i = 0; w && i < MODELS; ++i) {
        free(w->words[i].list);
        free(w->words[i].slots);
    }
    for (uint32_t i = 0; w && i < w->frame_count; ++i) free(w->frames[i].blocks);
    if (w) free(w->steps);
    free(w);
    free(file);
    free(out);
}
