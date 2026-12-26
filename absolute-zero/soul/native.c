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

/* Columns use Run with HP, LP, HK, LK, forward HP and forward LP.
 * The first column of the seven original moves is also used by sim 3.
 * Numbers are resident entry offsets, never addresses supplied by a file. */
static const NativeMove moves[NATIVE_KINDS][NATIVE_COMMANDS] = {
    [0x09] = {{0x3cff4, "Power grab"}, {0x3d3d4, "Leaping slam"}},
    [0x0b] = {{0x3f820, "Ground wave"}, {0x3fa08, "High wave"}, {0x3e0dc, "Ground strike"},
              {0x3da84, "Rising strikes"}},
    [0x0c] = {{0x40164, "Short flame"}, {0x4078c, "Advance"}, {0x3ffc4, "Uppercut"},
              {0x40380, "Relocate"}},
    [0x0d] = {{0x42590, "Looping blade"}, {0x42630, "Returning attack"}},
    [0x0e] = {{0x4319c, "High shot"}, {0x4323c, "Low shot"}},
    [0x11] = {{0x41918, "Spear"}, {0x41abc, "Teleport dive"}},
    [0x13] = {{0x42690, "Strike"}, {0x42fd4, "Thrown shot"}, {0x427a8, "Leap"}, {0x429bc, "Double strike"}},
    [0x1b] = {{0x453c8, "Flying shot"}, {0x45a0c, "Burst"}, {0x46c94, "Thrown shot"},
              {0x45e88, "Alignment"}, {0x44cb4, "Vanish"}, {0x46318, "Pulse"}},
    [0x1c] = {{0x498a8, "Projectile"}, {0x492dc, "Dash"}, {0x49940, "Kick pair"},
              {0x49434, "Retreating strike"}, {0x49aa8, "Punch pair"}, {0x49540, "Strike"}},
    [0x1d] = {{0x4796c, "Descending shot"}, {0x4851c, "Trailing shot"}, {0x47e10, "Volley"}}
};

const NativeMove *native_move(unsigned kind, unsigned index)
{
    if (kind >= NATIVE_KINDS || index >= NATIVE_COMMANDS || !moves[kind][index].entry) return NULL;
    return &moves[kind][index];
}

unsigned native_count_moves(unsigned kind, bool original)
{
    if (original) {
        switch (kind) {
        case 0x0b: case 0x0c: case 0x0d: case 0x0e: case 0x13: case 0x1b: case 0x1c: return 1;
        default: return 0;
        }
    }
    unsigned count = 0;
    while (native_move(kind, count)) ++count;
    return count;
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

/* A normal uses the contact phase and then consumes a second phase on
 * recovery. On an air miss the controller steps over the contact zero.
 * Some guests have just the lead, or a continuous somersault with no
 * contact zero at all. Group aliases of each such Rev. 0 sequence. */
static bool strike_programs(Region *r, unsigned kind)
{
    static const struct {
        uint8_t kind, first, last, frames;
        uint16_t start;
        bool loop;
    } single[] = {
        {0, 0x10, 0x10, 3, 0x26c, false}, {0, 0x17, 0x19, 4, 0x318, false},
        {1, 0x10, 0x10, 3, 0x324, false}, {3, 0x10, 0x10, 3, 0x340, false},
        {10, 8, 10, 3, 0x2e0, false}, {10, 0x13, 0x13, 4, 0x3b8, false},
        {10, 0x17, 0x19, 4, 0x3b8, false},
        {11, 8, 8, 6, 0x480, false}, {11, 11, 11, 6, 0x480, false},
        {11, 0x11, 0x15, 6, 0x564, false}, {11, 0x17, 0x19, 6, 0x564, false},
        {12, 0x10, 0x10, 3, 0x4ec, false}, {12, 0x13, 0x13, 4, 0x588, false},
        {12, 0x17, 0x19, 4, 0x588, false}, {14, 0x11, 0x15, 3, 0x4b8, false},
        {0x14, 0x10, 0x10, 3, 0x2b4, false}, {0x14, 0x17, 0x17, 3, 0x330, false},
        {0x14, 0x18, 0x18, 10, 0x35c, true}, {0x1a, 0x10, 0x10, 3, 0x32c, false},
        {0x1a, 0x18, 0x18, 9, 0x3ec, true}, {0x1b, 0x18, 0x18, 9, 0x84c, true},
        {0x1d, 8, 11, 3, 0x35c, false}, {0x1d, 0x10, 0x10, 3, 0x35c, false},
        {0x1d, 0x11, 0x15, 3, 0x36c, false}, {0x1d, 0x17, 0x19, 3, 0x36c, false}
    };
    for (unsigned i = 0; i < sizeof single / sizeof *single; ++i) {
        if (single[i].kind != kind) continue;
        const uint32_t at = r->size, start = single[i].start, end = start + 4u * single[i].frames;
        /* Reach contact before the air poll ends at 16 ticks. */
        const unsigned lead = single[i].loop ? 6 : single[i].frames;
        if (end + 8 > at || !region_resize(r, at + 4u * (lead + 4))) return false;
        Image file = {.data = r->bytes};
        if (image_word(&file, end) != (unsigned)single[i].loop ||
            (single[i].loop && image_word(&file, end + 4) != start + 4)) return false;
        for (unsigned slot = single[i].first; slot <= single[i].last; ++slot) {
            if (image_word(&file, 4 * slot) != start) return false;
            image_put(&file, 4 * slot, at);
        }
        for (unsigned j = 0; j < lead; ++j) {
            const uint32_t picture = image_word(&file, start + j * 4);
            if (picture < 0x104 || picture >= at) return false;
            image_put(&file, at + j * 4, picture);
        }
        /* The zero-filled extension supplies both phase terminators. */
        image_put(&file, at + 4 * (lead + 1), image_word(&file, start + 4));
        image_put(&file, at + 4 * (lead + 2), image_word(&file, start));
        if (*file.error) return false;
    }
    return true;
}

bool native_build(NativeBody *body, Regions *layout, Image *clean, unsigned kind, bool player, bool ledge)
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
    if (player && body->file) {
        Region *r = region_find(layout, body->file);
        if (!punch_programs(r, kind) || !strike_programs(r, kind)) return false;
        if (ledge && kind != SUB_ZERO && kind != SCORPION) {
            /* Enemy files have no ledge program. Give the attached action
             * a grab phase and a holding loop from this body's own jump.
             * Keep its secondary table (including any aliases) intact. */
            uint32_t at = r->size;
            if (!region_resize(r, at + 32)) return false;
            Image file = {.data = r->bytes};
            uint32_t jump = image_word(&file, 4 * 0x16);
            if (jump >= at - 8) return false;
            uint32_t first = image_word(&file, jump), second = image_word(&file, jump + 4);
            if (first < 256 || first >= at) return false;
            if (second < 256 || second >= at) second = first;
            uint32_t script[] = {first, second, 0, second, second, 1, at + 12, 0};
            for (int i = 0; i < 8; ++i) image_put(&file, at + 4*i, script[i]);
            body->hang = at;
        }
    }
    if (body->extra_slot) body->extra = copy_file(layout, clean, image_word(clean, row + 12));
    return body->file && (!body->extra_slot || body->extra);
}
