#ifndef MKMSZ_EARTH_REGIONS_H
#define MKMSZ_EARTH_REGIONS_H
#include "actors.h"

/* Earth scene table and corresponding vertex lists.
 * The spike records use the first signed index in the list at +4. */
typedef struct {
    byte pad0[4];
    short *index;
    byte pad8[0x24];
    int x, y;
    byte pad34[0x14];
} EarthRegion;
typedef struct { u16 x, y, z; } EarthVertex;
typedef char check_vertex[sizeof(EarthVertex) == 6 ? 1 : -1];
typedef char check_region[sizeof(EarthRegion) == 0x48 ? 1 : -1];
extern EarthRegion *field_80111FF8;
extern EarthVertex **field_800BF28C;

#endif
