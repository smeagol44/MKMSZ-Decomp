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

bool native_build(NativeBody *body, Regions *layout, const Image *clean, unsigned kind)
{
    const NativeFighter *f = native_fighter(kind);
    if (!f) return false;
    const uint32_t row = 0x9ac0c + 0xc00 + 28u * f->test;
    const uint32_t source = kind == SUB_ZERO ? SCORPION : kind;
    if (image_word(clean, row + 16) != source) return false;
    body->slot = image_word(clean, row);
    body->extra_slot = image_word(clean, row + 8);
    if (body->slot != image_word(clean, 0xa0324 + 0xc00 + 4 * source)) return false;
    body->file = copy_file(layout, clean, image_word(clean, row + 4));
    if (body->extra_slot) body->extra = copy_file(layout, clean, image_word(clean, row + 12));
    return body->file && (!body->extra_slot || body->extra);
}
