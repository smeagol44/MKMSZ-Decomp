#include <byward/cutout.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

void easel_clear(Easel *e)
{
    for (unsigned i = 0; i < e->count; ++i) free(e->sheet[i]);
    free(e->sheet);
    *e = (Easel){0};
}

Cutout cutout_new(Easel *e, int width, int height)
{
    enum { WIDEST = 1 << 14 };
    if (width <= 0 || height <= 0 || width > WIDEST || height > WIDEST) return (Cutout){0};
    if (e->count == e->room) {
        const unsigned more = e->room ? 2 * e->room : 64;
        void **grown = realloc(e->sheet, more * sizeof *grown);
        if (!grown) {
            e->failed = true;
            return (Cutout){0};
        }
        e->sheet = grown;
        e->room = more;
    }
    uint8_t *dots = calloc((size_t)width, (size_t)height);
    if (!dots) {
        e->failed = true;
        return (Cutout){0};
    }
    e->sheet[e->count++] = dots;
    return (Cutout){width, height, dots};
}

uint8_t cutout_at(const Cutout *c, int x, int y)
{
    return x < 0 || y < 0 || x >= c->width || y >= c->height ? 0 : c->dots[y * c->width + x];
}

void cutout_set(Cutout *c, int x, int y, uint8_t dot)
{
    if (x >= 0 && y >= 0 && x < c->width && y < c->height) c->dots[y * c->width + x] = dot;
}

bool cutout_row(const Cutout *c, int y, int *first, int *last)
{
    int a = 0, b = c->width - 1;
    while (a < c->width && !cutout_at(c, a, y)) ++a;
    while (b >= 0 && !cutout_at(c, b, y)) --b;
    *first = a;
    *last = b;
    return a <= b;
}

Extent cutout_extent(const Cutout *c)
{
    Extent e = {c->width, c->height, 0, 0};
    for (int y = 0, a, b; y < c->height; ++y) {
        if (!cutout_row(c, y, &a, &b)) continue;
        if (a < e.left) e.left = a;
        if (b + 1 > e.right) e.right = b + 1;
        if (y < e.top) e.top = y;
        e.bottom = y + 1;
    }
    return e.right > e.left ? e : (Extent){0};
}

Cutout cutout_cut(Easel *easel, const Cutout *c, Extent p)
{
    Cutout out = cutout_new(easel, p.right - p.left, p.bottom - p.top);
    cutout_paste(&out, c, -p.left, -p.top);
    return out;
}

Cutout cutout_trim(Easel *easel, const Cutout *c, Extent *kept)
{
    const Extent e = cutout_extent(c);
    if (kept) *kept = e;
    return cutout_cut(easel, c, e);
}

Cutout cutout_lift(Easel *easel, Cutout *c, int x, int y)
{
    Cutout piece = cutout_new(easel, c->width, c->height);
    if (!piece.dots || !cutout_at(c, x, y)) return piece;
    cutout_set(&piece, x, y, cutout_at(c, x, y));
    cutout_set(c, x, y, 0);
    for (bool more = true; more;) { /* down and up again, until nothing joins */
        more = false;
        for (int way = 0; way < 2; ++way)
            for (int i = 0; i < c->width * c->height; ++i) {
                const int at = way ? c->width * c->height - 1 - i : i, u = at % c->width, v = at / c->width;
                if (!c->dots[at]) continue;
                bool joins = false;
                for (int k = 0; k < 9 && !joins; ++k) joins = cutout_at(&piece, u + k % 3 - 1, v + k / 3 - 1) != 0;
                if (!joins) continue;
                piece.dots[at] = c->dots[at];
                c->dots[at] = 0;
                more = true;
            }
    }
    return piece;
}

void cutout_paste(Cutout *to, const Cutout *from, int x, int y)
{
    for (int v = 0; v < from->height; ++v)
        for (int u = 0; u < from->width; ++u) {
            const uint8_t dot = from->dots[v * from->width + u];
            if (dot) cutout_set(to, x + u, y + v, dot);
        }
}

/* ---- Turning ------------------------------------------------------------- */

/* Where a dot of the result comes from, in 65536ths, so that every machine
 * finds the same one. */
typedef struct {
    int64_t xx, xy, x, yx, yy, y;
} Turn;

static int64_t fixed(double v)
{
    return (int64_t)floor(v * 65536 + .5);
}

static Turn turn_of(double degrees, double from_x, double from_y, double to_x, double to_y)
{
    const double a = -degrees * 3.14159265358979323846 / 180, c = cos(a), s = sin(a);
    const double x = to_x - c * from_x - s * from_y, y = to_y + s * from_x - c * from_y;
    return (Turn){fixed(c), fixed(s), fixed(x + c * .5 + s * .5), fixed(-s), fixed(c), fixed(y - s * .5 + c * .5)};
}

static uint8_t turned(const Cutout *c, const Turn *t, int x, int y)
{
    return cutout_at(c, (int)((t->x + t->xx * x + t->xy * y) >> 16), (int)((t->y + t->yx * x + t->yy * y) >> 16));
}

Cutout cutout_turn(Easel *easel, const Cutout *c, double degrees, double x, double y)
{
    Cutout out = cutout_new(easel, c->width, c->height);
    const Turn t = turn_of(degrees, x, y, x, y);
    for (int v = 0; v < out.height; ++v)
        for (int u = 0; u < out.width; ++u) out.dots[v * out.width + u] = turned(c, &t, u, v);
    return out;
}

Cutout cutout_turn_whole(Easel *easel, const Cutout *c, double degrees)
{
    const double a = -degrees * 3.14159265358979323846 / 180, co = cos(a), si = sin(a), w = c->width, h = c->height;
    double left = 0, right = 0, top = 0, bottom = 0;
    for (int i = 0; i < 4; ++i) {
        const double x = (i & 1 ? w : 0) - w / 2, y = (i & 2 ? h : 0) - h / 2;
        const double u = co * x + si * y + w / 2, v = -si * x + co * y + h / 2;
        if (!i || u < left) left = u;
        if (!i || u > right) right = u;
        if (!i || v < top) top = v;
        if (!i || v > bottom) bottom = v;
    }
    const int wide = (int)ceil(right) - (int)floor(left), high = (int)ceil(bottom) - (int)floor(top);
    Cutout out = cutout_new(easel, wide, high);
    const Turn t = turn_of(degrees, wide / 2., high / 2., w / 2, h / 2);
    for (int v = 0; v < out.height; ++v)
        for (int u = 0; u < out.width; ++u) out.dots[v * out.width + u] = turned(c, &t, u, v);
    return out;
}

static Cutout twice(Easel *easel, const Cutout *c)
{
    Cutout out = cutout_new(easel, 2 * c->width, 2 * c->height);
    if (!out.dots) return out;
    for (int y = 0; y < c->height; ++y)
        for (int x = 0; x < c->width; ++x) {
            const uint8_t *p = &c->dots[y * c->width + x], here = *p;
            const uint8_t up = y ? p[-c->width] : here, down = y + 1 < c->height ? p[c->width] : here;
            const uint8_t left = x ? p[-1] : here, right = x + 1 < c->width ? p[1] : here;
            uint8_t *to = &out.dots[2 * y * out.width + 2 * x];
            const bool cross = left != right && up != down;
            to[0] = cross && left == up ? up : here;
            to[1] = cross && up == right ? right : here;
            to[out.width] = cross && down == left ? left : here;
            to[out.width + 1] = cross && right == down ? down : here;
        }
    return out;
}

Cutout cutout_grow(Easel *easel, const Cutout *c, int times)
{
    Cutout out = *c;
    while (times-- > 0) out = twice(easel, &out);
    return out;
}

Cutout cutout_turn_smooth(Easel *easel, const Cutout *c, double degrees, double x, double y)
{
    enum { TIMES = 3, LARGER = 1 << TIMES, MIDDLE = LARGER / 2 };
    if (fabs(degrees) < .01) return *c;
    const Cutout large = cutout_grow(easel, c, TIMES);
    Cutout out = cutout_new(easel, c->width, c->height);
    const Turn t = turn_of(degrees, x * LARGER + MIDDLE, y * LARGER + MIDDLE, x * LARGER + MIDDLE, y * LARGER + MIDDLE);
    for (int v = 0; v < out.height; ++v)
        for (int u = 0; u < out.width; ++u) out.dots[v * out.width + u] = turned(&large, &t, u * LARGER + MIDDLE, v * LARGER + MIDDLE);
    return out;
}
