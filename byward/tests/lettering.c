/* Letters from a font made here: an H that is a plain box 600 wide and 700
 * high, 100 from its left. So every pixel can be told in advance. */
#include <byward/lettering.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); return 1; } } while (0)

enum { TABLES = 7, FONT = 1024, WIDTH = 24, HEIGHT = 20 };
static size_t used;

static void put(uint8_t *p, unsigned v, int bytes)
{
    while (bytes--) *p++ = (uint8_t)(v >> 8 * bytes);
}

/* In the order of the alphabet, as the format asks. */
static uint8_t *table(uint8_t *font, int i, const char *name, unsigned size)
{
    uint8_t *entry = font + 12 + 16 * i, *at = font + used;
    memcpy(entry, name, 4);
    put(entry + 8, (unsigned)used, 4);
    put(entry + 12, size, 4);
    used += (size + 3) & ~3u;
    return at;
}

static void make(uint8_t *font)
{
    static const short points[4][2] = {{100, 0}, {100, 700}, {700, 700}, {700, 0}};
    put(font, 0x00010000, 4);
    put(font + 4, TABLES, 2);
    used = 12 + 16 * TABLES;
    uint8_t *t = table(font, 0, "cmap", 44);
    put(t + 2, 1, 2), put(t + 4, 3, 2), put(t + 6, 1, 2), put(t + 8, 12, 4);
    t += 12; /* format 4: H alone, then the end of the table */
    put(t, 4, 2), put(t + 2, 32, 2), put(t + 6, 4, 2), put(t + 8, 4, 2), put(t + 10, 1, 2);
    put(t + 14, 'H', 2), put(t + 16, 0xffff, 2), put(t + 20, 'H', 2), put(t + 22, 0xffff, 2);
    put(t + 24, 0x10000 - 'H' + 1, 2), put(t + 26, 1, 2);
    t = table(font, 1, "glyf", 40);
    put(t, 1, 2), put(t + 2, 100, 2), put(t + 6, 700, 2), put(t + 8, 700, 2), put(t + 10, 3, 2);
    memset(t + 14, 1, 4); /* all on the outline */
    for (int axis = 0; axis < 2; ++axis)
        for (int i = 0; i < 4; ++i)
            put(t + 18 + 8 * axis + 2 * i, (unsigned)(uint16_t)(points[i][axis] - (i ? points[i - 1][axis] : 0)), 2);
    t = table(font, 2, "head", 54);
    put(t + 18, 1000, 2), put(t + 50, 1, 2);
    t = table(font, 3, "hhea", 36);
    put(t + 4, 800, 2), put(t + 6, 0x10000 - 200, 2), put(t + 34, 2, 2);
    t = table(font, 4, "hmtx", 8);
    put(t, 500, 2), put(t + 4, 800, 2), put(t + 6, 100, 2);
    t = table(font, 5, "loca", 12);
    put(t + 8, 40, 4);
    t = table(font, 6, "maxp", 6);
    put(t, 0x00010000, 4), put(t + 4, 2, 2);
}

/* The color inside the box from x0, y0 to x1, y1, and nothing elsewhere. */
static bool only(const uint32_t *p, int x0, int y0, int x1, int y1, uint32_t color)
{
    for (int y = 0; y < HEIGHT; ++y)
        for (int x = 0; x < WIDTH; ++x)
            if (p[y * WIDTH + x] != (x >= x0 && x < x1 && y >= y0 && y < y1 ? color : 0)) {
                fprintf(stderr, "%d, %d is %08x\n", x, y, (unsigned)p[y * WIDTH + x]);
                return false;
            }
    return true;
}

int main(void)
{
    uint8_t *font = calloc(1, FONT);
    CHECK(font);
    make(font);
    const Asset file = {font, used};
    CHECK(used <= FONT && lettering_accepts(file));
    /* What isn't a font, or not all of one, is no font. */
    CHECK(!lettering_accepts((Asset){font, used - 8}) && !lettering_accepts((Asset){font, 40}) && !lettering_accepts((Asset){0}));
    CHECK(!lettering_accepts((Asset){(const unsigned char *)"PNG or something else", 21}));

    const Asset faces[2] = {file, {font, 40}};
    Lettering *l = lettering_open(faces, 2);
    CHECK(l && lettering_has(l, 0, "H") && !lettering_has(l, 0, "A") && !lettering_has(l, 1, "H") && !lettering_has(l, 7, "H"));
    const LetterSource source = lettering_source(l);
    Letter a = {.text = "H", .width = WIDTH, .height = HEIGHT, .left = 4, .right = 16, .top = 3, .bottom = 17, .fill = 0xff102030};
    const uint32_t *p = source.draw(source.context, &a);
    /* Stretched to the place it is given, or in its own proportions there. */
    CHECK(p && only(p, 4, 3, 16, 17, a.fill));
    CHECK(lettering_draw(l, &a) == p);
    a.natural = true;
    a.right = 20;
    p = lettering_draw(l, &a);
    CHECK(p && only(p, 6, 3, 18, 17, a.fill));
    /* A shadow lies below, a border around, both under the letter. */
    a.natural = false;
    a.right = 16;
    a.drop = 0xff0000ff;
    a.drop_x = 3;
    a.drop_y = 2;
    p = lettering_draw(l, &a);
    CHECK(p && p[5 * WIDTH + 8] == a.fill && p[18 * WIDTH + 18] == a.drop && !p[4 * WIDTH + 18] && !p[18 * WIDTH + 5]);
    a.drop = 0;
    a.edge = 0xff00ff00;
    a.edge_width = 2;
    p = lettering_draw(l, &a);
    CHECK(p && p[10 * WIDTH + 2] == a.edge && p[10 * WIDTH + 4] == a.fill && !p[10 * WIDTH] && p[1 * WIDTH + 8] == a.edge);
    /* Nothing to draw it with, or no such letter. */
    a.text = "HA";
    CHECK(!lettering_draw(l, &a));
    a.text = "\xc3";
    CHECK(!lettering_draw(l, &a) && !lettering_has(l, 0, a.text));
    a.text = "H";
    a.face = 1;
    CHECK(!lettering_draw(l, &a));
    lettering_close(l);
    free(font);
    puts("lettering ok");
    return 0;
}
