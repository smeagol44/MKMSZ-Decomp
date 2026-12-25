#ifndef AZ_DRAWN_H
#define AZ_DRAWN_H
/* Pictures of pickups that the game has none for, because only a multiworld
 * has such things: our own small drawings, made of palette numbers. */
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    DRAWN_KEY,   /* six colored balls in a ring: another player needs it */
    DRAWN_OTHER, /* the same, pale: another player can use it */
    DRAWN_WAY,   /* a doorway: a stage opens */
    DRAWN_COUNT
} Drawn;
enum { DRAWN_SIDE = 21, DRAWN_COLORS = 16 };
unsigned drawn_frames(Drawn drawn);
/* DRAWN_SIDE squared: one byte for each pixel, row by row. 0 is clear. */
void drawn_picture(Drawn drawn, unsigned frame, uint8_t *pixels);
/* DRAWN_COLORS of them as the console has them: five bits each for blue, green and red. */
void drawn_palette(Drawn drawn, uint16_t *colors);
#endif
