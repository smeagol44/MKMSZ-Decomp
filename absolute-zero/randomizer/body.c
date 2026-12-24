/* The poses of an imported fighter in the game's own form: blocks of 4 by 2
 * pixels, one list of all different blocks, and for each group of poses a
 * code of 13 ranges of that list and three for blank blocks. */
#include "fighter.h"
#include <stdlib.h>
#include <string.h>

enum { RANGES = 13, LONGEST = 16, MODEL = 104, BLANKS = 3, MOST_GROUPS = 64 };
static const uint8_t blank_bits[BLANKS] = {2, 2, 3}, blank_base[BLANKS] = {0, 4, 8};

/* A block is its eight colors, the first one on top. */
typedef struct {
    uint32_t *block;
    unsigned count;
    int width, height, x, y, stride, rows;
} Pose;
typedef struct {
    uint32_t base;
    unsigned bits, first, end; /* of the group's own list */
} Range;
typedef struct {
    Pose *poses;
    uint32_t *list; /* all blocks but the blank one, sorted by value */
    unsigned count;
    uint32_t *use;
    uint32_t *place; /* in the file's list */
} Body;

static void half(uint8_t *p, int n)
{
    p[0] = (uint8_t)(n >> 8);
    p[1] = (uint8_t)n;
}

static void whole(uint8_t *p, uint32_t n)
{
    half(p, (int)(n >> 16));
    half(p + 2, (int)(n & 0xffff));
}

static int ascending(const void *a, const void *b)
{
    const uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}

static bool recolor(DonorPicture *p, const FighterMap *map)
{
    const size_t size = (size_t)p->stride * (size_t)p->rows;
    for (size_t i = 0; p->pixels && i < size; ++i) {
        if (p->pixels[i] >= sizeof map->to) return false;
        p->pixels[i] = map->to[p->pixels[i]];
    }
    return p->pixels != NULL;
}

static bool pose(Pose *out, const Fighter *f, const FighterFrame *row, const uint8_t *donor)
{
    DonorPicture p = donor_picture(donor, f->donor, ART_FRAME, row->body, 0);
    bool good = recolor(&p, &f->maps[row->map]);
    if (good && row->over) {
        DonorPicture over = donor_picture(donor, f->donor, ART_FRAME, row->over, 0);
        good = recolor(&over, &f->maps[row->over_map]);
        p = picture_over(p, over);
        good = good && p.pixels;
    }
    if (good) {
        out->width = p.width + row->left;
        out->height = p.height + row->top;
        out->x = p.x + row->shift + row->left;
        out->y = p.y + row->top;
        out->stride = (out->width + 3) / 4 * 4;
        out->rows = (out->height + 1) / 2 * 2;
        out->count = (unsigned)(out->stride * out->rows / 8);
        out->block = calloc(out->count, sizeof *out->block);
        good = out->block != NULL;
    }
    for (int y = 0; good && y < p.height; ++y)
        for (int x = 0; x < p.width; ++x) {
            const int px = x + row->left, py = y + row->top;
            const uint32_t pixel = p.pixels[y * p.stride + x];
            out->block[py / 2 * (out->stride / 4) + px / 4] |= (pixel & 15) << (28 - 4 * (py % 2 * 4 + px % 4));
        }
    free(p.pixels);
    return good;
}

static int find(const Body *b, uint32_t block)
{
    unsigned low = 0, high = b->count;
    while (low < high) {
        const unsigned middle = (low + high) / 2;
        if (b->list[middle] < block) low = middle + 1;
        else high = middle;
    }
    return low < b->count && b->list[low] == block ? (int)low : -1;
}

static bool list_blocks(Body *b, const Fighter *f)
{
    size_t total = 0, n = 0;
    for (size_t i = 0; i < f->frames_count; ++i) total += b->poses[i].count;
    free(b->list);
    free(b->use);
    b->list = malloc((total + 1) * sizeof *b->list);
    b->use = calloc(total + 1, sizeof *b->use);
    if (!b->list || !b->use) return false;
    for (size_t i = 0; i < f->frames_count; ++i)
        for (unsigned k = 0; k < b->poses[i].count; ++k)
            if (b->poses[i].block[k]) b->list[n++] = b->poses[i].block[k];
    qsort(b->list, n, sizeof *b->list, ascending);
    b->count = 0;
    for (size_t i = 0; i < n; ++i) {
        if (!b->count || b->list[b->count - 1] != b->list[i]) b->list[b->count++] = b->list[i];
        ++b->use[b->count - 1];
    }
    return true;
}

/* ---- Fewer different blocks ---------------------------------------------- */

typedef struct {
    uint32_t use, index;
} Rare;

static int rarer(const void *a, const void *b)
{
    const Rare *x = a, *y = b;
    return x->use != y->use ? (x->use > y->use) - (x->use < y->use) : (x->index > y->index) - (x->index < y->index);
}

/* A rare block becomes one that differs in a single pixel by a near color. */
static bool merge(Body *b, const Fighter *f, const uint8_t *file)
{
    int color[16][3], apart[16][16];
    for (int i = 0; i < 16; ++i) {
        const int c = file[FIGHTER_PALETTE + 2 * i] << 8 | file[FIGHTER_PALETTE + 2 * i + 1];
        for (int k = 0; k < 3; ++k) color[i][k] = (c >> 5 * k & 31) * 255 / 31;
    }
    for (int i = 0; i < 16; ++i)
        for (int j = 0; j < 16; ++j) {
            apart[i][j] = 0;
            for (int k = 0; k < 3; ++k) apart[i][j] += (color[i][k] - color[j][k]) * (color[i][k] - color[j][k]);
        }
    const int limit = (int)(f->merge * f->merge);
    Rare *rare = malloc(b->count * sizeof *rare);
    int *into = malloc(b->count * sizeof *into);
    if (!rare || !into) {
        free(rare);
        free(into);
        return false;
    }
    for (unsigned i = 0; i < b->count; ++i) {
        rare[i] = (Rare){b->use[i], i};
        into[i] = -1;
    }
    qsort(rare, b->count, sizeof *rare, rarer);
    for (unsigned n = 0; n < b->count; ++n) {
        const unsigned i = rare[n].index;
        int best = -1, distance = 0;
        for (int at = 28; at >= 0; at -= 4) {
            const uint32_t old = b->list[i] >> at & 15;
            for (uint32_t now = 1; old && now < 16; ++now) {
                const int d = apart[old][now];
                if (now == old || d > limit) continue;
                const int other = find(b, (b->list[i] & ~(15u << at)) | now << at);
                if (other < 0 || into[other] >= 0) continue;
                if (best < 0 || d < distance || (d == distance && (b->use[other] > b->use[best] ||
                                                 (b->use[other] == b->use[best] && other < best)))) {
                    best = other;
                    distance = d;
                }
            }
        }
        if (best >= 0) {
            into[i] = best;
            b->use[best] += b->use[i];
        }
    }
    for (size_t p = 0; p < f->frames_count; ++p)
        for (unsigned k = 0; k < b->poses[p].count; ++k) {
            uint32_t *block = &b->poses[p].block[k];
            if (!*block) continue;
            int i = find(b, *block);
            while (into[i] >= 0) i = into[i];
            *block = b->list[i];
        }
    free(rare);
    free(into);
    return list_blocks(b, f);
}

/* ---- The code ------------------------------------------------------------ */

/* The ranges of the file's list that take the fewest bits for one group.
 * `place` holds its blocks' places in rising order, `use` how often. */
static bool plan_ranges(const uint32_t *place, const uint32_t *use, unsigned count, Range *out)
{
    enum { WIDTH = RANGES + 1 };
    const uint64_t never = UINT64_MAX / 4;
    uint64_t *cost = malloc((count + 1) * WIDTH * sizeof *cost);
    uint8_t *bits = calloc(count + 1, WIDTH);
    uint32_t *sum = calloc(count + 1, sizeof *sum), *reach = malloc((count + 1) * (LONGEST + 1) * sizeof *reach);
    const bool good = cost && bits && sum && reach;
    if (good) {
        for (unsigned i = 0; i < count; ++i) sum[i + 1] = sum[i] + use[i];
        for (unsigned b = 1; b <= LONGEST; ++b)
            for (unsigned i = 0, end = 0; i < count; ++i) {
                while (end < count && place[end] < place[i] + (1u << b)) ++end;
                reach[i * (LONGEST + 1) + b] = end;
            }
        for (unsigned left = 0; left < WIDTH; ++left) cost[count * WIDTH + left] = 0;
        for (unsigned i = count; i-- > 0;) {
            cost[i * WIDTH] = never;
            for (unsigned left = 1; left < WIDTH; ++left) {
                uint64_t best = never;
                for (unsigned b = 1; b <= LONGEST; ++b) {
                    const unsigned end = reach[i * (LONGEST + 1) + b];
                    const uint64_t rest = cost[end * WIDTH + left - 1];
                    const uint64_t now = (uint64_t)b * (sum[end] - sum[i]) + rest;
                    if (rest < never && now < best) {
                        best = now;
                        bits[i * WIDTH + left] = (uint8_t)b;
                    }
                }
                cost[i * WIDTH + left] = best;
            }
        }
        uint32_t base = 0;
        for (unsigned r = 0, i = 0; r < RANGES; ++r) {
            out[r] = (Range){base, 1, count, count};
            if (i == count) continue;
            const unsigned b = bits[i * WIDTH + RANGES - r], end = reach[i * (LONGEST + 1) + b];
            out[r] = (Range){base = place[i], b, i, end};
            i = end;
        }
    }
    const bool possible = good && cost[RANGES] < never;
    free(cost);
    free(bits);
    free(sum);
    free(reach);
    return possible;
}

typedef struct {
    uint8_t *at, *end;
    unsigned held, count;
    bool full;
} Bits;

static void write_bits(Bits *b, uint32_t value, unsigned count)
{
    while (count--) {
        b->held = b->held << 1 | (value >> count & 1);
        if (++b->count < 8) continue;
        if (b->at == b->end) b->full = true;
        else *b->at++ = (uint8_t)b->held;
        b->held = b->count = 0;
    }
}

/* For a run of blank blocks: the last code of the cheapest way to say it. */
typedef struct {
    uint32_t cost;
    uint8_t kind, extra;
} Blank;

static Blank *plan_blanks(unsigned longest)
{
    Blank *b = calloc(longest + 1, sizeof *b);
    for (unsigned n = 1; b && n <= longest; ++n) {
        b[n].cost = UINT32_MAX;
        for (unsigned kind = 0; kind < BLANKS; ++kind)
            for (unsigned extra = 0; extra < 1u << blank_bits[kind]; ++extra) {
                const unsigned count = blank_base[kind] + extra + 1;
                if (count > n) continue;
                const uint32_t cost = b[n - count].cost + 4 + blank_bits[kind];
                if (cost < b[n].cost) b[n] = (Blank){cost, (uint8_t)kind, (uint8_t)extra};
            }
    }
    return b;
}

static void write_blanks(Bits *out, const Blank *plan, unsigned count)
{
    uint8_t steps[2][1024];
    unsigned n = 0;
    while (count && n < 1024) {
        const Blank *b = &plan[count];
        steps[0][n] = b->kind;
        steps[1][n++] = b->extra;
        count -= blank_base[b->kind] + b->extra + 1u;
    }
    if (count) out->full = true;
    while (n-- > 0) {
        write_bits(out, RANGES + steps[0][n], 4);
        write_bits(out, steps[1][n], blank_bits[steps[0][n]]);
    }
}

/* The file's list: most used first, by the groups in the recipe's order. */
static bool sort_list(Body *b, const Fighter *f, const uint16_t *uses)
{
    uint32_t *now = malloc(b->count * sizeof *now), *next = malloc(b->count * sizeof *next);
    uint32_t *start = malloc(65537 * sizeof *start);
    const bool good = now && next && start;
    for (unsigned i = 0; good && i < b->count; ++i) now[i] = i;
    for (unsigned g = f->groups; good && g-- > 0;) {
        const uint16_t *use = uses + (size_t)f->order[g] * b->count;
        memset(start, 0, 65537 * sizeof *start);
        for (unsigned i = 0; i < b->count; ++i) ++start[65535 - use[i] + 1];
        for (unsigned i = 1; i <= 65536; ++i) start[i] += start[i - 1];
        for (unsigned i = 0; i < b->count; ++i) next[start[65535 - use[now[i]]]++] = now[i];
        uint32_t *swap = now;
        now = next;
        next = swap;
    }
    for (unsigned i = 0; good && i < b->count; ++i) b->place[now[i]] = i;
    free(now);
    free(next);
    free(start);
    return good;
}

static bool encode(uint8_t *file, Body *b, const Fighter *f)
{
    uint16_t *uses = calloc((size_t)f->groups * b->count, sizeof *uses);
    uint32_t *place = malloc(b->count * sizeof *place), *use = malloc(b->count * sizeof *use), *inverse = malloc(b->count * sizeof *inverse);
    b->place = malloc(b->count * sizeof *b->place);
    Range ranges[MOST_GROUPS][RANGES];
    const uint32_t table = FIGHTER_POSES + 4 + MODEL * f->groups;
    bool good = uses && place && use && inverse && b->place && table + 4 * b->count == f->body - FIGHTER_FILE_ROM;
    unsigned longest = 0;
    for (size_t i = 0; good && i < f->frames_count; ++i) {
        unsigned run = 0;
        for (unsigned k = 0; k < b->poses[i].count; ++k) {
            const uint32_t block = b->poses[i].block[k];
            run = block ? 0 : run + 1;
            if (run > longest) longest = run;
            if (block) ++uses[(size_t)f->frames[i].group * b->count + (unsigned)find(b, block)];
        }
    }
    Blank *blanks = plan_blanks(longest);
    good = good && blanks && sort_list(b, f, uses);
    if (good) {
        half(file + FIGHTER_POSES, 2);
        half(file + FIGHTER_POSES + 2, (int)f->groups);
        for (unsigned i = 0; i < b->count; ++i) {
            inverse[b->place[i]] = i;
            whole(file + table + 4 * b->place[i], b->list[i]);
        }
    }
    for (unsigned g = 0; good && g < f->groups; ++g) {
        unsigned count = 0;
        for (unsigned i = 0; i < b->count; ++i) {
            const uint16_t n = uses[(size_t)g * b->count + inverse[i]];
            if (!n) continue;
            place[count] = i;
            use[count++] = n;
        }
        good = plan_ranges(place, use, count, ranges[g]);
        uint8_t *model = file + FIGHTER_POSES + 4 + MODEL * g;
        memset(model, 0, MODEL);
        half(model + 4, 4);
        for (int i = 0; i < RANGES; ++i) {
            half(model + 6 + 2 * i, (int)ranges[g][i].bits);
            whole(model + 40 + 4 * i, ranges[g][i].base);
        }
        for (int i = 0; i < BLANKS; ++i) {
            half(model + 32 + 2 * i, blank_bits[i]);
            whole(model + 92 + 4 * i, blank_base[i]);
        }
    }
    uint32_t at = f->body - FIGHTER_FILE_ROM;
    const uint32_t end = f->body_end - FIGHTER_FILE_ROM;
    for (size_t i = 0; good && i < f->frames_count; ++i) {
        const Pose *p = &b->poses[i];
        const Range *range = ranges[f->frames[i].group];
        if (at + 32 > end) {
            good = false;
            break;
        }
        uint8_t *o = file + at;
        const uint32_t image = at + 20;
        whole(o, at + 8);
        whole(o + 4, 0);
        whole(o + 8, image);
        half(o + 12, p->width);
        half(o + 14, p->height);
        half(o + 16, p->x);
        half(o + 18, p->y);
        whole(o + 20, 0x05000000);
        whole(o + 24, FIGHTER_POSES - image);
        half(o + 28, p->rows);
        half(o + 30, p->stride);
        Bits bits = {.at = o + 32, .end = file + end};
        write_bits(&bits, f->frames[i].group, 6);
        for (unsigned k = 0; k < p->count;) {
            unsigned run = 0;
            while (k + run < p->count && !p->block[k + run]) ++run;
            if (run) {
                write_blanks(&bits, blanks, run);
                k += run;
                continue;
            }
            const uint32_t where = b->place[find(b, p->block[k++])];
            unsigned r = 0;
            while (r + 1 < RANGES && ranges[f->frames[i].group][r + 1].first < ranges[f->frames[i].group][r + 1].end && range[r + 1].base <= where) ++r;
            write_bits(&bits, r, 4);
            write_bits(&bits, where - range[r].base, range[r].bits);
        }
        while (bits.count) write_bits(&bits, 0, 1);
        while ((bits.at - o) & 3) write_bits(&bits, 0, 8);
        good = !bits.full;
        at += (uint32_t)(bits.at - o);
    }
    free(uses);
    free(place);
    free(use);
    free(inverse);
    free(blanks);
    return good && at == end;
}

bool fighter_body(uint8_t *file, const Fighter *f, const uint8_t *donor)
{
    Body b = {.poses = calloc(f->frames_count, sizeof(Pose))};
    bool good = b.poses && f->groups <= MOST_GROUPS;
    for (size_t i = 0; good && i < f->frames_count; ++i) good = pose(&b.poses[i], f, &f->frames[i], donor);
    good = good && list_blocks(&b, f) && (!f->merge || merge(&b, f, file)) && encode(file, &b, f);
    for (size_t i = 0; b.poses && i < f->frames_count; ++i) free(b.poses[i].block);
    free(b.poses);
    free(b.list);
    free(b.use);
    free(b.place);
    return good;
}
