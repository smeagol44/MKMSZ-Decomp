#ifndef ENCOUNTER_BOXES_H
#define ENCOUNTER_BOXES_H

#include "action_calls.h"

/* Only the accessed fields at each absolute address are exposed here. */
typedef struct {
    short x0, y0, z0;
    byte pad6[2];
    short x1, y1, z1;
} Box;
typedef struct { int x, y, z; } Point;

/* The long long member groups the two coordinates in one register pair.
 * Only the individual coordinates are read and written. */
typedef union {
    long long pair;
    struct { int y, x; } p;
} Corner;

extern Box field_80111DD0, field_802E7278;
extern Point field_802C1758, field_802E71E8;
extern Actor *field_802C1900;

#endif
