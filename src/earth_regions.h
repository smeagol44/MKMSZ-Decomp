#ifndef MKMSZ_EARTH_REGIONS_H
#define MKMSZ_EARTH_REGIONS_H
#include "actors.h"

/* Earth scene table and corresponding vertex lists.
 * The spike records use the first signed index in the list at +4. */
typedef struct {
    byte pad0[4];
    short *index;
    byte pad8[4];
    int initial_x, initial_y, initial_z;
    byte pad18[0x14];
    int x, y, z;
    u16 field38;
    byte pad3A[0xA];
    int frame;
} EarthRegion;
typedef struct { u16 x, y, z; } EarthVertex;
typedef char check_vertex[sizeof(EarthVertex) == 6 ? 1 : -1];
typedef char check_region[sizeof(EarthRegion) == 0x48 ? 1 : -1];
extern EarthRegion *field_80111FF8;
extern EarthVertex **field_800BF28C;

#endif
