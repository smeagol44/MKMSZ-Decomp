#include "map.h"
#include "image.h"
#include "temple.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* One cell is 1024 / 7 world units, and is judged by 4 x 4 samples. */
enum { MUL = 7, UNIT = 1024, MARGIN = 2, K = 4, CAP = 900, ROPE_REACH = 150, STUMP = 900, OPEN_WALL = 600, OPEN_GAP = 30 };
typedef struct { int ax, ay, bx, by; } Piece; /* a floor, or a block's corners */
typedef struct { int x, y, length; bool active; } Rope;
typedef struct {
    Piece *floors, *blocks;
    Rope *ropes;
    int floor_count, block_count, rope_count;
} Shape;
typedef struct {
    int w, h;
    uint8_t *at;
} Mask;

static const struct {
    int stage, file;
    bool rooms;
} styles[] = {{0, 0x65, true}, {1, 0x7f, false}, {2, 0x74, true}, {3, 0x35, true},
              {4, 0x4e, false}, {5, 0x3a, false}, {8, 0x2c, false}, {9, 0x48, true}};
static const int hidden[] = {-9700, -700, -6100, 200, 6200, 1500}; /* Earth: from, to, moved by */

static int32_t word(const uint8_t *p)
{
    return (int32_t)((uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]);
}

static int half(const uint8_t *p)
{
    return (int16_t)(p[0] << 8 | p[1]);
}

static bool relocate(int stage, int *x, int *y)
{
    if (stage != 3 || *x < hidden[0] || *x > hidden[2] || *y < hidden[1] || *y > hidden[3]) return false;
    *x += hidden[4];
    *y += hidden[5];
    return true;
}

/* A piece moves only if both of its ends do. */
static void relocate_piece(int stage, Piece *p)
{
    Piece moved = *p;
    if (relocate(stage, &moved.ax, &moved.ay) && relocate(stage, &moved.bx, &moved.by)) *p = moved;
}

/* The five tables of a stage's geometry file: a count, then rows. */
static bool read_shape(Shape *s, const uint8_t *g, size_t size, int stage)
{
    static const int stride[5] = {0x3c, 0xb8, 0xb8, 0x3c, 0x18};
    const uint8_t *table[5];
    int count[5];
    size_t at = 4;
    if (size < 24 || word(g) != 0x112233) return false;
    for (int i = 0; i < 5; ++i) {
        if (at + 4 > size) return false;
        count[i] = word(g + at);
        table[i] = g + at + 4;
        if (count[i] < 0 || count[i] > 4096) return false;
        at += 4 + (size_t)count[i] * (size_t)stride[i];
        if (at > size) return false;
    }
    int pieces = 0;
    for (int i = 0; i < count[1]; ++i) {
        const int points = word(table[1] + i * stride[1] + 12);
        if (points < 0 || points > 21) return false;
        pieces += points;
    }
    s->blocks = calloc((size_t)count[0] + 1, sizeof(Piece));
    s->floors = calloc((size_t)pieces + 1, sizeof(Piece));
    s->ropes = calloc((size_t)count[2] + 1, sizeof(Rope));
    if (!s->blocks || !s->floors || !s->ropes) return false;
    for (int i = 0; i < count[1]; ++i) {
        const uint8_t *row = table[1] + i * stride[1];
        const int x = word(row), y = word(row + 4), points = word(row + 12);
        for (int j = 0; j + 1 < points; ++j) {
            const uint8_t *p = row + 16 + 8 * j;
            Piece f = {x + half(p), y + half(p + 2), x + half(p + 8), y + half(p + 10)};
            if (f.ax > f.bx) f = (Piece){f.bx, f.by, f.ax, f.ay};
            relocate_piece(stage, &f);
            s->floors[s->floor_count++] = f;
        }
    }
    for (int i = 0; i < count[0]; ++i) {
        const uint8_t *row = table[0] + i * stride[0];
        const int x = word(row), y = word(row + 4), w = word(row + 12), h = word(row + 16);
        Piece b = {x - (w >> 1), y - h, x + (w >> 1), y};
        relocate_piece(stage, &b);
        s->blocks[s->block_count++] = b;
    }
    for (int i = 0; i < count[2]; ++i) {
        const uint8_t *row = table[2] + i * stride[2];
        const int points = word(row + 12);
        if (points < 1 || points > 16) return false;
        Rope r = {word(row), word(row + 4), half(row + 0x38 + 8 * (points - 1) + 2), half(row + 0x12) != 0};
        relocate(stage, &r.x, &r.y);
        s->ropes[s->rope_count++] = r;
    }
    return s->floor_count > 0;
}

/* ---- Masks ---------------------------------------------------------------- */

static bool get(const Mask *m, int x, int y)
{
    return x >= 0 && x < m->w && y >= 0 && y < m->h && m->at[y * m->w + x];
}

static void grow(const Mask *from, Mask *to, int rx, int ry)
{
    for (int y = 0; y < from->h; ++y)
        for (int x = 0; x < from->w; ++x) {
            bool on = false;
            for (int j = y - ry; !on && j <= y + ry; ++j)
                for (int i = x - rx; !on && i <= x + rx; ++i) on = get(from, i, j);
            to->at[y * to->w + x] = on;
        }
}

/* Close gaps, without entering the walls. */
static bool close_gaps(Mask *m, int rx, int ry, const Mask *solid)
{
    const size_t n = (size_t)m->w * (size_t)m->h;
    uint8_t *spare = malloc(n);
    if (!spare) return false;
    Mask other = {m->w, m->h, spare};
    grow(m, &other, rx, ry);
    for (size_t i = 0; i < n; ++i) spare[i] = !spare[i];
    grow(&other, m, rx, ry);
    for (size_t i = 0; i < n; ++i) m->at[i] = !m->at[i] && !solid->at[i];
    free(spare);
    return true;
}

/* The connected cells of a value around one, marked in `seen`. */
static int gather(const Mask *m, int start, uint8_t *seen, int *list)
{
    const uint8_t value = m->at[start];
    int count = 1;
    seen[start] = 1;
    list[0] = start;
    for (int i = 0; i < count; ++i) {
        const int x = list[i] % m->w, y = list[i] / m->w;
        const int near[4][2] = {{x + 1, y}, {x - 1, y}, {x, y + 1}, {x, y - 1}};
        for (int j = 0; j < 4; ++j) {
            const int nx = near[j][0], ny = near[j][1], n = ny * m->w + nx;
            if (nx < 0 || nx >= m->w || ny < 0 || ny >= m->h || seen[n] || m->at[n] != value) continue;
            seen[n] = 1;
            list[count++] = n;
        }
    }
    return count;
}

/* ---- Rooms ---------------------------------------------------------------- */

typedef struct {
    const Shape *shape;
    const StageMap *map;
    const uint8_t *rom;
    Mask solid, room, shaft, fixed;     /* samples */
    Mask walk, tone, line, fill, plat;  /* cells */
    uint8_t *seen;
    int *list;
} Work;

static double column(const StageMap *m, double x)
{
    return (x - m->x) * MUL / UNIT;
}

static double row_of(const StageMap *m, double y)
{
    return (y - m->y) * MUL / UNIT;
}

static double height_at(const Piece *f, double x)
{
    return f->ax == f->bx ? f->ay : f->ay + (f->by - f->ay) * (x - f->ax) / (f->bx - f->ax);
}

static void sample(Work *w)
{
    const Shape *s = w->shape;
    const double step = (double)UNIT / (MUL * K);
    for (int i = 0; i < w->room.w; ++i) {
        const double x = w->map->x + (i + .5) * step;
        for (int j = 0; j < w->room.h; ++j) {
            const double y = w->map->y + (j + .5) * step;
            const int at = j * w->room.w + i;
            bool in = false, left = false, right = false;
            for (int b = 0; b < s->block_count; ++b) {
                const Piece *p = &s->blocks[b];
                if (y < p->ay || y > p->by) continue;
                in |= p->ax <= x && x <= p->bx;
                left |= x - CAP <= p->bx && p->bx <= x;
                right |= x <= p->ax && p->ax <= x + CAP;
            }
            w->solid.at[at] = in;
            if (in) continue;
            /* The floor below, and whether there is one above. */
            double best = 0;
            bool found = false, above = false;
            for (int f = 0; f < s->floor_count; ++f) {
                if (x < s->floors[f].ax || x > s->floors[f].bx) continue;
                const double z = height_at(&s->floors[f], x);
                if (z < y - 1) above = true;
                else if (!found || z < best) {
                    best = z;
                    found = true;
                }
            }
            for (int b = 0; found && b < s->block_count; ++b) {
                const Piece *p = &s->blocks[b];
                if (x < p->ax || x > p->bx || p->by < y || p->ay > best) continue;
                /* A stump stands on a floor and can be jumped over. */
                bool stump = false;
                for (int f = 0; p->by - p->ay <= STUMP && f < s->floor_count; ++f) {
                    const Piece *q = &s->floors[f];
                    stump |= q->ax <= p->ax + 1 && q->bx >= p->bx - 1 && abs(q->ay - p->by) <= 16;
                }
                if (!stump) found = false;
            }
            if (!found) continue;
            if (best - y <= CAP) w->room.at[at] = 1;
            else if (left && right) {
                bool reach = !above;
                for (int r = 0; r < s->rope_count; ++r)
                    reach |= fabs(x - s->ropes[r].x) <= ROPE_REACH && s->ropes[r].y <= y && y <= s->ropes[r].y + s->ropes[r].length;
                w->shaft.at[at] = reach;
            }
        }
    }
    for (int r = 0; r < s->rope_count; ++r) {
        const Rope *rope = &s->ropes[r];
        for (int i = 0; rope->active && i < w->room.w; ++i) {
            if (fabs(w->map->x + (i + .5) * step - rope->x) > ROPE_REACH) continue;
            for (int j = 0; j < w->room.h; ++j) {
                const double y = w->map->y + (j + .5) * step;
                const int at = j * w->room.w + i;
                if (rope->y <= y && y <= rope->y + rope->length && !w->solid.at[at] && !w->room.at[at]) w->shaft.at[at] = 1;
            }
        }
    }
}

static int samples(const Mask *m, int x, int y)
{
    int n = 0;
    for (int j = 0; j < K; ++j)
        for (int i = 0; i < K; ++i) n += m->at[(y * K + j) * m->w + x * K + i];
    return n;
}

/* Cells of a value in groups smaller than `least` change sides. */
static void drop_specks(Work *w, Mask *m, uint8_t value, int least)
{
    const int n = m->w * m->h;
    memset(w->seen, 0, (size_t)n);
    for (int i = 0; i < n; ++i) {
        if (m->at[i] != value || w->seen[i]) continue;
        const int count = gather(m, i, w->seen, w->list);
        for (int j = 0; count < least && j < count; ++j) m->at[w->list[j]] = !value;
    }
}

static bool on_edge(const Work *w, int count)
{
    for (int i = 0; i < count; ++i) {
        const int x = w->list[i] % w->map->width, y = w->list[i] / w->map->width;
        if (!x || !y || x == w->map->width - 1 || y == w->map->height - 1) return true;
    }
    return false;
}

static bool has_pickup(const Work *w, int count)
{
    for (unsigned p = 0; p < PICKUPS; ++p) {
        int x, y;
        if (places[p].stage != w->map->stage) continue;
        map_place(w->rom, p, &x, &y);
        relocate(w->map->stage, &x, &y);
        const int at = ((int)row_of(w->map, y) - 1) * w->map->width + (int)column(w->map, x);
        for (int i = 0; i < count; ++i)
            if (w->list[i] == at) return true;
    }
    return false;
}

/* Every floor ends its room, except a platform with space all around. */
static void cut_floors(Work *w, uint8_t *cut)
{
    const Mask *walk = &w->walk;
    for (int f = 0; f < w->shape->floor_count; ++f) {
        const Piece *p = &w->shape->floors[f];
        const int y = (int)rint(row_of(w->map, p->ay));
        int a = (int)ceil(column(w->map, p->ax) - .5), b = (int)floor(column(w->map, p->bx) - .5);
        if (b < a) a = b = (int)column(w->map, (p->ax + p->bx) / 2.);
        if (y < 0 || y >= walk->h || b < 0 || a >= walk->w) continue;
        if (a < 0) a = 0;
        if (b > walk->w - 1) b = walk->w - 1;
        bool floating = y > 0 && get(walk, a - 1, y) && get(walk, a - 1, y - 1) && get(walk, b + 1, y) && get(walk, b + 1, y - 1);
        bool below = false;
        for (int x = a; x <= b; ++x) below |= get(walk, x, y + 1);
        for (int x = a; x <= b; ++x) {
            if (floating && below) w->plat.at[y * walk->w + x] = 1;
            else cut[y * walk->w + x] = 0;
        }
    }
}

/* A wall of two cells between rooms becomes one of one cell. */
static void thin_walls(Work *w, uint8_t *old, bool across)
{
    Mask *walk = &w->walk;
    const Mask was = {walk->w, walk->h, old};
    const int dx = across ? 1 : 0, dy = across ? 0 : 1;
    memcpy(old, walk->at, (size_t)(walk->w * walk->h));
    for (int y = 0; y < walk->h; ++y)
        for (int x = 0; x < walk->w; ++x) {
            const int at = y * walk->w + x;
            if (old[at] || !get(&was, x + dx, y + dy) || get(&was, x - dx, y - dy) || !get(&was, x - 2 * dx, y - 2 * dy)) continue;
            walk->at[at] = 1;
            /* `tone` only ever covers cells that were open before. */
            if (w->tone.at[at + (across ? 1 : walk->w)]) w->tone.at[at] = 1;
        }
}

static bool draw_rooms(Work *w, uint8_t *spare)
{
    const int width = w->map->width, height = w->map->height, n = width * height;
    const size_t many = (size_t)w->room.w * (size_t)w->room.h;
    sample(w);
    for (size_t i = 0; i < many; ++i) w->fixed.at[i] = w->room.at[i] | w->shaft.at[i];
    if (!close_gaps(&w->fixed, 0, 5, &w->solid) || !close_gaps(&w->fixed, 2, 2, &w->solid) ||
        !close_gaps(&w->room, 2, 2, &w->solid))
        return false;
    for (size_t i = 0; i < many; ++i) w->shaft.at[i] = w->fixed.at[i] && !w->room.at[i];
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const int all = samples(&w->fixed, x, y), at = y * width + x;
            w->walk.at[at] = all >= 8 && samples(&w->solid, x, y) < 6;
            w->tone.at[at] = w->walk.at[at] && samples(&w->shaft, x, y) * 2 > all;
        }
    drop_specks(w, &w->walk, 1, 3);
    drop_specks(w, &w->walk, 0, 3);
    memcpy(spare, w->walk.at, (size_t)n);
    for (int i = 0; i < n; ++i) {
        const Mask was = {width, height, spare};
        const int x = i % width, y = i / width;
        if (!get(&was, x + 1, y) && !get(&was, x - 1, y) && !get(&was, x, y + 1) && !get(&was, x, y - 1)) w->walk.at[i] = 0;
    }
    memcpy(spare, w->walk.at, (size_t)n);
    cut_floors(w, spare);
    memcpy(w->walk.at, spare, (size_t)n);
    for (int i = 0; i < n; ++i) w->tone.at[i] &= w->walk.at[i];
    for (int i = 0; i < 2; ++i) {
        thin_walls(w, spare, false);
        thin_walls(w, spare, true);
    }
    grow(&w->walk, &w->line, 1, 1);
    for (int i = 0; i < n; ++i) w->line.at[i] = w->line.at[i] && !w->walk.at[i];

    /* What nothing reaches becomes wall: pockets, slits and specks. */
    memset(w->seen, 0, (size_t)n);
    for (int i = 0; i < n; ++i) {
        if (!w->walk.at[i] || w->seen[i]) continue;
        const int count = gather(&w->walk, i, w->seen, w->list);
        if (count <= 6 && !on_edge(w, count) && !has_pickup(w, count))
            for (int j = 0; j < count; ++j) w->fill.at[w->list[j]] = 1;
    }
    Mask back = {width, height, spare};
    for (int i = 0; i < n; ++i) spare[i] = !w->walk.at[i] && !w->line.at[i];
    for (int pass = 0; pass < 2; ++pass) {
        uint8_t *wall = w->solid.at; /* done with; and larger */
        const Mask walls = {width, height, wall};
        for (int i = 0; i < n; ++i) wall[i] = w->line.at[i] | w->fill.at[i];
        for (int i = 0; i < n; ++i) {
            const int x = i % width, y = i / width;
            if (!spare[i] || !((get(&walls, x - 1, y) && get(&walls, x + 1, y)) || (get(&walls, x, y - 1) && get(&walls, x, y + 1)))) continue;
            w->fill.at[i] = 1;
            spare[i] = 0;
        }
    }
    memset(w->seen, 0, (size_t)n);
    for (int i = 0; i < n; ++i) {
        if (!back.at[i] || w->seen[i]) continue;
        const int count = gather(&back, i, w->seen, w->list);
        if (count <= 4 && !on_edge(w, count))
            for (int j = 0; j < count; ++j) w->fill.at[w->list[j]] = 1;
    }
    for (int i = 0; i < n; ++i)
        w->map->cells[i] = w->line.at[i] || w->plat.at[i] || w->fill.at[i] ? MAP_LINE
                           : !w->walk.at[i]                                 ? MAP_CLEAR
                           : w->tone.at[i]                                  ? MAP_SHAFT
                                                                            : MAP_ROOM;
    return true;
}

/* The lifts' ways as shafts, and the doors of the three guardians. */
static void draw_fortress(const Shape *s, StageMap *m)
{
    static const int doors[3][2] = {{1115, -1344}, {6459, -2688}, {16460, -4032}};
    for (int b = 0; b < s->block_count; ++b) {
        const Piece *p = &s->blocks[b];
        bool platform = false, found = false;
        int below = 0;
        if (p->by - p->ay > 24) continue;
        for (int f = 0; f < s->floor_count; ++f) {
            const Piece *q = &s->floors[f];
            platform |= abs(q->ax - p->ax) <= 30 && abs(q->bx - p->bx) <= 30 && abs(q->ay - p->by) <= 4;
            if (2 * q->ax > p->ax + p->bx || 2 * q->bx < p->ax + p->bx || q->ay <= p->by + 30) continue;
            if (!found || q->ay < below) below = q->ay;
            found = true;
        }
        if (!platform || !found) continue;
        const int first = (int)ceil(column(m, p->ax) - .5), last = (int)floor(column(m, p->bx) - .5);
        for (int y = (int)rint(row_of(m, p->by)); y < (int)rint(row_of(m, below)); ++y)
            for (int x = first; x <= (last > first ? last : first); ++x) m->cells[y * m->width + x] = MAP_SHAFT;
    }
    for (int i = 0; i < 3; ++i)
        for (int y = (int)rint(row_of(m, doors[i][1] - CAP)); y < (int)rint(row_of(m, doors[i][1])); ++y) {
            uint8_t *cell = &m->cells[y * m->width + (int)column(m, doors[i][0])];
            if (*cell == MAP_ROOM || *cell == MAP_SHAFT) *cell = MAP_DOOR;
        }
}

/* ---- Stages in the open: only the floors as lines ------------------------- */

static void dot(StageMap *m, int x, int y)
{
    if (x >= 0 && x < m->width && y >= 0 && y < m->height) m->cells[y * m->width + x] = MAP_LINE;
}

static bool draw_open(const Shape *s, StageMap *m)
{
    int (*span)[2] = calloc((size_t)s->floor_count, sizeof *span);
    if (!span) return false;
    for (int b = 0; b < s->block_count; ++b) {
        const Piece *p = &s->blocks[b];
        if (p->by - p->ay < OPEN_WALL) continue;
        for (int x = (int)column(m, p->ax); x <= (int)column(m, p->bx); ++x)
            for (int y = (int)row_of(m, p->ay); y <= (int)row_of(m, p->by); ++y) dot(m, x, y);
    }
    for (int i = 0; i < s->floor_count; ++i) {
        const Piece *p = &s->floors[i];
        int a = (int)ceil(column(m, p->ax) - .5), b = (int)(column(m, p->bx) - .5);
        if (a < 0) a = 0;
        if (b < a) a = b = (int)column(m, (p->ax + p->bx) / 2.);
        span[i][0] = a;
        span[i][1] = b;
    }
    /* Between two floors of about the same height a gap stays visible. */
    for (int i = 0; i < s->floor_count; ++i)
        for (int j = 0; j < s->floor_count; ++j) {
            const Piece *p = &s->floors[i], *q = &s->floors[j];
            const double y = row_of(m, q->ay);
            if (i == j || (fabs(row_of(m, p->ay) - y) >= 2 && fabs(row_of(m, p->by) - y) >= 2)) continue;
            if (q->ax - p->bx > OPEN_GAP && span[j][0] <= span[i][1] + 1 && span[i][1] > span[i][0])
                span[i][1] = span[j][0] - 2 > span[i][0] ? span[j][0] - 2 : span[i][0];
        }
    for (int i = 0; i < s->floor_count; ++i) {
        const Piece *p = &s->floors[i];
        for (int x = span[i][0]; x <= span[i][1]; ++x) {
            double t = p->bx == p->ax ? 0 : (m->x + (x + .5) * UNIT / MUL - p->ax) / (p->bx - p->ax);
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            dot(m, x, (int)row_of(m, p->ay + (p->by - p->ay) * t));
        }
    }
    free(span);
    return true;
}

/* ---- */

static bool rooms(const Shape *s, StageMap *m, const uint8_t *rom)
{
    const size_t n = (size_t)m->width * (size_t)m->height, many = n * K * K;
    uint8_t *cells = calloc(4 * many + 7 * n, 1);
    int *list = calloc(n, sizeof *list);
    bool ok = cells && list;
    if (ok) {
        Work w = {.shape = s, .map = m, .rom = rom, .list = list};
        Mask *large[] = {&w.solid, &w.room, &w.shaft, &w.fixed}, *small[] = {&w.walk, &w.tone, &w.line, &w.fill, &w.plat};
        for (size_t i = 0; i < 4; ++i) *large[i] = (Mask){m->width * K, m->height * K, cells + i * many};
        for (size_t i = 0; i < 5; ++i) *small[i] = (Mask){m->width, m->height, cells + 4 * many + i * n};
        w.seen = cells + 4 * many + 5 * n;
        ok = draw_rooms(&w, cells + 4 * many + 6 * n);
    }
    free(cells);
    free(list);
    return ok;
}

bool map_open(StageMap *m, const uint8_t *rom, int stage)
{
    enum { LARGEST = 0x40000 };
    unsigned i = 0;
    while (i < sizeof styles / sizeof *styles && styles[i].stage != stage) ++i;
    memset(m, 0, sizeof *m);
    m->stage = stage;
    if (i == sizeof styles / sizeof *styles) return false;
    uint32_t start, end;
    Image image = {(uint8_t *)(uintptr_t)rom, ""}; /* only read */
    image_file(&image, (uint32_t)styles[i].file, &start, &end);
    uint8_t *g = calloc(LARGEST, 1);
    Shape s = {0};
    bool ok = g != NULL;
    if (ok && (ok = word(rom + start) > 0 && word(rom + start) <= LARGEST)) {
        temple_unpack(rom, start, end - start, g);
        ok = read_shape(&s, g, LARGEST, stage);
    }
    if (ok) {
        int low_x = s.floors[0].ax, high_x = s.floors[0].bx, low_y = s.floors[0].ay, high_y = low_y;
        for (int f = 1; f < s.floor_count; ++f) {
            const Piece *p = &s.floors[f];
            if (p->ax < low_x) low_x = p->ax;
            if (p->bx > high_x) high_x = p->bx;
            if (p->ay < low_y) low_y = p->ay;
            if (p->ay > high_y) high_y = p->ay;
        }
        const int pad = MARGIN * UNIT / MUL;
        m->x = low_x - pad;
        m->y = low_y - CAP - pad;
        m->width = ((high_x - m->x) * MUL >> 10) + MARGIN + 2;
        m->height = ((high_y - m->y) * MUL >> 10) + MARGIN + 2;
        m->cells = calloc((size_t)m->width * (size_t)m->height, 1);
        ok = m->cells && (styles[i].rooms ? rooms(&s, m, rom) : draw_open(&s, m));
        if (ok && stage == 9) draw_fortress(&s, m);
    }
    free(s.floors);
    free(s.blocks);
    free(s.ropes);
    free(g);
    if (!ok) map_close(m);
    return ok;
}

void map_close(StageMap *m)
{
    free(m->cells);
    m->cells = NULL;
}

void map_point(const StageMap *m, int x, int y, float *to_column, float *to_row)
{
    relocate(m->stage, &x, &y);
    *to_column = (float)column(m, x);
    *to_row = (float)row_of(m, y);
}

void map_place(const uint8_t *rom, unsigned place, int *x, int *y)
{
    /* The crystals' records have no position: their guardians leave them.
     * On the map they lie in the middle of the guardians' rooms. */
    const uint8_t *record = rom + places[place].record;
    *x = word(record) >> 8;
    *y = word(record + 4) >> 8;
    switch (places[place].stock) {
    case CRYSTAL_KIA: *x = (-1670 + 1115) >> 1; break;
    case CRYSTAL_JATAAKA: *x = (4720 + 6459) / 2; break;
    case CRYSTAL_SAREENA: *x = (16460 + 18386) / 2; break;
    default: break;
    }
}
