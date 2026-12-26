#include "native.h"
#include <string.h>

/* See test_arena_create_opponent and Sigma II. Weapon-only files are
 * incomplete. Treat them separately from the unarmed fighter they become. */
const NativeFighter natives[] = {
    {"Sub-Zero", SUB_ZERO, 13, true},
    {"Monk", MONK, 1, true}, {"Staff Monk", 2, 2, false},
    {"Earth Monk", 0, 0, true}, {"Wind Monk", 3, 3, true},
    {"Water Monk", 0x1a, 4, true}, {"Strong Monk", 9, 6, true}, {"Fast Monk", 10, 7, true},
    {"Scorpion", SCORPION, 13, true}, {"Undead Scorpion", 0x11, 14, true},
    {"Guard", 14, 11, true}, {"Prison Guard", 0x14, 15, true},
    {"Water God", 11, 9, true}, {"Fire God", 12, 10, true},
    {"Kia", 13, 20, true}, {"Sareena", 0x1c, 21, true}, {"Jataaka", 0x13, 22, true},
    {"Quan Chi", 0x1b, 23, true}, {"Shinnok", 0x1d, 24, true},
};
const unsigned native_count = sizeof natives / sizeof *natives;

const NativeFighter *native_fighter(unsigned kind)
{
    for (unsigned i = 0; i < native_count; i++)
        if (natives[i].kind == kind) return &natives[i];
    return NULL;
}

/* These resident attacks normally have only an enemy decision entry.
 * New binding in Training, original animation, contacts and waits. */
uint32_t native_technique(unsigned kind)
{
    switch (kind) {
    case 0x0b: return 0x3f820;
    case 0x0e: return 0x4319c;
    case 0x0c: return 0x40164;
    case 0x0d: return 0x42590;
    case 0x13: return 0x42690;
    case 0x1b: return 0x453c8;
    case 0x1c: return 0x498a8;
    default: return 0;
    }
}

static uint32_t copy_file(Regions *layout, const Image *clean, unsigned id)
{
    uint32_t start, end;
    image_file(clean, id, &start, &end);
    if (!start || end <= start || end > 0x1000000) return 0;
    /* Normal and frozen palette requests can read a full 256 colors
     * even when the last palette in a package contains fewer entries. */
    Region *r = region_new(layout, end - start + 512);
    if (!r) return 0;
    memcpy(r->bytes, clean->data + start, end - start);
    return r->base;
}

/* Some test characters really have 800B0E80 (10 x 10, zero damage)
 * where player_dispatch expects a normal or close opener. Use their own
 * corresponding standing strike for an absent close opener. For other
 * missing inputs borrow the matching ordinary Sub-Zero record. Copy it
 * before SOUL can apply custom reach to the player. Never edit a real
 * character-specific strike, a special, or the original image on disk. */
static bool complete_normals(Regions *layout, Image *image, unsigned kind)
{
    const uint32_t lists = 0xaf340 + 0xc00, bias = 0x7ffff400;
    const uint32_t table = image_word(image, lists + 4 * kind) - bias;
    const uint32_t standard = image_word(image, lists + 4 * SUB_ZERO) - bias;
    Region *records = NULL;
    for (unsigned i = 0; i < 16; i++) {
        if (image_word(image, table + 4 * i) != 0x800b0e80) continue;
        if (i >= 14) {
            image_put(image, table + 4 * i, image_word(image, table + (i == 15 ? 8 : 0)));
            continue;
        }
        if (!records) records = region_new(layout, 16 * 16);
        if (!records) return false;
        const uint32_t at = image_word(image, standard + 4 * i) - bias;
        if (at > 0x1000000 - 16) return false;
        memcpy(records->bytes + 16 * i, image->data + at, 16);
        image_put(image, table + 4 * i, records->base + 16 * i);
    }
    return true;
}

/* player_process uses primary E and F as a pair of seven-phase programs.
 * The first two are the openers. The third loops back through the first
 * contact. The fourth and fifth retract either hand. The last two switch to
 * the opposite program at its second or first strike. Enemy control may
 * need only the first phase, or alias these to a completely different move.
 * Give only those incomplete pairs private player entries. Do not edit
 * their shared original bytes (in particular, the close combo at 0x10). */
typedef struct {
    uint16_t start;
    uint8_t first, second; /* words before each zero, zero second repeats the lead */
} Punch;

static bool punch_programs(Region *r, unsigned kind)
{
    /* USA Rev. 0. Offsets and terminators checked against both loaded slots.
     * Fast Monk's first phase includes rate/sound commands. Keep these. */
    static const Punch programs[NATIVE_KINDS][2] = {
        [0x00] = {{0x214, 3, 3}, {0x23c, 4, 3}},
        [0x03] = {{0x2e8, 3, 3}, {0x340, 3, 0}},
        [0x0a] = {{0x270, 11, 0}, {0x22c, 10, 0}},
        [0x0d] = {{0x4d0, 3, 3}, {0x460, 3, 3}},
        [0x0e] = {{0x3f8, 3, 3}, {0x434, 3, 3}},
        [0x13] = {{0x3f0, 5, 0}, {0x3bc, 4, 0}},
        [0x14] = {{0x278, 3, 3}, {0x2b4, 3, 0}},
        [0x1a] = {{0x2ec, 3, 6}, {0x32c, 3, 0}},
        [0x1c] = {{0x4ac, 4, 0}, {0x4ac, 4, 0}},
        [0x1d] = {{0x35c, 3, 0}, {0x35c, 3, 0}}
    };
    const Punch *p = programs[kind];
    if (!p->start) return true;
    uint32_t offset[2], at = r->size;
    for (unsigned i = 0; i < 2; ++i) {
        offset[i] = at;
        at += 4u * (p[i].first + (p[i].second ? p[i].second : p[i].first) + 2 + 5 + 3 + 3 + 3 + 3);
    }
    if (!region_resize(r, at)) return false;
    Image file = {.data = r->bytes};
    for (unsigned i = 0; i < 2; ++i) {
        const uint32_t slot = 4 * (14 + i), start = p[i].start;
        const uint32_t second = p[i].second ? start + 4u * (1 + p[i].first) : start;
        const uint32_t n = p[i].second ? p[i].second : p[i].first;
        if (image_word(&file, slot) != start || image_word(&file, start + 4 * p[i].first) ||
            image_word(&file, second + 4 * n)) return false;
        /* Find the last three pictures before contact. The only command
         * sequences in these openers are Fast Monk's two-word trailer and
         * four-word prefix, outside the three picture words. */
        const unsigned trail = kind == 0x0a ? 2 : 0;
        const uint32_t lead = start + 4 * (p[i].first - trail - 3);
        const uint32_t follow = second + 4 * (n - trail - 3);
        const uint32_t a = image_word(&file, lead), b = image_word(&file, lead + 4);
        const uint32_t c = image_word(&file, follow), d = image_word(&file, follow + 4);
        const uint32_t other = offset[1 - i];
        const uint32_t tail[] = {
            d, c, 1, offset[i] + lead - start + 8, 0,
            b, a, 0, d, c, 0,
            1, other + 4u * (1 + p[1 - i].first), 0,
            1, other, 0
        };
        image_put(&file, slot, offset[i]);
        at = offset[i];
        memcpy(r->bytes + at, r->bytes + start, 4u * (1 + p[i].first));
        at += 4u * (1 + p[i].first);
        memcpy(r->bytes + at, r->bytes + second, 4u * (1 + n));
        at += 4u * (1 + n);
        for (unsigned j = 0; j < sizeof tail / sizeof *tail; ++j, at += 4) image_put(&file, at, tail[j]);
    }
    return at == r->size && !*file.error;
}

bool native_build(NativeBody *body, Regions *layout, Image *clean, unsigned kind, bool player)
{
    const NativeFighter *f = native_fighter(kind);
    if (!f || (f->human && !complete_normals(layout, clean, kind))) return false;
    const uint32_t row = 0x9ac0c + 0xc00 + 28u * f->test;
    const uint32_t source = kind == SUB_ZERO ? SCORPION : kind;
    if (image_word(clean, row + 16) != source) return false;
    body->slot = image_word(clean, row);
    body->extra_slot = image_word(clean, row + 8);
    if (body->slot != image_word(clean, 0xa0324 + 0xc00 + 4 * source)) return false;
    body->file = copy_file(layout, clean, image_word(clean, row + 4));
    if (kind == 9 && body->file) {
        /* Strong Monk aliases both rolling attacks to a two-frame jump
         * loop. player_poll_air_strike advances past a phase terminator
         * on a miss. Give it two bounded phases from his own jump. */
        Region *r = region_find(layout, body->file);
        const uint32_t tail = r->size - 512;
        if (!region_resize(r, r->size + 32)) return false;
        uint8_t *file = r->bytes;
        const uint32_t jump = (uint32_t)file[0x62] << 8 | file[0x63];
        if (jump != 0x5f0 || memcmp(file + 0x60, file + 0x68, 4)) return false;
        uint8_t *at = file + tail + 512;
        memcpy(at, file + jump, 8);
        memcpy(at + 8, file + jump + 4, 4);
        memcpy(at + 16, file + jump + 4, 4);
        memcpy(at + 20, file + jump, 4);
        for (unsigned i = 0; i < 4; ++i)
            file[0x60 + i] = file[0x64 + i] = file[0x5c + i] = (uint8_t)((tail + 512) >> (24 - i * 8));
    }
    if (player && body->file && !punch_programs(region_find(layout, body->file), kind)) return false;
    if (body->extra_slot) body->extra = copy_file(layout, clean, image_word(clean, row + 12));
    return body->file && (!body->extra_slot || body->extra);
}
