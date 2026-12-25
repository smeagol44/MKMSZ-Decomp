#ifndef AZ_DECOR_H
#define AZ_DECOR_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* What the menus are made of: carved blue stone, the parchment of the game's
 * inventory, and the medallion that turns beside a chosen line. Stone and
 * parchment are computed. The emblem in the wall and the medallion come from
 * the player's own image, so without one the wall is bare and there is no
 * medallion. Colors are texels, red in the first byte. */
typedef enum {
    DECOR_WALL,  /* WALL_WIDTH x WALL_HEIGHT units, the canvas in its middle */
    DECOR_GRAIN, /* a tile to lay over the wall, a texel to a pixel */
    DECOR_SHEET, /* parchment with torn edges, for a panel */
    DECOR_STRIP, /* and for a line or two */
    DECOR_COIN,  /* the medallion, face on */
    DECOR_COUNT
} DecorPart;
/* In units of the canvas. Windows up to 32:9 and down to 4:3 stay covered. */
enum { WALL_WIDTH = 2560, WALL_HEIGHT = 960, STRIP_HEIGHT = 58 };
typedef struct {
    uint32_t *pixels; /* NULL if missing */
    int width, height;
} DecorPicture;
typedef struct Decor {
    DecorPicture part[DECOR_COUNT];
    uint64_t key; /* changes with the image */
} Decor;

/* rom is a clean image, or NULL. false if memory runs out. */
bool decor_open(Decor *d, const uint8_t *rom);
void decor_close(Decor *d);
#endif
