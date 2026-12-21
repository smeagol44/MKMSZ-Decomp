#ifndef MKMSZ_FLOOR_SEARCH_H
#define MKMSZ_FLOOR_SEARCH_H

#include "actors.h"

/* View of stage table F used by both floor searches. Only the first
 * point_count entries are points. Other fields, including +94 flags,
 * share the remainder of this 0xB8-byte record. */
typedef struct {
    short dx, dy;
    int field4;
} FloorPoint;

typedef struct {
    int x, y, z;
    int point_count;
    FloorPoint points[(0xB8 - 0x10) / sizeof(FloorPoint)];
} FloorSearchRow;

typedef char check_floor_point[sizeof(FloorPoint) == 8 ? 1 : -1];
typedef char check_floor_row[sizeof(FloorSearchRow) == 0xB8 ? 1 : -1];

/* World pixels. Returns the nearest eligible base Y's index or -1.
 * Neither Z distance nor the shape between the endpoints is tested. */
extern int find_floor_by_span(int width, int x, int y);

/* Per-actor sample for secondary sprite translation, independent of
 * the enabled-row mask. The default is 32000 pixels in fixed point. */
extern void actor_sample_floor_y(Actor *actor);

#endif
