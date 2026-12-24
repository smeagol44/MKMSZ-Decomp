/* The icons of an imported fighter's powers: his own pictures on a glow,
 * 28 by 28 pixels in a circle, all nine with one palette of 64 colors. They
 * replace the game's in its packed file of pictures. */
#include "cartridge.h"
#include "fighter.h"
#include "temple.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { SIDE = 28, PIXELS = SIDE * SIDE, COLORS = 64, PACKAGE = 0x5d, FILES = 0xa5010, ICON_NUMBERS = 0xa6bb0, ICON_PALETTE = 0xb2728 };
typedef struct {
    int c[3];
} Color;

static uint32_t word(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static Color wide(unsigned c)
{
    return (Color){{(int)(c & 31) * 255 / 31, (int)(c >> 5 & 31) * 255 / 31, (int)(c >> 10 & 31) * 255 / 31}};
}

static Color rgb(uint32_t c)
{
    return (Color){{(int)(c >> 16 & 255), (int)(c >> 8 & 255), (int)(c & 255)}};
}

/* ---- Drawing ------------------------------------------------------------- */

static void average(const Color *from, int width, const int *crop, Color *out)
{
    const int size = crop[2];
    for (int y = 0; y < SIDE; ++y)
        for (int x = 0; x < SIDE; ++x) {
            int sum[3] = {0}, n = 0;
            for (int v = crop[1] + y * size / SIDE; v < crop[1] + (y + 1) * size / SIDE; ++v)
                for (int u = crop[0] + x * size / SIDE; u < crop[0] + (x + 1) * size / SIDE; ++u, ++n)
                    for (int k = 0; k < 3; ++k) sum[k] += from[v * width + u].c[k];
            for (int k = 0; k < 3; ++k) out[y * SIDE + x].c[k] = sum[k] / n;
        }
}

static bool draw(Color *out, const IconPlan *plan, const Fighter *f, const uint8_t *donor)
{
    const int width = plan->size[0], height = plan->size[1];
    const Color inner = rgb(plan->inner), outer = rgb(plan->outer), white = rgb(0xffffff);
    Color *canvas = malloc((size_t)(width * height) * sizeof *canvas), *cover = calloc((size_t)(width * height), sizeof *cover);
    bool good = canvas && cover;
    for (int y = 0; good && y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const double dx = x - plan->x, dy = y - plan->y, far = sqrt(dx * dx + dy * dy) / plan->radius, t = far < 1 ? far : 1;
            for (int k = 0; k < 3; ++k) canvas[y * width + x].c[k] = (int)(inner.c[k] + (outer.c[k] - inner.c[k]) * t);
        }
    for (int i = plan->first; good && i < plan->first + plan->count; ++i) {
        const IconLayer *l = &f->layers[i];
        DonorPicture p = donor_picture(donor, f->donor, l->kind, l->from, l->pairs);
        good = p.pixels != NULL;
        for (int y = 0; good && y < p.rows; ++y)
            for (int x = 0; x < p.width; ++x) {
                const uint8_t pixel = p.pixels[y * p.stride + (l->mirror ? p.width - 1 - x : x)];
                const int u = l->x + x, v = l->y + y;
                if (!pixel || pixel == l->skip || u < 0 || u >= width || v < 0 || v >= height) continue;
                const Color c = wide(donor_color(donor, l->palette, pixel));
                for (int k = 0; k < 3; ++k) canvas[v * width + u].c[k] = (int)(c.c[k] * l->shade);
                if (l->outline) cover[v * width + u] = white;
            }
        free(p.pixels);
    }
    if (good) average(canvas, width, plan->crop, out);
    if (good && plan->outline != NO_OUTLINE) {
        Color inside[PIXELS];
        average(cover, width, plan->crop, inside);
        for (int i = 0; i < PIXELS; ++i) {
            const int x = i % SIDE, y = i / SIDE;
            if (inside[i].c[0] >= 96) continue;
            if ((x > 0 && inside[i - 1].c[0] >= 96) || (x < SIDE - 1 && inside[i + 1].c[0] >= 96) ||
                (y > 0 && inside[i - SIDE].c[0] >= 96) || (y < SIDE - 1 && inside[i + SIDE].c[0] >= 96))
                out[i] = rgb((uint32_t)plan->outline);
        }
    }
    free(canvas);
    free(cover);
    return good;
}

/* ---- One palette ---------------------------------------------------------- */

static int by_color(const void *a, const void *b)
{
    const Color *x = a, *y = b;
    for (int k = 0; k < 3; ++k)
        if (x->c[k] != y->c[k]) return x->c[k] - y->c[k];
    return 0;
}

static int by_red(const void *a, const void *b)
{
    return by_color(a, b);
}

static int by_green(const void *a, const void *b)
{
    const int d = ((const Color *)a)->c[1] - ((const Color *)b)->c[1];
    return d ? d : by_color(a, b);
}

static int by_blue(const void *a, const void *b)
{
    const int d = ((const Color *)a)->c[2] - ((const Color *)b)->c[2];
    return d ? d : by_color(a, b);
}

typedef struct {
    Color *first;
    int count, widest, span;
} Box;

static void measure(Box *b)
{
    b->span = -1;
    for (int k = 0; k < 3; ++k) {
        int low = 255, high = 0;
        for (int i = 0; i < b->count; ++i) {
            if (b->first[i].c[k] < low) low = b->first[i].c[k];
            if (b->first[i].c[k] > high) high = b->first[i].c[k];
        }
        if (high - low > b->span) {
            b->span = high - low;
            b->widest = k;
        }
    }
}

static bool before(const Box *a, const Box *b)
{
    return a->span != b->span ? a->span > b->span : by_color(a->first, b->first) < 0;
}

/* Halve the box of colors with the widest range until there are enough. */
static bool reduce(Color *all, int count, Color *out, int wanted)
{
    static int (*const order[3])(const void *, const void *) = {by_red, by_green, by_blue};
    Box box[COLORS];
    int boxes = 1, different = 0;
    qsort(all, (size_t)count, sizeof *all, by_color);
    for (int i = 0; i < count; ++i)
        if (!different || by_color(&all[different - 1], &all[i])) all[different++] = all[i];
    if (!different) return false;
    box[0] = (Box){.first = all, .count = different};
    measure(&box[0]);
    while (boxes < wanted) {
        for (int i = 1; i < boxes; ++i) /* a stable sort: the order stays that of the reference */
            for (int k = i; k > 0 && before(&box[k], &box[k - 1]); --k) {
                const Box swap = box[k];
                box[k] = box[k - 1];
                box[k - 1] = swap;
            }
        const Box widest = box[0];
        if (widest.count < 2) return false;
        qsort(widest.first, (size_t)widest.count, sizeof *widest.first, order[widest.widest]);
        memmove(box, box + 1, (size_t)(boxes - 1) * sizeof *box);
        const int half = widest.count / 2;
        box[boxes - 1] = (Box){.first = widest.first, .count = half};
        box[boxes] = (Box){.first = widest.first + half, .count = widest.count - half};
        measure(&box[boxes - 1]);
        measure(&box[boxes++]);
    }
    for (int i = 0; i < boxes; ++i)
        for (int k = 0; k < 3; ++k) {
            int sum = 0;
            for (int n = 0; n < box[i].count; ++n) sum += box[i].first[n].c[k];
            out[i].c[k] = sum / box[i].count;
        }
    return true;
}

/* ---- The packed file ------------------------------------------------------ */

typedef struct {
    uint8_t *out;
    size_t made, room;
    uint32_t held;
    unsigned pending;
} Writer;

static void put(Writer *w, unsigned code, unsigned bits)
{
    w->held = w->held << bits | code;
    w->pending += bits;
    while (w->pending >= 8) {
        w->pending -= 8;
        if (w->made < w->room) w->out[w->made] = (uint8_t)(w->held >> w->pending);
        ++w->made;
    }
}

/* Words of 9 to 12 bits, each one string longer than an earlier one. */
static size_t squeeze(const uint8_t *in, uint32_t size, uint8_t *out, size_t room)
{
    enum { CLEAR = 256, STOP, FIRST, MOST = 4096 };
    uint16_t (*next)[256] = calloc(MOST, sizeof *next);
    Writer w = {.out = out, .room = room};
    if (!next || !size) {
        free(next);
        return 0;
    }
    for (int i = 0; i < 4; ++i) put(&w, size >> (24 - 8 * i) & 255, 8);
    /* `made` counts the strings here, `known` those that the reader has. */
    unsigned made = FIRST, known = FIRST, bits = 9, now = in[0];
    bool started = false;
    put(&w, CLEAR, bits);
    for (uint32_t i = 1; i <= size; ++i) {
        const bool more = i < size;
        if (more && next[now][in[i]]) {
            now = next[now][in[i]];
            continue;
        }
        put(&w, now, bits);
        if (!started) started = true;
        else if (++known == (1u << bits) - 1 && bits < 12) ++bits;
        if (!more) break;
        if (made < MOST) next[now][in[i]] = (uint16_t)made++;
        else {
            put(&w, CLEAR, bits);
            memset(next, 0, MOST * sizeof *next);
            made = known = FIRST;
            bits = 9;
            started = false;
        }
        now = in[i];
    }
    put(&w, STOP, bits);
    if (w.pending) put(&w, 0, 8 - w.pending);
    free(next);
    return w.made <= room ? w.made : 0;
}

/* The pixels of a picture in the unpacked file. */
static uint8_t *picture(uint8_t *package, uint32_t size, uint32_t number)
{
    const uint32_t count = word(package);
    for (uint32_t i = 0, at = 8; i < count && at + 12 <= size; ++i) {
        const uint32_t dimensions = word(package + at + 4), height = dimensions & 0xffff;
        uint32_t stride = dimensions >> 16 & 255;
        if (!stride) stride = 256;
        if (package[at] & 0x80) stride /= 2;
        const uint32_t pixels = stride * height;
        if (at + 12 + pixels > size) return NULL;
        if (word(package + at + 8) >> 16 == number) return stride == SIDE && height == SIDE ? package + at + 12 : NULL;
        at += 12 + pixels + (pixels & 1);
    }
    return NULL;
}

bool fighter_icons(Image *image, const Fighter *f, const uint8_t *clean, const uint8_t *donor)
{
    const uint32_t start = word(clean + FILES + 12 * PACKAGE), end = word(clean + FILES + 12 * PACKAGE + 4), size = word(clean + start);
    uint32_t now, now_end;
    image_file(image, PACKAGE, &now, &now_end);
    if (now != start || now_end != end || memcmp(image->data + start, clean + start, end - start)) return false;
    uint8_t *package = malloc(size), *place[POWERS];
    Color (*icon)[PIXELS] = calloc(POWERS, sizeof *icon), *all = malloc(POWERS * PIXELS * sizeof *all), palette[COLORS] = {0};
    bool shown[PIXELS], good = package && icon && all && word(clean + ICON_PALETTE) == COLORS;
    if (good) temple_unpack(clean, start, end - start, package);
    for (unsigned i = 0; good && i < POWERS; ++i)
        good = (place[i] = picture(package, size, word(clean + ICON_NUMBERS + 4 * i))) != NULL;
    for (int i = 0; good && i < PIXELS; ++i) shown[i] = place[0][i] != 0;
    int count = 0;
    for (unsigned n = 0; good && n < POWERS; ++n) {
        const IconPlan *plan = &f->icons[n];
        for (int i = 0; i < PIXELS; ++i) {
            const int x = i % SIDE, y = i / SIDE;
            if (plan->look == ICON_STOCK) icon[n][i] = wide(word(clean + ICON_PALETTE + 4 + 2u * place[n][i]) >> 16);
            else icon[n][i] = rgb(x >= 9 && x <= 18 && y >= 13 && y <= 14 ? 0xaab0ba : 0x1e2230);
        }
        if (plan->look == ICON_DRAWN) good = draw(icon[n], plan, f, donor);
        for (int i = 0; i < PIXELS; ++i)
            if (shown[i]) all[count++] = icon[n][i];
    }
    good = good && reduce(all, count, palette + 1, COLORS - 1);
    for (unsigned n = 0; good && n < POWERS; ++n)
        for (int i = 0; i < PIXELS; ++i) {
            int best = 0, distance = 0;
            for (int c = 1; shown[i] && c < COLORS; ++c) {
                int d = 0;
                for (int k = 0; k < 3; ++k) d += (palette[c].c[k] - icon[n][i].c[k]) * (palette[c].c[k] - icon[n][i].c[k]);
                if (best && d >= distance) continue;
                best = c;
                distance = d;
            }
            place[n][i] = (uint8_t)best;
        }
    const size_t made = good ? squeeze(package, size, image->data + start, end - start) : 0;
    if (made) {
        image_put(image, FILES + 12 * PACKAGE + 4, start + (uint32_t)made);
        for (int i = 0; i < COLORS; ++i) {
            unsigned c = 0;
            for (int k = 0; k < 3; ++k) c |= (unsigned)((palette[i].c[k] * 31 + 127) / 255) << 5 * k;
            image->data[ICON_PALETTE + 4 + 2 * i] = (uint8_t)(c >> 8);
            image->data[ICON_PALETTE + 5 + 2 * i] = (uint8_t)c;
        }
    }
    free(package);
    free(icon);
    free(all);
    return made != 0;
}
