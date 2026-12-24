#include <byward/deflate.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const uint8_t *at, *end;
    uint32_t held;
    unsigned bits;
    bool bad;
} Packed;
enum { LONGEST = 15, LETTERS = 288 };
typedef struct {
    uint16_t count[LONGEST + 1], symbol[LETTERS];
} Code;

static unsigned take(Packed *p, unsigned count)
{
    while (p->bits < count) {
        if (p->at == p->end) {
            p->bad = true;
            return 0;
        }
        p->held |= (uint32_t)*p->at++ << p->bits;
        p->bits += 8;
    }
    const unsigned n = p->held & ((1u << count) - 1);
    p->held >>= count;
    p->bits -= count;
    return n;
}

static void make_code(Code *c, const uint8_t *length, unsigned count)
{
    unsigned first[LONGEST + 2] = {0};
    memset(c, 0, sizeof *c);
    for (unsigned i = 0; i < count; ++i) ++c->count[length[i]];
    c->count[0] = 0;
    for (unsigned i = 1; i <= LONGEST; ++i) first[i + 1] = first[i] + c->count[i];
    for (unsigned i = 0; i < count; ++i)
        if (length[i]) c->symbol[first[length[i]]++] = (uint16_t)i;
}

static unsigned letter(Packed *p, const Code *c)
{
    int code = 0, first = 0, index = 0;
    for (int length = 1; length <= LONGEST && !p->bad; ++length) {
        code |= (int)take(p, 1);
        const int count = c->count[length];
        if (code - count < first) return c->symbol[index + code - first];
        index += count;
        first = (first + count) << 1;
        code <<= 1;
    }
    p->bad = true;
    return 0;
}

static void read_codes(Packed *p, Code *letters, Code *distances)
{
    static const uint8_t place[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    uint8_t length[LETTERS + 32] = {0};
    Code lengths;
    const unsigned many = take(p, 5) + 257, far = take(p, 5) + 1, codes = take(p, 4) + 4;
    for (unsigned i = 0; i < codes; ++i) length[place[i]] = (uint8_t)take(p, 3);
    make_code(&lengths, length, 19);
    memset(length, 0, sizeof length);
    for (unsigned i = 0; i < many + far && !p->bad;) {
        const unsigned n = letter(p, &lengths);
        unsigned times = 1;
        uint8_t value = (uint8_t)n;
        if (n > 15) {
            value = n == 16 && i ? length[i - 1] : 0;
            times = n == 16 ? 3 + take(p, 2) : n == 17 ? 3 + take(p, 3) : 11 + take(p, 7);
        }
        if (i + times > many + far) p->bad = true;
        while (times-- && !p->bad) length[i++] = value;
    }
    if (many > LETTERS) p->bad = true;
    if (p->bad) return;
    make_code(letters, length, many);
    make_code(distances, length + many, far);
}

static const uint16_t length_base[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                             31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
static const uint8_t length_more[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};

static unsigned distance_more(unsigned d)
{
    return d < 4 ? 0 : d / 2 - 1;
}

static unsigned distance_base(unsigned d)
{
    return (d < 4 ? d : (2u + (d & 1)) << distance_more(d)) + 1;
}

size_t inflate_bytes(const uint8_t *in, size_t size, uint8_t *out, size_t room)
{
    Packed p = {.at = in, .end = in + size};
    size_t made = 0;
    for (bool last = false; !last && !p.bad;) {
        last = take(&p, 1);
        const unsigned kind = take(&p, 2);
        Code letters, distances;
        if (kind == 0) {
            p.held = p.bits = 0;
            const unsigned count = take(&p, 16);
            take(&p, 16);
            if (p.bad || count > (size_t)(p.end - p.at) || count > room - made) return 0;
            memcpy(out + made, p.at, count);
            p.at += count;
            made += count;
            continue;
        }
        if (kind == 1) {
            uint8_t length[LETTERS];
            for (int i = 0; i < LETTERS; ++i) length[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            make_code(&letters, length, LETTERS);
            memset(length, 5, 30);
            make_code(&distances, length, 30);
        } else if (kind == 2)
            read_codes(&p, &letters, &distances);
        else
            return 0;
        while (!p.bad) {
            unsigned n = letter(&p, &letters);
            if (p.bad || n == 256) break;
            if (n < 256) {
                if (made == room) return 0;
                out[made++] = (uint8_t)n;
                continue;
            }
            if ((n -= 257) >= 29) return 0;
            const unsigned count = length_base[n] + take(&p, length_more[n]), d = letter(&p, &distances);
            if (d >= 30) return 0;
            const size_t back = distance_base(d) + take(&p, distance_more(d));
            if (p.bad || back > made || count > room - made) return 0;
            for (unsigned i = 0; i < count; ++i, ++made) out[made] = out[made - back];
        }
    }
    return p.bad ? 0 : made;
}

/* ---- The other way ------------------------------------------------------- */

/* One block with the fixed codes and matches from the last 32 KB. Pictures and
 * definitions shrink well enough with it. */
typedef struct {
    uint8_t *out;
    size_t size, room;
    uint32_t held;
    unsigned bits;
    bool bad;
} Packer;

static void give(Packer *p, unsigned value, unsigned count)
{
    p->held |= (uint32_t)value << p->bits;
    p->bits += count;
    while (p->bits >= 8) {
        if (p->size == p->room) {
            uint8_t *more = realloc(p->out, p->room = p->room * 2 + 256);
            if (!more) p->bad = true;
            else p->out = more;
        }
        if (p->bad) p->size = 0;
        if (p->out) p->out[p->size++] = (uint8_t)p->held;
        p->held >>= 8;
        p->bits -= 8;
    }
}

/* Codes go in from their highest bit. */
static void give_code(Packer *p, unsigned code, unsigned count)
{
    unsigned turned = 0;
    for (unsigned i = 0; i < count; ++i) turned |= (code >> i & 1) << (count - 1 - i);
    give(p, turned, count);
}

static void give_letter(Packer *p, unsigned n)
{
    if (n < 144) give_code(p, 0x30 + n, 8);
    else if (n < 256) give_code(p, 0x190 + n - 144, 9);
    else if (n < 280) give_code(p, n - 256, 7);
    else give_code(p, 0xc0 + n - 280, 8);
}

uint8_t *deflate_bytes(const uint8_t *in, size_t size, size_t *out_size)
{
    enum { REACH = 32768, KEYS = 1 << 15, TRIES = 48 };
    int32_t *latest = malloc(KEYS * sizeof *latest), *before = malloc((size + 1) * sizeof *before);
    Packer p = {.out = malloc(256), .room = 256};
    p.bad = !latest || !before || !p.out;
    for (int i = 0; !p.bad && i < KEYS; ++i) latest[i] = -1;
    give(&p, 3, 3);
    for (size_t i = 0; !p.bad && i < size;) {
        size_t best = 0, back = 0;
        if (i + 3 <= size) {
            const unsigned key = (in[i] << 10 ^ in[i + 1] << 5 ^ in[i + 2]) & (KEYS - 1);
            int tries = TRIES;
            for (int32_t at = latest[key]; at >= 0 && i - (size_t)at <= REACH && tries--; at = before[at]) {
                size_t n = 0;
                while (n < 258 && i + n < size && in[(size_t)at + n] == in[i + n]) ++n;
                if (n > best) {
                    best = n;
                    back = i - (size_t)at;
                }
            }
        }
        if (best < 3) best = 1;
        if (best == 1) give_letter(&p, in[i]);
        else {
            unsigned n = 28, d = 29;
            while (length_base[n] > best) --n;
            while (distance_base(d) > back) --d;
            give_letter(&p, 257 + n);
            give(&p, (unsigned)best - length_base[n], length_more[n]);
            give_code(&p, d, 5);
            give(&p, (unsigned)back - distance_base(d), distance_more(d));
        }
        for (size_t end = i + best; i < end; ++i)
            if (i + 3 <= size) {
                const unsigned key = (in[i] << 10 ^ in[i + 1] << 5 ^ in[i + 2]) & (KEYS - 1);
                before[i] = latest[key];
                latest[key] = (int32_t)i;
            }
    }
    give_letter(&p, 256);
    give(&p, 0, 7);
    free(latest);
    free(before);
    if (p.bad) {
        free(p.out);
        p.out = NULL;
    }
    *out_size = p.size;
    return p.out;
}

uint32_t crc32_bytes(uint32_t crc, const uint8_t *data, size_t size)
{
    crc = ~crc;
    while (size--) {
        crc ^= *data++;
        for (int i = 0; i < 8; ++i) crc = crc >> 1 ^ (crc & 1 ? 0xedb88320u : 0);
    }
    return ~crc;
}
