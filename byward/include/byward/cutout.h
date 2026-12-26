#ifndef BYWARD_CUTOUT_H
#define BYWARD_CUTOUT_H
/* Pictures of a few colors that are cut up, turned and put together again:
 * what making one pose out of others needs. A dot is the number of a color,
 * 0 for none, and nothing here mixes colors or makes new ones. */
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int width, height;
    uint8_t *dots;
} Cutout;

/* Cutouts live as long as their easel. When memory runs out, `failed` is
 * set and what comes back has no dots, which all functions here accept. */
typedef struct {
    void **sheet;
    unsigned count, room;
    bool failed;
} Easel;
void easel_clear(Easel *easel);
Cutout cutout_new(Easel *easel, int width, int height);
uint8_t cutout_at(const Cutout *c, int x, int y); /* 0 outside */
void cutout_set(Cutout *c, int x, int y, uint8_t dot);

typedef struct {
    int left, top, right, bottom; /* the last two are outside */
} Extent;
Extent cutout_extent(const Cutout *c); /* of what isn't empty */
/* A piece, also one that reaches beyond the edges. */
Cutout cutout_cut(Easel *easel, const Cutout *c, Extent piece);
Cutout cutout_trim(Easel *easel, const Cutout *c, Extent *kept);
/* Takes the piece out that this dot belongs to: all that hang together, also
 * by their corners. It comes back in a frame of the same size. */
Cutout cutout_lift(Easel *easel, Cutout *c, int x, int y);
/* Everything in `from` that isn't empty, with its corner at x, y. */
void cutout_paste(Cutout *to, const Cutout *from, int x, int y);
/* The first and the last dot of a row. False if it's empty. */
bool cutout_row(const Cutout *c, int y, int *first, int *last);

/* Turned counterclockwise by degrees around a point, in the same frame. */
Cutout cutout_turn(Easel *easel, const Cutout *c, double degrees, double x, double y);
/* The same with smooth edges: eight times as large while it's turned, with
 * the Scale2x rule in between. It is known as RotSprite. */
Cutout cutout_turn_smooth(Easel *easel, const Cutout *c, double degrees, double x, double y);
/* Around its middle, in a frame that it fits in. */
Cutout cutout_turn_whole(Easel *easel, const Cutout *c, double degrees);
/* Twice as large by the Scale2x rule, `times` times. */
Cutout cutout_grow(Easel *easel, const Cutout *c, int times);
#endif
