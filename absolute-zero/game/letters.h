#ifndef AZ_LETTERS_H
#define AZ_LETTERS_H
#include "pictures.h"
#include <byward/lettering.h>

/* The game's bitmap fonts. A letter on the screen is a textured rectangle,
 * and its texture slot says which one it is as long as the slot still holds
 * that font (src/n64/resident/render/glyph_text.c). */
typedef enum { FACE_ROMAN, FACE_ITALIC, FACE_BLOCK, FACE_PLAIN, FACE_STORY, FACE_CLEAR, FACE_COUNT } Typeface;
/* How words look: the bitmaps, the same shapes in full resolution, or one
 * clear typeface for all of them. */
typedef enum { TEXT_ORIGINAL, TEXT_ENHANCED, TEXT_CLEAR } TextLook;

typedef struct {
    char text[16];
    Typeface face;
    uint16_t width, height;           /* of the bitmap */
    uint32_t hash;
    float left, right, top, bottom;   /* as in Letter, in texels */
    bool mark, word;
    uint8_t fill, drop, edge;         /* palette entries, 0 for none */
    float drop_x, drop_y, edge_width; /* in texels */
} Glyph;
typedef struct Letters Letters;

Letters *letters_open(const uint8_t *rom);
void letters_close(Letters *l);
/* What a slot shows if it holds this bitmap, or NULL. */
const Glyph *letters_find(const Letters *l, unsigned slot, const Drawing *shown);

/* The letter as `look` draws it, `scale` pixels to a texel, with LETTER_ROOM
 * texels around the bitmap for what reaches out of it. */
enum { LETTER_ROOM = 3 };
Letter letter_of(const Glyph *g, TextLook look, const uint32_t colors[256], float scale);
#endif
