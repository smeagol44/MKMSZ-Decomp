/* The pictures of a character in the form of the game's own fighters: blocks
 * of 4 by 2 pixels with 4 or 5 bits for a color, one list of all different blocks, and for each group of
 * pictures a code of 13 ranges of that list and three for blank blocks. */
#include "build.h"
#include <stdlib.h>
#include <string.h>

enum { RANGES = 13, LONGEST = 16, MODEL = 104, BLANKS = 3, GROUPS_MOST = 64 };
static const uint8_t blank_bits[BLANKS] = {2, 2, 3}, blank_base[BLANKS] = {0, 4, 8};

/* A block is its eight colors, a byte each, the first one on top. */
typedef struct {
    uint64_t *block;
    unsigned count, group;
    int stride, rows;
} Pose;
typedef struct {
    uint32_t base;
    unsigned bits, first, end; /* of the group's own list */
} Range;
typedef struct {
    Pose *poses;
    unsigned poses_count, groups;
    uint64_t *list; /* all blocks but the blank one, sorted by value */
    unsigned count, depth; /* bits for a color */
    uint32_t *place; /* in the list as the game reads it */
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
    const uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return (x > y) - (x < y);
}

static bool pose(Pose *out, const CharacterPicture *p)
{
    out->stride = (p->width + 3) / 4 * 4;
    out->rows = (p->height + 1) / 2 * 2;
    out->count = (unsigned)(out->stride * out->rows / 8);
    out->block = calloc(out->count, sizeof *out->block);
    for (int y = 0; out->block && y < p->height; ++y)
        for (int x = 0; x < p->width; ++x)
            out->block[y / 2 * (out->stride / 4) + x / 4] |= (uint64_t)p->pixels[y * p->width + x] << (56 - 8 * (y % 2 * 4 + x % 4));
    return out->block != NULL;
}

static int find(const Body *b, uint64_t block)
{
    unsigned low = 0, high = b->count;
    while (low < high) {
        const unsigned middle = (low + high) / 2;
        if (b->list[middle] < block) low = middle + 1;
        else high = middle;
    }
    return low < b->count && b->list[low] == block ? (int)low : -1;
}

static bool list_blocks(Body *b)
{
    size_t total = 0, n = 0;
    for (unsigned i = 0; i < b->poses_count; ++i) total += b->poses[i].count;
    b->list = malloc((total + 1) * sizeof *b->list);
    if (!b->list) return false;
    for (unsigned i = 0; i < b->poses_count; ++i)
        for (unsigned k = 0; k < b->poses[i].count; ++k)
            if (b->poses[i].block[k]) b->list[n++] = b->poses[i].block[k];
    qsort(b->list, n, sizeof *b->list, ascending);
    for (size_t i = 0; i < n; ++i)
        if (!b->count || b->list[b->count - 1] != b->list[i]) b->list[b->count++] = b->list[i];
    return true;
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

/* The list: what the first groups use most comes first. */
static bool sort_list(Body *b, const uint16_t *uses)
{
    uint32_t *now = malloc(b->count * sizeof *now), *next = malloc(b->count * sizeof *next);
    uint32_t *start = malloc(65537 * sizeof *start);
    const bool good = now && next && start;
    for (unsigned i = 0; good && i < b->count; ++i) now[i] = i;
    for (unsigned g = b->groups; good && g-- > 0;) {
        const uint16_t *use = uses + (size_t)g * b->count;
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

uint8_t *body_encode(const CharacterPicture *pictures, unsigned count, uint32_t *at, size_t *size)
{
    enum { HEAD = 12 };
    Body b = {.poses = calloc(count + 1, sizeof(Pose)), .poses_count = count, .groups = count < GROUPS_MOST ? count : GROUPS_MOST};
    bool good = b.poses != NULL && count;
    size_t room = 8 + MODEL * b.groups;
    unsigned longest = 0;
    for (unsigned i = 0; good && i < count; ++i) {
        unsigned run = 0;
        good = pose(&b.poses[i], &pictures[i]);
        b.poses[i].group = i * b.groups / count;
        for (unsigned k = 0; good && k < b.poses[i].count; ++k) {
            run = b.poses[i].block[k] ? 0 : run + 1;
            if (run > longest) longest = run;
        }
        room += HEAD + 8 + 3 * b.poses[i].count; /* at most 4 + 16 bits for a block */
    }
    good = good && list_blocks(&b);
    const size_t groups = b.groups, blocks = b.count;
    uint16_t *uses = calloc(groups * blocks + 1, sizeof *uses);
    uint32_t *place = malloc((blocks + 1) * sizeof *place), *use = malloc((blocks + 1) * sizeof *use), *inverse = malloc((blocks + 1) * sizeof *inverse);
    b.place = malloc((blocks + 1) * sizeof *b.place);
    Range ranges[GROUPS_MOST][RANGES];
    Blank *blanks = plan_blanks(longest);
    b.depth = 4;
    for (unsigned i = 0; i < b.count; ++i)
        if (b.list[i] & 0x1010101010101010u) b.depth = 5;
    room += b.depth * blocks;
    uint8_t *out = calloc(room, 1);
    good = good && uses && place && use && inverse && b.place && blanks && out;
    for (unsigned i = 0; good && i < count; ++i)
        for (unsigned k = 0; k < b.poses[i].count; ++k)
            if (b.poses[i].block[k]) ++uses[b.poses[i].group * blocks + (unsigned)find(&b, b.poses[i].block[k])];
    good = good && sort_list(&b, uses);
    if (good) {
        half(out, 2);
        half(out + 2, (int)groups);
        for (unsigned i = 0; i < b.count; ++i) {
            inverse[b.place[i]] = i;
            uint64_t bits = 0; /* the eight colors with no room between them */
            for (int k = 7; k >= 0; --k) bits = bits << b.depth | (b.list[i] >> 8 * k & 31);
            for (unsigned k = 0; k < b.depth; ++k) out[4 + MODEL * groups + b.depth * b.place[i] + k] = (uint8_t)(bits >> 8 * (b.depth - 1 - k));
        }
    }
    for (unsigned g = 0; good && g < groups; ++g) {
        unsigned n = 0;
        for (unsigned i = 0; i < b.count; ++i) {
            const uint16_t used = uses[g * blocks + inverse[i]];
            if (!used) continue;
            place[n] = i;
            use[n++] = used;
        }
        good = plan_ranges(place, use, n, ranges[g]);
        uint8_t *model = out + 4 + MODEL * g;
        half(model + 4, (int)b.depth);
        for (int i = 0; i < RANGES; ++i) {
            half(model + 6 + 2 * i, (int)ranges[g][i].bits);
            whole(model + 40 + 4 * i, ranges[g][i].base);
        }
        for (int i = 0; i < BLANKS; ++i) {
            half(model + 32 + 2 * i, blank_bits[i]);
            whole(model + 92 + 4 * i, blank_base[i]);
        }
    }
    size_t end = (4 + MODEL * groups + b.depth * blocks + 3) & ~(size_t)3;
    for (unsigned i = 0; good && i < count; ++i) {
        const Pose *p = &b.poses[i];
        const Range *range = ranges[p->group];
        at[i] = (uint32_t)end;
        whole(out + end, 0x05000000);
        whole(out + end + 4, (uint32_t)-(int32_t)end); /* where the models are, seen from here */
        half(out + end + 8, p->rows);
        half(out + end + 10, p->stride);
        Bits bits = {.at = out + end + HEAD, .end = out + room};
        write_bits(&bits, p->group, 6);
        for (unsigned k = 0; k < p->count;) {
            unsigned run = 0;
            while (k + run < p->count && !p->block[k + run]) ++run;
            if (run) {
                write_blanks(&bits, blanks, run);
                k += run;
                continue;
            }
            const uint32_t where = b.place[find(&b, p->block[k++])];
            unsigned r = 0;
            while (r + 1 < RANGES && range[r + 1].first < range[r + 1].end && range[r + 1].base <= where) ++r;
            write_bits(&bits, r, 4);
            write_bits(&bits, where - range[r].base, range[r].bits);
        }
        while (bits.count) write_bits(&bits, 0, 1);
        while ((bits.at - out) & 3) write_bits(&bits, 0, 8);
        good = !bits.full;
        end = (size_t)(bits.at - out);
    }
    *size = end;
    for (unsigned i = 0; b.poses && i < count; ++i) free(b.poses[i].block);
    free(b.poses);
    free(b.list);
    free(b.place);
    free(uses);
    free(place);
    free(use);
    free(inverse);
    free(blanks);
    if (good) return out;
    free(out);
    return NULL;
}
