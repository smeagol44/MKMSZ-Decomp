/* Pictures cut up, turned and put together again. */
#include <byward/cutout.h>
#include <stdio.h>
#include <string.h>

#define CHECK(what) \
    do { \
        if (!(what)) { \
            fprintf(stderr, "line %d: %s\n", __LINE__, #what); \
            return 1; \
        } \
    } while (0)

static Cutout drawn(Easel *e, int width, int height, const char *dots)
{
    Cutout c = cutout_new(e, width, height);
    for (int i = 0; i < width * height; ++i) cutout_set(&c, i % width, i / width, dots[i] == '.' ? 0 : (uint8_t)(dots[i] - '0'));
    return c;
}

static bool is(const Cutout *c, int width, int height, const char *dots)
{
    if (c->width != width || c->height != height) return false;
    for (int i = 0; i < width * height; ++i)
        if (cutout_at(c, i % width, i / width) != (dots[i] == '.' ? 0 : dots[i] - '0')) return false;
    return true;
}

static unsigned colors(const Cutout *c)
{
    unsigned seen = 0;
    for (int i = 0; i < c->width * c->height; ++i) seen |= 1u << c->dots[i];
    return seen;
}

int main(void)
{
    Easel easel = {0}, *e = &easel;
    const Cutout l = drawn(e, 4, 4, "....1...1...122.");
    int first, last;
    Extent kept;
    CHECK(!cutout_at(&l, -1, 2) && !cutout_at(&l, 4, 0) && cutout_at(&l, 2, 3) == 2);
    CHECK(cutout_row(&l, 3, &first, &last) && first == 0 && last == 2 && !cutout_row(&l, 0, &first, &last));

    Cutout c = cutout_trim(e, &l, &kept);
    CHECK(is(&c, 3, 3, "1..1..122") && !kept.left && kept.top == 1 && kept.right == 3 && kept.bottom == 4);
    c = cutout_cut(e, &l, (Extent){-1, 2, 2, 5}); /* beyond the edges it is empty */
    CHECK(is(&c, 3, 3, ".1..12..."));
    Cutout to = drawn(e, 3, 3, "333333333");
    cutout_paste(&to, &c, 0, 1);
    CHECK(is(&to, 3, 3, "333313312"));

    /* Two pieces, one of them held together by a corner. */
    Cutout apart = drawn(e, 4, 3, "1..2.1.2...2");
    c = cutout_lift(e, &apart, 1, 1);
    CHECK(is(&c, 4, 3, "1....1......") && is(&apart, 4, 3, "...2...2...2"));
    c = cutout_lift(e, &apart, 0, 0);
    CHECK(is(&c, 4, 3, "............") && is(&apart, 4, 3, "...2...2...2"));

    /* A quarter counterclockwise around the middle of the middle dot, and four of them. */
    const Cutout odd = drawn(e, 5, 5, "............122............");
    c = cutout_turn(e, &odd, 90, 2.5, 2.5);
    CHECK(cutout_at(&c, 2, 2) == 1 && cutout_at(&c, 2, 1) == 2 && cutout_at(&c, 2, 0) == 2 && !cutout_at(&c, 3, 2));
    for (int i = 0; i < 3; ++i) c = cutout_turn(e, &c, 90, 2.5, 2.5);
    CHECK(!memcmp(c.dots, odd.dots, 25));

    c = cutout_grow(e, &l, 1);
    CHECK(c.width == 8 && c.height == 8 && cutout_at(&c, 0, 2) == 1 && cutout_at(&c, 5, 7) == 2);

    /* No turn makes a color that wasn't there, and a large one stays about as large. */
    Cutout block = cutout_new(e, 60, 60);
    for (int y = 20; y < 40; ++y)
        for (int x = 15; x < 45; ++x) cutout_set(&block, x, y, x < 30 ? 1 : 2);
    for (int way = 0; way < 3; ++way) {
        c = way == 0 ? cutout_turn(e, &block, 33, 30, 30) : way == 1 ? cutout_turn_smooth(e, &block, 33, 30, 30) : cutout_turn_whole(e, &block, 33);
        int dots = 0;
        for (int i = 0; i < c.width * c.height; ++i) dots += c.dots[i] != 0;
        CHECK(colors(&c) == 7 && dots > 570 && dots < 630);
    }

    /* Without memory nothing has dots, and nothing breaks. */
    const Cutout none = {0};
    c = cutout_turn(e, &none, 20, 0, 0);
    CHECK(!cutout_at(&c, 0, 0) && !cutout_row(&none, 0, &first, &last));
    CHECK(!easel.failed);
    easel_clear(e);
    puts("Cutouts: pieces, turns and sizes");
    return 0;
}
