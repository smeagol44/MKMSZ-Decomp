#include "poses.h"
#include <byward/cutout.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* This is the procedure of docs/soul-poses.md. Its measures are shares of a
 * picture's height or dots, and most of them were chosen by eye with the
 * owner, so change them only with the pictures in view. */

enum { RUN_MOST = 24, SETS = 2, REACH = 3, CLIMB = SETS * REACH, HANGS = 3, COLORS = 256, TEXT = 1 << 17 };
enum { GROUND = 119 }; /* how far this game's places lie above the ground */
typedef struct {
    double x, y;
} Point;

typedef struct {
    Easel easel;
    const char *folder;
    char *error;
    bool bad;
    JsonFile poses, animations, origins, character;
    SoulPicture colors;       /* the palette of the pictures, without dots */
    uint8_t same[COLORS];     /* the first color that looks the same */
    int raise;                /* what his ground differs from this game's */
    struct {
        char name[SOUL_ID];
        int x, y;
    } made[2 * CLIMB];
    unsigned count;
} Job;

static bool fail(Job *j, const char *format, ...)
{
    if (!j->bad) {
        va_list list;
        va_start(list, format);
        vsnprintf(j->error, SOUL_REASON, format, list);
        va_end(list);
    }
    j->bad = true;
    return false;
}

static int whole(double v)
{
    return (int)nearbyint(v); /* a half goes to the even neighbor */
}
static double least(double a, double b)
{
    return a < b ? a : b;
}
static double most(double a, double b)
{
    return a > b ? a : b;
}
static int share(const Cutout *c, double of)
{
    return (int)(c->height * of);
}
static double middle(int first, int last)
{
    return (first + last) / 2.;
}
static int by_size(const void *a, const void *b)
{
    const double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}
static double median(double *v, unsigned n)
{
    if (!n) return 0;
    qsort(v, n, sizeof *v, by_size);
    return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2;
}
static Point turned(double x, double y, double degrees)
{
    const double t = degrees * 3.14159265358979323846 / 180;
    return (Point){x * cos(t) + y * sin(t), -x * sin(t) + y * cos(t)};
}

/* ---- Files ------------------------------------------------------------------ */

static JsonFile read(Job *j, const char *name)
{
    char path[1300];
    size_t size = 0;
    snprintf(path, sizeof path, "%.1000s/%s", j->folder, name);
    uint8_t *data = soul_load(path, 1 << 22, &size);
    JsonFile out = data ? json_read((const char *)data, size) : (JsonFile){0};
    free(data);
    if (!out.root) fail(j, "%s can't be read.", name);
    return out;
}

static Point origin_of(const Job *j, const char *name)
{
    const Json *at = json_get(json_get(j->origins.root, "sprites"), name), *x = json_at(at, 0), *y = json_at(at, 1);
    return (Point){x ? x->number : 0, y ? y->number : 0};
}

/* A sprite without its empty edges. `origin` moves along. */
static Cutout sprite(Job *j, const char *name, Point *origin)
{
    char path[1300], reason[SOUL_REASON];
    size_t size = 0;
    SoulPicture p = {0};
    snprintf(path, sizeof path, "%.1000s/sprites/%.100s.png", j->folder, name ? name : "");
    uint8_t *data = name ? soul_load(path, SOUL_LARGEST, &size) : NULL;
    if (!data || !soul_png_read(data, size, &p, reason) || !p.colors) {
        free(data);
        free(p.pixels);
        fail(j, "The sprite %s has to be a PNG with a palette.", name ? name : "?");
        return (Cutout){0};
    }
    free(data);
    if (!j->colors.colors) {
        j->colors = p;
        j->colors.pixels = NULL;
        for (int i = 0; i < p.colors; ++i) {
            j->same[i] = (uint8_t)i;
            for (int k = 1; k < i && j->same[i] == i; ++k)
                if (!memcmp(p.palette[i], p.palette[k], 3)) j->same[i] = (uint8_t)k;
        }
    }
    Cutout c = cutout_new(&j->easel, p.width, p.height);
    for (int i = 0; i < c.width * c.height; ++i) c.dots[i] = p.pixels[i] < j->colors.colors ? j->same[p.pixels[i]] : 0;
    free(p.pixels);
    Extent kept;
    c = cutout_trim(&j->easel, &c, &kept);
    if (!c.dots) fail(j, "The sprite %s is empty.", name);
    if (origin) {
        const Point at = origin_of(j, name);
        *origin = (Point){at.x - kept.left, at.y - kept.top};
    }
    return c;
}

/* The pictures of an animation, one after the other. */
static unsigned shown(const Job *j, const char *animation, const char *names[RUN_MOST])
{
    unsigned n = 0;
    const Json *phases = json_get(j->animations.root, animation);
    for (const Json *phase = phases && phases->kind == JSON_LIST ? phases->first : NULL; phase; phase = phase->next)
        for (const Json *one = phase->kind == JSON_LIST ? phase->first : NULL; one && n < RUN_MOST; one = one->next) {
            const char *name = one->kind == JSON_TEXT ? one->text : json_text(one, "show", json_text(one, "quick", NULL));
            if (name) names[n++] = name;
        }
    return n;
}

static void keep(Job *j, const char *animation, unsigned number, const Cutout *c, double x, double y)
{
    SoulPicture p = j->colors;
    /* The game measures some poses by the size of the picture, in steps of 4. */
    p.width = c->width;
    p.height = c->height;
    p.pixels = c->dots;
    char path[1300];
    size_t size = 0;
    if (j->bad || !c->dots || j->count == sizeof j->made / sizeof *j->made) {
        fail(j, "The pose %s can't be made.", animation);
        return;
    }
    snprintf(j->made[j->count].name, SOUL_ID, "%.30s-%u", animation, number);
    snprintf(path, sizeof path, "%.1000s/sprites/%s.png", j->folder, j->made[j->count].name);
    uint8_t *data = soul_png_write(&p, &size);
    if (!data || !soul_save(path, data, size)) fail(j, "%s can't be written.", path);
    free(data);
    j->made[j->count].x = whole(x);
    j->made[j->count++].y = whole(y);
}

typedef struct {
    char *text;
    size_t size;
} Text;
static void add(Text *t, const char *format, ...)
{
    va_list list;
    va_start(list, format);
    const int n = vsnprintf(t->text + t->size, TEXT - t->size, format, list);
    va_end(list);
    if (n > 0 && t->size + (size_t)n < TEXT) t->size += (size_t)n;
}

/* origins.json with the new ones in it. */
static void keep_origins(Job *j)
{
    Text t = {malloc(TEXT), 0};
    char path[1300];
    if (!t.text) {
        fail(j, "no memory");
        return;
    }
    add(&t, "{");
    for (const Json *folder = j->origins.root->first; folder; folder = folder->next) {
        const bool sprites = !strcmp(folder->key, "sprites");
        const char *comma = "";
        add(&t, "%s\n  \"%s\": {", folder == j->origins.root->first ? "" : ",", folder->key);
        for (const Json *row = folder->first; row; row = row->next) {
            bool again = false;
            for (unsigned i = 0; sprites && i < j->count; ++i) again |= !strcmp(j->made[i].name, row->key);
            if (again || row->count != 2) continue;
            add(&t, "%s\n    \"%s\": [%g, %g]", comma, row->key, row->first->number, row->first->next->number);
            comma = ",";
        }
        for (unsigned i = 0; sprites && i < j->count; ++i, comma = ",") add(&t, "%s\n    \"%s\": [%d, %d]", comma, j->made[i].name, j->made[i].x, j->made[i].y);
        add(&t, "\n  }");
    }
    add(&t, "\n}\n");
    snprintf(path, sizeof path, "%.1000s/origins.json", j->folder);
    if (t.size + 1 >= TEXT || !soul_save(path, t.text, t.size)) fail(j, "%s can't be written.", path);
    free(t.text);
}

/* ---- Parts of a body --------------------------------------------------------- */

/* He runs to the right with an arm ahead of him: how he holds on to something
 * once he is turned upright. */
typedef struct {
    Cutout body, upper;     /* the picture, and what is left of it above the waist */
    Point waist, neck, fist;
    double hips;            /* where legs hang from */
} Runner;

static const double WAIST = .45, NECK = .14;
enum { SEAM = 4 }; /* the body fades into the legs in so many rows on both sides */

/* Takes away what is left of other parts: specks, and pieces that hang in the
 * air behind him, like the foot of a leg that isn't there any more. */
static void tidy(Easel *e, Cutout *c, double behind)
{
    enum { SPECK = 2 };
    const Cutout all = cutout_cut(e, c, (Extent){0, 0, c->width, c->height});
    Cutout rest = cutout_cut(e, c, (Extent){0, 0, c->width, c->height}), body = {0};
    int most_dots = 0;
    memset(c->dots, 0, c->dots ? (size_t)c->width * (size_t)c->height : 0);
    for (int i = 0; all.dots && rest.dots && i < all.width * all.height; ++i) {
        if (!rest.dots[i]) continue;
        const Cutout piece = cutout_lift(e, &rest, i % all.width, i / all.width);
        if (!piece.dots) return;
        int dots = 0;
        for (int k = 0; k < all.width * all.height; ++k) dots += piece.dots[k] != 0;
        if (dots > most_dots) most_dots = dots, body = piece;
        if (dots > SPECK && cutout_extent(&piece).right > behind) cutout_paste(c, &piece, 0, 0);
    }
    cutout_paste(c, &body, 0, 0);
}

static Runner runner(Easel *e, Cutout body)
{
    static const uint8_t threshold[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    Runner r = {.body = body};
    const int w = body.width, waist = share(&body, WAIST), neck = share(&body, NECK);
    int left, right, a, b;
    if (!cutout_row(&body, waist, &left, &right) || !cutout_row(&body, neck, &a, &b)) return r;
    r.neck = (Point){middle(a, b), neck};
    r.waist = (Point){middle(left, right), waist};
    /* The fist: the foremost dots between shoulder and hip. */
    const int from = share(&body, .2), to = share(&body, .54);
    int front = 0;
    double sum = 0;
    unsigned n = 0;
    for (int y = from; y < to; ++y)
        if (cutout_row(&body, y, &a, &b) && b > front) front = b;
    for (int y = from; y < to; ++y)
        if (cutout_at(&body, front, y) || (front > 0 && cutout_at(&body, front - 1, y))) sum += y, ++n;
    const double height = n ? sum / n : from;
    sum = n = 0;
    for (int y = from; y < to; ++y)
        for (int x = front - 5; x <= front; ++x)
            if (cutout_at(&body, x, y) && fabs(y - height) <= 6) sum += y, ++n;
    r.fist = (Point){front - 2, n ? sum / n : height};
    /* The other hand, if it's behind him. */
    const int low = share(&body, .36), high = share(&body, .5);
    int back = w;
    double behind_x = 0, behind_y = -1;
    for (int y = low; y < high; ++y)
        if (cutout_row(&body, y, &a, &b) && a < back) back = a;
    if (back < left - 4) {
        sum = n = 0;
        for (int y = low; y < high; ++y)
            if (cutout_at(&body, back, y) || cutout_at(&body, back + 1, y)) sum += y, ++n;
        behind_x = back + 2;
        behind_y = n ? sum / n : -1;
    }
    /* Everything above the waist, with an uneven edge, and with the hands
     * where they reach below it. */
    r.upper = cutout_new(e, w, share(&body, .62));
    for (int y = 0; y < r.upper.height; ++y)
        for (int x = 0; x < w; ++x) {
            const uint8_t dot = cutout_at(&body, x, y);
            bool stays = y < waist + 1;
            if (waist - SEAM <= y && y <= waist + SEAM && left - 1 <= x && x <= right + 1) {
                const int shift = (x * 37 + 11) % 5 - 2;
                stays = threshold[y % 4][x % 4] / 16. >= (y - (waist - SEAM) + shift) / (2. * SEAM + 1);
            }
            stays |= r.fist.y > waist - 4 && x >= r.fist.x - 7 && y <= r.fist.y + 5;
            stays |= behind_y > waist - 4 && x <= behind_x + 6 && y <= behind_y + 5;
            if (dot && stays) cutout_set(&r.upper, x, y, dot);
        }
    tidy(e, &r.upper, left);
    /* A forearm in the row of the waist would push the legs aside. */
    r.hips = r.waist.x;
    if (fabs(r.fist.y - waist) <= 4) {
        int narrowest = w + 1;
        for (int y = share(&body, .44); y < share(&body, .56); ++y) {
            int wide = 0, wide_at = 0;
            for (int x = 0; x < w; ++x) {
                const int start = x;
                while (x < w && cutout_at(&body, x, y)) ++x;
                if (x - start > wide) wide = x - start, wide_at = start;
            }
            if (wide && wide < narrowest) {
                narrowest = wide;
                r.hips = middle(wide_at, wide_at + wide - 1);
            }
        }
    }
    return r;
}

static Point held(const Runner *r)
{
    return (Point){r->fist.x - r->waist.x, r->fist.y - r->waist.y};
}

/* The angle from upright of the line that an arm's fists lie on. */
static double line_of(const Point *p, unsigned n)
{
    double x = 0, y = 0, xx = 0, yy = 0, xy = 0;
    for (unsigned i = 0; i < n; ++i) x += p[i].x / n, y += p[i].y / n;
    for (unsigned i = 0; i < n; ++i) {
        xx += (p[i].x - x) * (p[i].x - x);
        yy += (p[i].y - y) * (p[i].y - y);
        xy += (p[i].x - x) * (p[i].y - y);
    }
    const double angle = .5 * atan2(2 * xy, xx - yy);
    double vx = cos(angle), vy = sin(angle);
    if (vy < 0) vx = -vx, vy = -vy;
    return atan2(vx, vy) * 180 / 3.14159265358979323846;
}

/* Feet that hang down instead of standing. */
static Cutout dangling(Easel *e, const Cutout *body, double degrees)
{
    const int w = body->width, h = body->height, feet = (int)most(4, share(body, .09)), ankle = h - feet;
    int a, b;
    const double x = cutout_row(body, ankle, &a, &b) ? middle(a, b) : w / 2.;
    Cutout out = cutout_new(e, w + 2 * feet, h + 2 * feet), low = cutout_new(e, out.width, out.height);
    const Cutout top = cutout_cut(e, body, (Extent){0, 0, w, ankle}), bottom = cutout_cut(e, body, (Extent){0, ankle, w, h});
    cutout_paste(&out, &top, feet, 0);
    cutout_paste(&low, &bottom, feet, ankle);
    low = cutout_turn(e, &low, -degrees, feet + x, ankle);
    cutout_paste(&out, &low, 0, 0);
    return cutout_trim(e, &out, NULL);
}

/* The legs of somebody who stands with his arms at his sides, from a little
 * above the waist on. The arms hide the thighs, so those are filled from the
 * legs below, within the outline that he had. */
static Cutout legs_of(Easel *e, const Cutout *body, double *hips)
{
    const int w = body->width, h = body->height, waist = share(body, WAIST), clear = share(body, .62), high = h - (waist - SEAM);
    int first, last, a, front, thigh;
    *hips = 0;
    if (!cutout_row(body, waist, &first, &front) || !cutout_row(body, clear, &a, &thigh)) return (Cutout){0};
    *hips = middle(first, front);
    Cutout seen = cutout_cut(e, body, (Extent){0, clear, w, h}), out = cutout_new(e, w, high);
    seen = cutout_grow(e, &seen, 3);
    for (int i = 0; i < high && out.dots && seen.dots; ++i) {
        const int y = waist - SEAM + i;
        int row = y < waist ? waist : y;
        if (row > h - 1) row = h - 1;
        if (!cutout_row(body, row, &first, &last)) continue;
        if (y < clear) last = whole(front + (thigh - front) * most(0, y - waist) / most(1, clear - waist));
        const int from = (int)least(seen.height - 1, (i + .5) / high * seen.height);
        int l, r;
        if (last < first || !cutout_row(&seen, from, &l, &r)) continue;
        for (int x = first; x <= last; ++x) {
            const int at = (int)(l + (x - first + .5) / (last - first + 1) * (r - l + 1));
            cutout_set(&out, x, i, cutout_at(&seen, at < l ? l : at > r ? r : at, from));
        }
    }
    return out;
}

/* ---- Another head -------------------------------------------------------------- */

/* Rayden runs with his face in the dark of his hat. Everything of a head: the
 * light hat, the dark below it, and with `face` all that isn't clothes. */
enum { NO_DOT, LIGHT, DARK, CLOTHES, SHIRT };
static int look_of(const Job *j, uint8_t dot)
{
    if (!dot) return NO_DOT;
    int c[3];
    for (int k = 0; k < 3; ++k) c[k] = (j->colors.palette[dot][k] >> 3) * 255 / 31;
    if (c[2] > c[0] + 40 && c[1] > c[0] + 20) return CLOTHES;
    if (c[0] + c[1] + c[2] < 180) return DARK;
    static const uint8_t shirt[3][3] = {{213, 197, 164}, {246, 246, 246}, {246, 230, 197}};
    for (int i = 0; i < 3; ++i)
        if (c[0] == shirt[i][0] && c[1] == shirt[i][1] && c[2] == shirt[i][2]) return SHIRT;
    return LIGHT;
}

typedef struct {
    Cutout all;
    double angle; /* of the hat */
    Point middle;
} Head;
static void spread(const Job *j, const Cutout *body, Cutout *seen, Cutout *all, const bool *hats, int rows, int x, int y)
{
    for (int v = y - 1; v <= y + 1; ++v)
        for (int u = x - 1; u <= x + 1; ++u) {
            const uint8_t dot = v < rows ? cutout_at(body, u, v) : 0;
            if (!dot || cutout_at(seen, u, v) || !hats[dot]) continue;
            cutout_set(seen, u, v, 1);
            cutout_set(all, u, v, 1);
            spread(j, body, seen, all, hats, rows, u, v);
        }
}
static Head head_of(Job *j, const Cutout *body, int rows, bool face)
{
    const int w = body->width;
    Head out = {.all = cutout_new(&j->easel, w, rows)};
    Cutout hat = cutout_new(&j->easel, w, rows);
    bool hats[COLORS] = {false};
    int brim = -1, left = w, right = 0, lowest = 0;
    double n = 0, x0 = 0, y0 = 0, xx = 0, yy = 0, xy = 0;
    for (int y = 0; y < rows; ++y) {
        int light = 0, dark = 0, all = 0;
        for (int x = 0; x < w; ++x) {
            const int look = look_of(j, cutout_at(body, x, y));
            light += look == LIGHT || look == SHIRT;
            dark += look == DARK;
            all += look != NO_DOT;
        }
        if (brim < 0 && dark && light < all * .5) brim = y;
        for (int x = 0; x < w; ++x) {
            const uint8_t dot = cutout_at(body, x, y);
            const int look = look_of(j, dot);
            if (look == NO_DOT || look == CLOTHES) continue;
            if (brim < 0 || y <= brim + 1) {
                cutout_set(&out.all, x, y, 1);
                if (look == DARK) continue;
                cutout_set(&hat, x, y, 1);
                hats[dot] = true;
                if (x < left) left = x;
                if (x > right) right = x;
                lowest = y;
                ++n, x0 += x, y0 += y;
            } else if (look == DARK || (face && look != SHIRT))
                cutout_set(&out.all, x, y, 1);
        }
    }
    if (!n) return out;
    x0 /= n, y0 /= n;
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < w; ++x) {
            /* Below the hat only what is under the front of it: no shoulder. */
            if (face && y > lowest && x < left + .2 * (right - left)) cutout_set(&out.all, x, y, 0);
            if (cutout_at(&hat, x, y)) xx += (x - x0) * (x - x0), yy += (y - y0) * (y - y0), xy += (x - x0) * (y - y0);
        }
    out.angle = .5 * atan2(2 * xy, xx - yy) * 180 / 3.14159265358979323846;
    out.middle = (Point){x0, y0};
    if (!face) {
        Cutout seen = cutout_cut(&j->easel, &hat, (Extent){0, 0, w, rows});
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < w; ++x)
                if (cutout_at(&hat, x, y)) spread(j, body, &seen, &out.all, hats, rows, x, y);
    }
    return out;
}

static void change_head(Job *j, Runner *r, const Cutout *from)
{
    enum { EDGE = 30 };
    const Head was = head_of(j, &r->body, share(&r->body, .22), false), now = head_of(j, from, share(from, .21), true);
    Cutout head = cutout_new(&j->easel, from->width + 2 * EDGE, from->height + 2 * EDGE);
    for (int y = 0; y < now.all.height; ++y)
        for (int x = 0; x < now.all.width; ++x)
            if (cutout_at(&now.all, x, y)) cutout_set(&head, x + EDGE, y + EDGE, cutout_at(from, x, y));
    head = cutout_turn_smooth(&j->easel, &head, now.angle - was.angle, EDGE + now.middle.x, EDGE + now.middle.y);
    for (int y = 0; y < was.all.height; ++y)
        for (int x = 0; x < was.all.width; ++x)
            if (cutout_at(&was.all, x, y)) cutout_set(&r->upper, x, y, 0);
    cutout_paste(&r->upper, &head, whole(was.middle.x - now.middle.x - EDGE), whole(was.middle.y - now.middle.y - EDGE));
}

/* ---- Climbing a rope -------------------------------------------------------------- */

/* Which pictures of a run show an arm on its way from high in front down to
 * the hip: for each arm three, the highest first. */
static bool pick(const Runner *run, int n, int set[SETS][REACH])
{
    double y[RUN_MOST];
    int cross[RUN_MOST], crosses = 0, arc[RUN_MOST][2], arcs = 0;
    if (n < 4) return false;
    for (int i = 0; i < n; ++i) y[i] = held(&run[i]).y;
    for (int i = 0; i < n; ++i)
        if (y[i] > -8 && y[i] >= y[(i + n - 1) % n] && y[i] >= y[(i + 1) % n]) cross[crosses++] = i;
    if (crosses < 2) {
        int a = 0, b = -1;
        for (int i = 1; i < n; ++i)
            if (y[i] > y[a]) a = i;
        for (int i = 0; i < n; ++i) {
            const int apart = (i - a + n) % n < (a - i + n) % n ? (i - a + n) % n : (a - i + n) % n;
            if (apart >= n / 3 && (b < 0 || y[i] > y[b])) b = i;
        }
        cross[0] = a < b ? a : b;
        cross[1] = a < b ? b : a;
        crosses = 2;
    }
    for (int k = 0; k < crosses; ++k) {
        const int from = (cross[k] + 1) % n, count = (cross[(k + 1) % crosses] - from + n) % n;
        if (count) arc[arcs][0] = from, arc[arcs++][1] = count;
    }
    if (arcs < SETS) return false;
    /* The two that reach highest, in the order of the run. */
    int top[RUN_MOST], best[SETS] = {-1, -1};
    for (int k = 0; k < arcs; ++k) {
        top[k] = arc[k][0];
        for (int i = 0; i < arc[k][1]; ++i)
            if (y[(arc[k][0] + i) % n] < y[top[k]]) top[k] = (arc[k][0] + i) % n;
        if (best[0] < 0 || y[top[k]] < y[top[best[0]]]) best[1] = best[0], best[0] = k;
        else if (best[1] < 0 || y[top[k]] < y[top[best[1]]]) best[1] = k;
    }
    if (arc[best[1]][0] < arc[best[0]][0]) {
        const int other = best[0];
        best[0] = best[1];
        best[1] = other;
    }
    for (int s = 0; s < SETS; ++s) {
        int high = arc[best[s]][0];
        while (y[high] > .75 * y[top[best[s]]]) high = (high + 1) % n;
        for (int k = 0; k < REACH; ++k) set[s][k] = (high - k + n) % n;
    }
    return true;
}

/* How far his fist is from his chest once he leans. */
static double gap_of(const Runner *r, double lean)
{
    double front[256];
    unsigned n = 0;
    for (int y = share(&r->body, .2), a, b; y < share(&r->body, .4) && n < 256; ++y)
        if (fabs(y - r->fist.y) >= 7 && cutout_row(&r->body, y, &a, &b)) front[n++] = turned(b - r->waist.x, y - r->waist.y, lean).x;
    return turned(held(r).x, held(r).y, lean).x - median(front, n);
}

/* A longer or shorter forearm: only its rows change. */
static Cutout reaching(Easel *e, const Runner *r, double gap, double wanted, double lean)
{
    const int fist = (int)r->fist.y;
    int elbow = r->body.width;
    for (int y = fist - 10, a, b; y < fist + 7; ++y)
        if (cutout_row(&r->body, y, &a, &b) && b < elbow) elbow = b;
    const double need = (gap - wanted) / cos(lean * 3.14159265358979323846 / 180);
    const double scale = most(.4, least(1.6, 1 - need / most(1, r->fist.x - elbow)));
    const int wide = r->body.width + (int)most(0, (r->body.width - elbow) * (scale - 1)) + 2;
    Cutout out = cutout_cut(e, &r->body, (Extent){0, 0, wide, r->body.height});
    for (int y = fist - 5; y < fist + 6; ++y)
        for (int x = elbow + 1; x < wide; ++x) cutout_set(&out, x, y, cutout_at(&r->body, whole(elbow + (x - elbow) / scale), y));
    return out;
}

/* A number of a plan, at most `limit` in either direction. */
static double told_number(Job *j, const Json *plan, const char *key, double limit, double normal)
{
    const Json *told = json_get(plan, key);
    if (!told) return normal;
    if (told->kind == JSON_NUMBER && fabs(told->number) <= limit) return told->number;
    fail(j, "\"%s\" has to be a number from %g to %g.", key, -limit, limit);
    return normal;
}

static void climb(Job *j, const char *name, const Json *plan)
{
    enum { EDGE = 90 };
    static const double HEAD_UP = 15, LEAN_MOST = 30, LEAN_CLAMP = 40, CLOSE_ENOUGH = 1.5;
    Easel *e = &j->easel;
    const char *run_names[RUN_MOST], *head_name = json_text(plan, "head", NULL);
    const char *running = json_text(plan, "run", "run");
    const Json *told = json_get(plan, "reaches");
    const int all = (int)shown(j, running, run_names);
    int n = 0;
    for (int i = 0, k; i < all; ++i) { /* one that stays longer is there several times */
        for (k = 0; k < n && strcmp(run_names[k], run_names[i]); ++k) {}
        if (k == n) run_names[n++] = run_names[i];
    }
    if (!n) fail(j, "\"%s\" is made out of \"%s\", which shows nothing.", name, running);
    Runner run[RUN_MOST];
    int set[SETS][REACH];
    for (int i = 0; i < n && !j->bad; ++i) {
        run[i] = runner(e, sprite(j, run_names[i], NULL));
        if (!run[i].upper.dots) fail(j, "%s can't be told apart into its parts.", run_names[i]);
    }
    if (j->bad) return;
    if (!told && !pick(run, n, set)) {
        fail(j, "The run doesn't show how he reaches: \"%s\" needs \"reaches\".", name);
        return;
    }
    for (int s = 0; told && s < SETS; ++s)
        for (int k = 0; k < REACH; ++k) {
            const Json *one = json_at(json_at(told, (unsigned)s), (unsigned)k);
            const bool there = one && one->kind == JSON_NUMBER && one->number >= 1 && one->number <= n;
            set[s][k] = there ? (int)one->number - 1 : 0;
            if (!there) {
                fail(j, "\"reaches\" of \"%s\" has to be two lists of three pictures of the run, counted from 1.", name);
                return;
            }
        }
    Runner part[CLIMB];
    double angle = 0;
    for (int s = 0; s < SETS; ++s) {
        Point fist[REACH];
        for (int k = 0; k < REACH; ++k) {
            part[s * REACH + k] = run[set[s][k]];
            fist[k] = held(&run[set[s][k]]);
        }
        angle += line_of(fist, REACH) / SETS;
    }
    angle = least(fabs(most(-LEAN_CLAMP, least(LEAN_CLAMP, angle))), LEAN_MOST);
    const double lean = told_number(j, plan, "lean", 90, angle);
    /* All of them as far from the rope. The arm of the second set starts from
     * the far shoulder, which makes the chest look closer than it is. */
    double gap[CLIMB], sorted[CLIMB];
    for (int i = 0; i < CLIMB; ++i) sorted[i] = gap[i] = gap_of(&part[i], lean);
    const double usual = median(sorted, CLIMB), nearer = told_number(j, plan, "nearer", 40, 4);
    for (int i = 0; i < CLIMB; ++i) {
        const double wanted = i == REACH ? usual - nearer : usual;
        if (fabs(gap[i] - wanted) > CLOSE_ENOUGH) part[i] = runner(e, reaching(e, &part[i], gap[i], wanted, lean));
    }
    double hips;
    Cutout legs = sprite(j, json_text(plan, "legs", "side-1"), NULL);
    legs = dangling(e, &legs, 60);
    legs = legs_of(e, &legs, &hips);
    const Cutout other_head = head_name ? sprite(j, head_name, NULL) : (Cutout){0};
    const char *stance[RUN_MOST];
    Point stands = {0};
    const Cutout standing = shown(j, "stance", stance) ? sprite(j, stance[0], &stands) : (Cutout){0};
    if (j->bad) return;
    const double feet = standing.height - stands.y + 12; /* he hangs so far below where he'd stand */
    for (int i = 0; i < CLIMB; ++i) {
        Runner *r = &part[i];
        if (other_head.dots) change_head(j, r, &other_head);
        Cutout pad = cutout_new(e, r->upper.width + 2 * EDGE, r->upper.height + 2 * EDGE), head = cutout_new(e, pad.width, pad.height);
        cutout_paste(&pad, &r->upper, EDGE, EDGE);
        const int neck = EDGE + (int)r->neck.y;
        const Cutout above = cutout_cut(e, &pad, (Extent){0, 0, pad.width, neck + 2}), below = cutout_cut(e, &pad, (Extent){0, neck, pad.width, pad.height});
        cutout_paste(&head, &above, 0, 0);
        head = cutout_turn_smooth(e, &head, HEAD_UP, EDGE + r->neck.x, neck);
        pad = cutout_new(e, pad.width, pad.height);
        cutout_paste(&pad, &below, 0, neck);
        cutout_paste(&pad, &head, 0, 0);
        const Point waist = {EDGE + r->waist.x, EDGE + r->waist.y};
        pad = cutout_turn_smooth(e, &pad, lean, waist.x, waist.y);
        const Point fist = turned(held(r).x, held(r).y, lean), hang = turned(r->hips - r->waist.x, 0, lean);
        Cutout whole_body = cutout_new(e, pad.width + legs.width + 40, pad.height + legs.height + 40);
        cutout_paste(&whole_body, &legs, whole(waist.x + hang.x - hips), whole(waist.y + hang.y) - SEAM);
        cutout_paste(&whole_body, &pad, 0, 0);
        tidy(e, &whole_body, 0);
        Extent kept;
        const Cutout done = cutout_trim(e, &whole_body, &kept);
        keep(j, name, (unsigned)i + 1, &done, waist.x + fist.x - kept.left, done.height - feet);
    }
}

/* ---- Hanging from a ledge ------------------------------------------------------------ */

/* The arm of a punch, straight ahead of him. */
static Cutout arm_of(Easel *e, const Cutout *body, double place)
{
    const int w = body->width, h = body->height;
    int front = 0, first = h, last = 0, a, b;
    for (int y = share(body, .45); y < share(body, .65); ++y)
        if (cutout_row(body, y, &a, &b) && b > front) front = b;
    const int from = front + 10 < w - 1 ? front + 10 : w - 1;
    for (int y = 0; y < share(body, .55); ++y)
        if (cutout_row(body, y, &a, &b) && b >= from) {
            if (y < first) first = y;
            last = y;
        }
    const Cutout out = cutout_cut(e, body, (Extent){(int)place + 8, first > 1 ? first - 1 : 0, w, last + 2 < h ? last + 2 : h});
    return cutout_trim(e, &out, NULL);
}

static void hang(Job *j, const char *name, const Json *plan)
{
    enum { EDGE = 20 };
    static const double HEAD_UP = 30, SWING = 3;
    Easel *e = &j->easel;
    const char *names[RUN_MOST], *arm_name = json_text(plan, "arm", NULL);
    Point place = {0};
    Cutout arm = {0}, body = sprite(j, json_text(plan, "body", "side-1"), NULL);
    for (int i = 0, n = arm_name ? 0 : (int)shown(j, "low-punch", names); i < n; ++i) {
        Point at;
        const Cutout c = sprite(j, names[i], &at);
        if (c.width >= arm.width) arm = c, place = at;
    }
    if (arm_name) arm = sprite(j, arm_name, &place);
    if (j->bad) return;
    arm = arm_of(e, &arm, place.x);
    arm = cutout_turn_whole(e, &arm, 70);
    arm = cutout_trim(e, &arm, NULL);
    int shoulder = share(&body, .19), a = 0, b = 0;
    body = dangling(e, &body, 60);
    /* His head goes up around the neck. */
    const int neck = share(&body, NECK), before = body.height;
    cutout_row(&body, neck, &a, &b);
    Cutout pad = cutout_new(e, body.width + 2 * EDGE, body.height + 2 * EDGE), head = cutout_new(e, pad.width, pad.height);
    const Cutout below = cutout_cut(e, &body, (Extent){0, neck, body.width, body.height}), above = cutout_cut(e, &body, (Extent){0, 0, body.width, neck + 2});
    cutout_paste(&pad, &below, EDGE, EDGE + neck);
    cutout_paste(&head, &above, EDGE, EDGE);
    head = cutout_turn(e, &head, HEAD_UP, EDGE + middle(a, b), EDGE + neck);
    cutout_paste(&pad, &head, 0, 0);
    body = cutout_trim(e, &pad, NULL);
    shoulder += body.height - before;
    if (!cutout_row(&body, shoulder, &a, &b)) {
        fail(j, "\"%s\" finds no shoulder.", name);
        return;
    }
    const int shoulder_x = (a + b) / 2;
    int left = arm.width, right = 0;
    for (int y = arm.height - 6; y < arm.height; ++y)
        if (cutout_row(&arm, y, &a, &b)) left = a < left ? a : left, right = b > right ? b : right;
    Cutout all = cutout_new(e, body.width + 2 * arm.width, body.height + arm.height);
    cutout_paste(&all, &arm, arm.width + shoulder_x - (left + right) / 2, shoulder + 10);
    cutout_paste(&all, &body, arm.width, arm.height);
    all = cutout_trim(e, &all, NULL);
    pad = cutout_new(e, all.width + 2 * EDGE, all.height + EDGE);
    cutout_paste(&pad, &all, EDGE, EDGE / 2);
    /* He swings around the hand. */
    const int top = cutout_extent(&pad).top;
    double sum = 0, n = 0;
    for (int x = 0; x < pad.width; ++x)
        if (cutout_at(&pad, x, top + 2)) sum += x, ++n;
    const double hand = n ? sum / n : pad.width / 2.;
    for (int i = 0; i < HANGS; ++i) {
        const Cutout swung = cutout_turn_smooth(e, &pad, i == 1 ? -SWING : i == 2 ? SWING : 0, hand, top);
        Extent kept;
        const Cutout done = cutout_trim(e, &swung, &kept);
        /* The hand has to stay at the ledge, whoever he is. */
        keep(j, name, (unsigned)i + 1, &done, hand - kept.left - 6, top - kept.top + 5 - j->raise);
    }
}

/* ---- All of them ----------------------------------------------------------------------- */

bool poses_make(const char *folder, char error[SOUL_REASON])
{
    static const struct {
        const char *name;
        void (*make)(Job *, const char *, const Json *);
    } makers[] = {{"climb", climb}, {"hang", hang}};
    Job job = {.folder = folder, .error = error}, *j = &job;
    char path[1300];
    size_t size;
    *error = 0;
    snprintf(path, sizeof path, "%.1000s/%s", folder, POSES_FILE);
    uint8_t *there = soul_load(path, 1 << 20, &size);
    free(there);
    if (!there) return true;
    j->poses = read(j, POSES_FILE);
    j->animations = read(j, "animations.json");
    j->origins = read(j, "origins.json");
    j->character = read(j, "character.json");
    if (!j->bad) j->raise = (int)(json_get(j->character.root, "ground") ? json_get(j->character.root, "ground")->number : GROUND) - GROUND;
    for (const Json *plan = j->bad ? NULL : j->poses.root->first; plan && !j->bad; plan = plan->next) {
        const char *how = json_text(plan, "make", "");
        unsigned i = 0;
        while (i < sizeof makers / sizeof *makers && strcmp(makers[i].name, how)) ++i;
        if (i == sizeof makers / sizeof *makers) fail(j, "%s: \"%s\" has no way to be made.", POSES_FILE, plan->key);
        else makers[i].make(j, plan->key, plan);
        if (j->easel.failed) fail(j, "no memory");
        easel_clear(&j->easel);
    }
    if (!j->bad && j->count) keep_origins(j);
    json_free(&j->poses);
    json_free(&j->animations);
    json_free(&j->origins);
    json_free(&j->character);
    return !j->bad;
}
