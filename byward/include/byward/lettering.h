#ifndef BYWARD_LETTERING_H
#define BYWARD_LETTERING_H
/* Letters in place of a game's bitmap font: the shapes come from TrueType
 * outlines, the places, sizes and colors from the bitmaps. A picture is made
 * for the exact number of pixels that it covers, so it is sharp at any size. */
#include <byward/asset.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    const char *text;          /* UTF-8, a letter or a word */
    unsigned face;
    int width, height;         /* of the picture in pixels */
    float left, right;         /* where the ink begins and ends across */
    float top, bottom;         /* of a capital letter without overshoot */
    bool mark;                 /* top and bottom are those of the ink instead, as for a comma */
    bool natural;              /* keep the proportions of the outline, in the middle of left and right */
    uint32_t fill, edge, drop; /* red in the first byte. An alpha of 0 leaves it out */
    float edge_width;          /* in pixels, around the letter */
    bool soft;                 /* the edge fades out */
    float drop_x, drop_y;      /* where the shadow lies */
} Letter;

/* What draws them, for code that doesn't know the renderer. The picture stays
 * valid until the next call. NULL if the face lacks the letter. */
typedef struct {
    const uint32_t *(*draw)(void *context, const Letter *letter);
    void *context;
} LetterSource;

typedef struct Lettering Lettering;
#ifdef __cplusplus
extern "C" {
#endif
/* Whether a file is a font with outlines, all within its size. */
bool lettering_accepts(Asset file);
/* The files have to stay in memory. One that isn't accepted counts as a face
 * without letters. */
Lettering *lettering_open(const Asset *faces, unsigned count);
void lettering_close(Lettering *l);
bool lettering_has(const Lettering *l, unsigned face, const char *text);
const uint32_t *lettering_draw(Lettering *l, const Letter *letter);
LetterSource lettering_source(Lettering *l);
#ifdef __cplusplus
}
#endif
#endif
