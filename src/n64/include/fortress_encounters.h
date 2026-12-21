#ifndef FORTRESS_ENCOUNTERS_H
#define FORTRESS_ENCOUNTERS_H

#include "actors.h"

/* +0x04..+0x0A are the region pairs also used during stage setup. */
typedef struct {
    short x, y;
    short first, second, first_source, second_source;
    short trigger, file;
    u32 *asset_slot;
    short field14, field16;
} FortressEncounter;

extern FortressEncounter field_802F15B8[3];

extern short field_802F15AC[6];

#endif
