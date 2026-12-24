#include "donor.h"
#include <byward/deflate.h>
#include <byward/sha256.h>
#include <stdlib.h>
#include <string.h>

/* Where things lie in the donor's image. An address of its resident part is
 * the offset in the image and 0x80000000. */
enum {
    FIGHTER_DATA = 0xa247c,  /* start and end for each fighter */
    FIGHTER_PAIRS = 0xa257c, /* the same for his table of pixel pairs */
    BANK = 0xa8f588, BANK_PACKED = 0x17ae0, BANK_SIZE = 0x1f720,
    EVENTS = 0xaa7090, EVENTS_PACKED = 0x7a6, EVENTS_SIZE = 0x2730,
    NOTES = 0xaa7836, NOTES_LONGEST = 0x4000,
    PAIRS = 0x100, PARTS = 8, WIDEST = 1024
};

static uint32_t word(const uint8_t *rom, uint32_t at)
{
    at &= 0xffffff;
    if (at > DONOR_SIZE - 4) return 0;
    return (uint32_t)rom[at] << 24 | (uint32_t)rom[at + 1] << 16 | (uint32_t)rom[at + 2] << 8 | rom[at + 3];
}

static int signed_half(const uint8_t *rom, uint32_t at)
{
    const uint32_t n = word(rom, at) >> 16;
    return n & 0x8000 ? (int)n - 0x10000 : (int)n;
}

void donor_order(uint8_t *rom, size_t size)
{
    const size_t turn = size < 4 ? 0 : rom[0] == 0x37 ? 1 : rom[0] == 0x40 ? 3 : 0;
    if (!turn || size % 4) return;
    for (size_t i = 0; i < size; i += 4) {
        const uint8_t old[4] = {rom[i], rom[i + 1], rom[i + 2], rom[i + 3]};
        for (size_t k = 0; k < 4; ++k) rom[i + k] = old[k ^ turn];
    }
}

const char *donor_check(const uint8_t *rom, size_t size)
{
    static const uint8_t sum[32] = {0x30, 0xef, 0xdb, 0xe2, 0x66, 0xdd, 0xa8, 0xb8, 0xb1, 0x26, 0x52, 0xa8, 0xd0, 0xa7, 0x1b, 0x3b,
                                    0x4b, 0xfe, 0xc8, 0x8b, 0xdf, 0x11, 0xed, 0x12, 0xc2, 0x19, 0xf5, 0xc4, 0xe1, 0xea, 0xf7, 0xbb};
    uint8_t digest[32];
    Sha sha;
    if (size != DONOR_SIZE) return "This isn't Mortal Kombat Trilogy for the N64 (USA, Rev. 2).";
    sha_init(&sha);
    sha_add(&sha, rom, DONOR_SIZE);
    sha_end(&sha, digest);
    return memcmp(digest, sum, sizeof sum) ? "This isn't the USA Rev. 2 version, or the image is damaged." : NULL;
}

/* ---- Pictures ------------------------------------------------------------ */

typedef struct {
    const uint8_t *at, *end;
    uint8_t *out;
    size_t made, size;
    bool bad;
} Stream;

static unsigned next(Stream *s)
{
    if (s->at < s->end) return *s->at++;
    s->bad = true;
    return 0;
}

static void put(Stream *s, unsigned pixel, unsigned count)
{
    if (count > s->size - s->made) {
        s->bad = true;
        return;
    }
    memset(s->out + s->made, (int)pixel, count);
    s->made += count;
}

static void eight_colors(Stream *s)
{
    while (!s->bad && s->made < s->size) {
        const unsigned c = next(s);
        if (c & 0x80)
            put(s, 0, (c & 0x7f) + 1);
        else if (c & 0x40) {
            put(s, c >> 3 & 7, 1);
            if (s->made < s->size) put(s, c & 7, 1);
        } else if (c & 7)
            put(s, c & 7, (c >> 3 & 7) + 3);
        else
            put(s, c >> 3 & 7, next(s));
    }
}

static void sixteen_colors(Stream *s)
{
    while (!s->bad && s->made < s->size) {
        const unsigned c = next(s), high = c >> 4, low = c & 15;
        if (c & 0x80)
            put(s, 0, (c & 0x7f) + 7);
        else if (!high)
            put(s, low, next(s));
        else if (high <= 6)
            put(s, low, high);
        else
            for (unsigned left = low + 3; left && !s->bad;) {
                const unsigned two = next(s);
                put(s, two >> 4, 1);
                if (--left) {
                    put(s, two & 15, 1);
                    --left;
                }
            }
    }
}

/* Up to 32 colors, with a table of pixel pairs. Kinds 22 to 24 turn a pair
 * around when the next bit of a list says so; kind 24 has four colors for
 * runs in place of one. */
static void with_pairs(Stream *s, unsigned kind, const uint8_t *pairs)
{
    unsigned fill[4] = {0};
    if (kind == 24)
        for (int i = 0; i < 4; ++i) fill[i] = next(s);
    else if (kind == 23 || kind == 19)
        fill[0] = next(s);
    const uint8_t *turns = NULL;
    size_t turned = 0, turn_bits = 0;
    if (kind >= 22) {
        unsigned bytes = next(s);
        if (bytes & 0x80) bytes = (bytes & 0x7f) << 8 | next(s);
        if (bytes > (size_t)(s->end - s->at)) {
            s->bad = true;
            return;
        }
        turns = s->at;
        turn_bits = 8 * (size_t)bytes;
        s->at += bytes;
    }
    while (!s->bad && s->made < s->size) {
        const unsigned c = next(s), low = c & 31;
        if (c & 0x80) {
            const uint8_t *pair = pairs + 2 * (c & 0x7f);
            const unsigned turn = turned < turn_bits ? turns[turned / 8] >> (7 - turned % 8) & 1 : 0;
            ++turned;
            put(s, pair[turn], 1);
            if (s->made < s->size || kind >= 22) put(s, pair[!turn], 1);
        } else if (c >> 5 == 3)
            put(s, low, next(s));
        else if (c >> 5 == 2)
            put(s, fill[kind == 24 ? low >> 3 : 0], (kind == 24 ? low & 7 : low) + 3);
        else
            put(s, low, 1 + (c >> 5));
    }
}

/* One picture record: {pixels, height and width, origin, palette}. */
static DonorPicture part(const uint8_t *rom, uint32_t base, uint32_t record, const uint8_t *pairs, bool whole_blocks)
{
    const uint32_t at = base + record, image = (base + word(rom, at)) & 0xffffff, size = word(rom, at + 4), colors = word(rom, at + 12);
    DonorPicture p = {.width = (int)(size & 0xffff), .height = (int)(size >> 16), .x = signed_half(rom, at + 8), .y = signed_half(rom, at + 10)};
    const uint32_t head = word(rom, image);
    const unsigned kind = head >> 24 & 0x3f;
    if (!p.width || p.width > WIDEST || !p.height || p.height > WIDEST || image >= DONOR_SIZE) return p;
    p.stride = (p.width + 3) / 4 * 4;
    p.rows = whole_blocks ? (p.height + 1) / 2 * 2 : p.height;
    /* Some hold more rows than their record shows, from the top. */
    Stream s = {rom + image + 4, rom + DONOR_SIZE, NULL, 0, head & 0xffffff, false};
    const size_t wanted = (size_t)(p.stride * p.height);
    if (s.size < wanted || s.size > WIDEST * WIDEST) return p;
    s.out = calloc(1, s.size + (size_t)p.stride);
    if (!s.out) return p;
    if (kind == 15)
        eight_colors(&s);
    else if (kind == 16)
        sixteen_colors(&s);
    else if (kind == 14 || kind == 19 || (kind >= 22 && kind <= 24))
        with_pairs(&s, kind, pairs);
    else
        s.bad = true;
    if (s.bad) {
        free(s.out);
        return p;
    }
    memset(s.out + wanted, 0, s.size + (size_t)p.stride - wanted);
    p.pixels = s.out;
    if (kind == 15 && colors >> 24 == 0x80) p.own_colors = colors;
    return p;
}

DonorPicture picture_over(DonorPicture a, DonorPicture b)
{
    const int left = a.x > b.x ? a.x : b.x, top = a.y > b.y ? a.y : b.y;
    const int right = a.width - a.x > b.width - b.x ? a.width - a.x : b.width - b.x;
    const int bottom = a.height - a.y > b.height - b.y ? a.height - a.y : b.height - b.y;
    DonorPicture out = {.width = left + right, .height = top + bottom, .x = left, .y = top};
    out.stride = (out.width + 3) / 4 * 4;
    out.rows = (out.height + 1) / 2 * 2;
    if (a.pixels && b.pixels && (out.pixels = calloc((size_t)out.stride, (size_t)out.rows)))
        for (int i = 0; i < 2; ++i) {
            const DonorPicture *p = i ? &b : &a;
            for (int y = 0; y < p->height; ++y)
                for (int x = 0; x < p->width; ++x) {
                    const uint8_t pixel = p->pixels[y * p->stride + x];
                    if (pixel) out.pixels[(top - p->y + y) * out.stride + left - p->x + x] = pixel;
                }
        }
    free(a.pixels);
    free(b.pixels);
    return out;
}

DonorPicture donor_picture(const uint8_t *rom, unsigned fighter, ArtKind kind, uint32_t at, uint32_t pairs)
{
    if (kind == ART_SHARED) return part(rom, 0, at, rom + (pairs < DONOR_SIZE - PAIRS ? pairs : 0), false);
    const uint32_t base = word(rom, FIGHTER_DATA + 8 * fighter), own = word(rom, FIGHTER_PAIRS + 8 * fighter);
    const uint8_t *table = rom + (own < DONOR_SIZE - PAIRS ? own : 0);
    if (kind == ART_PART) return part(rom, base, at, table, false);
    DonorPicture whole = part(rom, base, word(rom, base + at), table, true);
    for (unsigned i = 1; i < PARTS && whole.pixels && word(rom, base + at + 4 * i); ++i) {
        whole = picture_over(whole, part(rom, base, word(rom, base + at + 4 * i), table, true));
        whole.own_colors = 0;
    }
    return whole;
}

unsigned donor_colors(const uint8_t *rom, uint32_t palette)
{
    const uint32_t n = word(rom, palette);
    return n > 256 ? 0 : n;
}

uint16_t donor_color(const uint8_t *rom, uint32_t palette, unsigned index)
{
    const unsigned c = word(rom, palette + 4 + 2 * index) >> 16;
    return c & 1 ? (uint16_t)(0x8000 | (c >> 1 & 31) << 10 | (c >> 6 & 31) << 5 | c >> 11) : 0;
}

/* ---- Sounds -------------------------------------------------------------- */

static uint8_t *unpacked(const uint8_t *rom, uint32_t at, size_t packed, size_t room, size_t *size)
{
    uint8_t *out = malloc(room);
    if (packed > DONOR_SIZE - at) packed = DONOR_SIZE - at;
    if (out && (*size = inflate_bytes(rom + at, packed, out, room))) return out;
    free(out);
    return NULL;
}

uint8_t *donor_sound_bank(const uint8_t *rom, size_t *size)
{
    return unpacked(rom, BANK, BANK_PACKED, BANK_SIZE, size);
}

uint8_t *donor_event(const uint8_t *rom, unsigned event, size_t *size)
{
    size_t bytes;
    uint8_t *events = unpacked(rom, EVENTS, EVENTS_PACKED, EVENTS_SIZE, &bytes);
    uint32_t from = 0;
    if (events && event < bytes / 16)
        for (int i = 8; i < 12; ++i) from = from << 8 | events[16 * event + (unsigned)i];
    const bool found = events && event < bytes / 16 && from < DONOR_SIZE - NOTES;
    free(events);
    return found ? unpacked(rom, NOTES + from, NOTES_LONGEST, NOTES_LONGEST, size) : NULL;
}
