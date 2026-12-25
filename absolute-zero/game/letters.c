#include "letters.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* One character per slot from the first one on. A space leaves a slot out. */
typedef struct {
    uint16_t package, slot;
    Typeface face;
    const char *characters;
    uint32_t sheet;                   /* whose brightness is the ink */
    uint8_t fill, drop, edge;
    float drop_x, drop_y, edge_width;
} Range;

#define CAPITALS "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
#define DIGITS "0123456789"
#define MARKS ",.?!/:;“”()-%'"
#define ROMAN FACE_ROMAN, CAPITALS DIGITS MARKS, 0x800b22b8, 1, 0, 14, 0, 0, 0.7f
static const Range ranges[] = {
    {PACKAGE_MENUS, 0x000, FACE_BLOCK, DIGITS CAPITALS ":#%&().,+?/;©®™-   !@'\"*=", 0x800b2724, 2, 1, 0, 1, 1, 0},
    {PACKAGE_MENUS, 0x03d, FACE_STORY, DIGITS CAPITALS ": %-().,-?/;       !     abcdefghijklmnopqrstuvwxyz", 0, 1, 0, 0, 0, 0, 0},
    {PACKAGE_MENUS, 0x320, ROMAN},
    {PACKAGE_STAGE, 0x320, ROMAN},
    {PACKAGE_LOADING, 0x320, ROMAN},
    {PACKAGE_MENUS, 0x3d5, FACE_ITALIC, DIGITS CAPITALS ".:,!-%[]?/'“”;", 0x800b15b0, 15, 1, 0, 1, 1, 0},
    {PACKAGE_STAGE, 0x35c, FACE_ITALIC, DIGITS, 0x800b15b0, 15, 1, 0, 1, 1, 0},
    {PACKAGE_STAGE, 0x3d2, FACE_PLAIN, CAPITALS "1234567890" MARKS, 0x800b1e20, 1, 15, 0, 1, 0, 0},
};
/* The one word that is a picture. */
enum { CHECK_POINT = 0x398 };

enum { MOST = 400, SHOWN_TWICE = 4 };
struct Letters {
    unsigned count;
    uint16_t of[PICTURE_SLOTS][SHOWN_TWICE]; /* 1 + a glyph */
    Glyph glyphs[MOST];
};

static uint32_t hash_of(const Drawing *d, int width)
{
    uint32_t hash = 2166136261u;
    for (int y = 0; y < d->height; ++y)
        for (int x = 0; x < width; ++x) hash = (hash ^ drawing_texel(d, x, y)) * 16777619u;
    return hash;
}

static float weight(const float ink[256], const Drawing *d, int x, int y) { return ink[drawing_texel(d, x, y)]; }

/* Letters are blended at their borders. How much of the outermost row or
 * column is ink says where in it the shape ends. */
static bool extent(const Drawing *d, const float ink[256], bool down, float *from, float *to)
{
    const int length = down ? d->height : d->width, other = down ? d->width : d->height;
    bool any = false;
    for (int i = 0; i < length; ++i) {
        float most = 0;
        for (int j = 0; j < other; ++j) most = fmaxf(most, down ? weight(ink, d, j, i) : weight(ink, d, i, j));
        if (most < 0.2f) continue;
        if (!any) *from = (float)i + 1 - most;
        *to = (float)i + most;
        any = true;
    }
    return any;
}

static void ink_of(const uint8_t *rom, const Range *r, float ink[256])
{
    /* The story has a sheet of its own in every book, all with this ramp. */
    static const float story[16] = {0, 1, .97f, .92f, .86f, .8f, .74f, .68f, .55f, .48f, .4f, .33f, .27f, .2f, .13f, .07f};
    memset(ink, 0, 256 * sizeof(*ink));
    if (!r->sheet) {
        memcpy(ink, story, sizeof(story));
        return;
    }
    uint32_t colors[256];
    sheet_colors(rom, r->sheet, colors);
    const float full = (float)(colors[r->fill] & 255);
    for (int i = 1; i < 16; ++i)
        if (i != r->drop) ink[i] = fminf(1, (float)(colors[i] & 255) / full);
}

static void add(Letters *l, unsigned slot, const Drawing *d, Glyph g)
{
    if (l->count == MOST) return;
    g.width = d->width;
    g.height = d->height;
    g.hash = hash_of(d, d->width);
    for (int i = 0; i < SHOWN_TWICE; ++i) {
        if (l->of[slot][i]) {
            if (l->glyphs[l->of[slot][i] - 1].hash == g.hash) return;
            continue;
        }
        l->glyphs[l->count++] = g;
        l->of[slot][i] = (uint16_t)l->count;
        return;
    }
}

static unsigned character(const char *s)
{
    const unsigned char c = (unsigned char)*s;
    return c < 0x80 ? 1 : c < 0xe0 ? 2 : c < 0xf0 ? 3 : 4;
}

static void read_range(Letters *l, const uint8_t *rom, const Pictures *pictures, const Range *r)
{
    float ink[256], top = 0, bottom = 0;
    ink_of(rom, r, ink);
    /* An H stands on the line and has no overshoot. A set of digits takes the 1. */
    unsigned slot = r->slot;
    bool letters = false;
    for (const char *s = r->characters; *s; s += character(s), ++slot) {
        const Drawing *d = pictures_find(pictures, slot);
        if (d && (*s == 'H' || (*s == '1' && !letters)) && extent(d, ink, true, &top, &bottom)) letters = *s == 'H' || letters;
    }
    slot = r->slot;
    for (const char *s = r->characters; *s; s += character(s), ++slot) {
        const Drawing *d = pictures_find(pictures, slot);
        const unsigned length = character(s);
        Glyph g = {.face = r->face, .fill = r->fill, .drop = r->drop, .edge = r->edge,
                   .drop_x = r->drop_x, .drop_y = r->drop_y, .edge_width = r->edge_width, .top = top, .bottom = bottom};
        if (!d || *s == ' ' || !extent(d, ink, false, &g.left, &g.right)) continue;
        memcpy(g.text, s, length);
        const bool small = *s >= 'a' && *s <= 'z', letter = small || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9');
        g.mark = !letter;
        if (g.mark) extent(d, ink, true, &g.top, &g.bottom);
        /* glyph_draw_aligned_text sets these three rows lower. */
        if (small && !strchr("bdkfhijlt", *s)) g.top -= 3, g.bottom -= 3;
        add(l, slot, d, g);
    }
}

Letters *letters_open(const uint8_t *rom)
{
    static const unsigned packages[] = {PACKAGE_MENUS, PACKAGE_STAGE, PACKAGE_LOADING};
    Letters *l = calloc(1, sizeof(*l));
    if (!l) return NULL;
    for (unsigned i = 0; i < 3; ++i) {
        Pictures *pictures = pictures_open(rom, packages[i]);
        if (!pictures) continue;
        for (unsigned j = 0; j < sizeof(ranges) / sizeof(*ranges); ++j)
            if (ranges[j].package == packages[i]) read_range(l, rom, pictures, &ranges[j]);
        const Drawing *word = packages[i] == PACKAGE_STAGE ? pictures_find(pictures, CHECK_POINT) : NULL;
        if (word) {
            const float ink[256] = {0, 1, 1, 1, 0.5f};
            Glyph g = {.text = "CHECK POINT", .face = FACE_ITALIC, .fill = 1, .edge = 6, .edge_width = 4.5f, .mark = true, .word = true};
            if (extent(word, ink, false, &g.left, &g.right) && extent(word, ink, true, &g.top, &g.bottom)) add(l, CHECK_POINT, word, g);
        }
        pictures_close(pictures);
    }
    return l;
}

void letters_close(Letters *l) { free(l); }

const Glyph *letters_find(const Letters *l, unsigned slot, const Drawing *shown)
{
    if (!l || slot >= PICTURE_SLOTS || !l->of[slot][0]) return NULL;
    for (int i = 0; i < SHOWN_TWICE && l->of[slot][i]; ++i) {
        const Glyph *g = &l->glyphs[l->of[slot][i] - 1];
        if (g->height == shown->height && g->width <= shown->row) {
            Drawing d = *shown;
            d.width = g->width;
            if (hash_of(&d, g->width) == g->hash) return g;
        }
    }
    return NULL;
}

static float brightness(uint32_t c)
{
    return (0.3f * (float)(c & 255) + 0.59f * (float)(c >> 8 & 255) + 0.11f * (float)(c >> 16 & 255)) / 255;
}

/* The same hue at its brightest. */
static uint32_t vivid(uint32_t c)
{
    unsigned most = 1;
    for (int k = 0; k < 24; k += 8)
        if ((c >> k & 255) > most) most = c >> k & 255;
    uint32_t out = c & 0xff000000u;
    for (int k = 0; k < 24; k += 8) out |= (c >> k & 255) * 255 / most << k;
    return out;
}

Letter letter_of(const Glyph *g, TextLook look, const uint32_t colors[256], float scale)
{
    const float room = LETTER_ROOM;
    Letter a = {.text = g->text, .face = (unsigned)g->face, .mark = g->mark,
                .width = (int)ceilf((float)(g->width + 2 * LETTER_ROOM) * scale),
                .height = (int)ceilf((float)(g->height + 2 * LETTER_ROOM) * scale),
                .left = (g->left + room) * scale, .right = (g->right + room) * scale,
                .top = (g->top + room) * scale, .bottom = (g->bottom + room) * scale,
                .fill = colors[g->fill] | 0xff000000u,
                .edge = g->edge ? colors[g->edge] : 0, .edge_width = g->edge_width * scale, .soft = g->word,
                .drop = g->drop ? colors[g->drop] : 0, .drop_x = g->drop_x * scale, .drop_y = g->drop_y * scale};
    /* Dark ink on parchment has a shadow of nearly its own color, which
     * only makes it bold. */
    if (g->drop && fabsf(brightness(a.drop) - brightness(a.fill)) < 0.15f) {
        a.drop = 0;
        a.edge = a.fill;
        a.edge_width = 0.25f * scale;
        a.right += 0.4f * scale;
    }
    if (look != TEXT_CLEAR) return a;
    a.face = FACE_CLEAR;
    a.natural = !g->word;
    if (g->word) return a;
    /* An I with its bars needs more than the stroke it stands for, and a
     * dot should be seen. The original leaves room around both. */
    const float more = g->mark ? 0.4f * scale : a.right - a.left < 4 * scale ? scale : 0;
    a.left -= more;
    a.right += more;
    if (g->mark) {
        a.top -= more;
        a.bottom += more;
    }
    a.drop = 0;
    a.edge = 0;
    if (brightness(a.fill) > 0.25f) {
        a.fill = vivid(a.fill);
        a.edge = 0xff000000u;
        a.edge_width = 0.9f * scale;
    }
    return a;
}
