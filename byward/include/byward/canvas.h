#ifndef BYWARD_CANVAS_H
#define BYWARD_CANVAS_H
/* Pictures of a few colors that are cut up, turned and put together again:
 * what making one pose out of others needs. A dot is the number of a color,
 * 0 for none, and nothing here mixes colors or makes new ones. */
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int width, height;
    uint8_t *dots;
} Canvas;

/* Canvases live as long as their easel. When memory runs out, `failed` is
 * set and what comes back has no dots, which all functions here accept. */
typedef struct {
    void **sheet;
    unsigned count, room;
    bool failed;
} Easel;
void easel_clear(Easel *easel);
Canvas canvas_new(Easel *easel, int width, int height);
uint8_t canvas_at(const Canvas *c, int x, int y); /* 0 outside */
void canvas_set(Canvas *c, int x, int y, uint8_t dot);

typedef struct {
    int left, top, right, bottom; /* the last two are outside */
} Extent;
Extent canvas_extent(const Canvas *c); /* of what isn't empty */
/* A piece, also one that reaches beyond the edges. */
Canvas canvas_cut(Easel *easel, const Canvas *c, Extent piece);
Canvas canvas_trim(Easel *easel, const Canvas *c, Extent *kept);
/* Everything in `from` that isn't empty, with its corner at x, y. */
void canvas_paste(Canvas *to, const Canvas *from, int x, int y);
/* The first and the last dot of a row. False if it's empty. */
bool canvas_row(const Canvas *c, int y, int *first, int *last);

/* Turned counterclockwise by degrees around a point, in the same frame. */
Canvas canvas_turn(Easel *easel, const Canvas *c, double degrees, double x, double y);
/* The same with smooth edges: eight times as large while it's turned, with
 * the Scale2x rule in between. It is known as RotSprite. */
Canvas canvas_turn_smooth(Easel *easel, const Canvas *c, double degrees, double x, double y);
/* Around its middle, in a frame that it fits in. */
Canvas canvas_turn_whole(Easel *easel, const Canvas *c, double degrees);
/* Twice as large by the Scale2x rule, `times` times. */
Canvas canvas_grow(Easel *easel, const Canvas *c, int times);
#endif
