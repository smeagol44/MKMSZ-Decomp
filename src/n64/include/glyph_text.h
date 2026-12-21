#ifndef MKMSZ_GLYPH_TEXT_H
#define MKMSZ_GLYPH_TEXT_H

#include "actors.h"

/* The high byte of the first halfword supplies the cursor advance.
 * Only the dimensions are known for this view of the 16-byte records. */
typedef struct { u16 packed_width; byte pad[4]; short height; byte rest[8]; } Glyph;
extern Glyph glyphs[];

void glyph_draw_fixed_text(byte *text);

#endif
