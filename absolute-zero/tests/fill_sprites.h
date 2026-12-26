#ifndef AZ_TEST_FILL_SPRITES_H
#define AZ_TEST_FILL_SPRITES_H
#include "character.h"
#include <stdlib.h>

/* Make the encoder deal with a much larger body without changing any
 * frame a move could select. Repeat one pose to bound dictionary size. */
static bool fill_sprites(Character *c)
{
    if (!c || !c->body_colors) return false;
    while (c->sprites < SPRITES_MOST) {
        CharacterPicture *p = &c->sprite[c->sprites++];
        p->width = p->height = 128;
        p->pixels = malloc(128 * 128);
        if (!p->pixels) return false;
        uint32_t x = 12345;
        for (unsigned i = 0; i < 128 * 128; ++i) {
            x = 1664525u * x + 1013904223u;
            p->pixels[i] = (uint8_t)((x >> 20) % (unsigned)c->body_colors);
        }
    }
    return true;
}
#endif
