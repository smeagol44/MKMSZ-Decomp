#ifndef MKMSZ_FLOOR_CONTACT_H
#define MKMSZ_FLOOR_CONTACT_H

#include "floor_search.h"

/* The contact view of one scene floor, 0xB8 bytes. Points run from the
 * left end to the right end as signed offsets from x and y.
 *
 * All 325 stock floors store two to four points, and the entry after the
 * last one is zero. The search reads that entry when no point lies to the
 * right of the actor, so five entries bound every access. No recognized
 * code changes the count or the points. tools/floor_records.py checks this. */
typedef struct {
    int x, y, z;
    int point_count;
    FloorPoint points[5];
    byte pad38[0x5C];
    u32 flags;
    int field98;
    byte pad9C[0x10];
    int lower_bound;
    byte padB0[4];
    int step;
} ContactFloor;
typedef char check_contact_floor[sizeof(ContactFloor) == 0xB8 ? 1 : -1];

/* Nonzero when this floor holds the actor after the call. index is the
 * floor's row in scene_floors. */
extern int actor_resolve_floor_contact(ContactFloor *floor, Actor *actor,
                                       Controller *controller, int index);

#endif
