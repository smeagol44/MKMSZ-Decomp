#ifndef MKMSZ_ACTOR_SLOTS_H
#define MKMSZ_ACTOR_SLOTS_H
#include "actors.h"

/* Stage start clears the first halfword. Reaction code adjusts +4.
 * 80071500 compares the count to +2 as signed and counts +6 down. */
typedef struct {
    short value;
    short limit;
    u16 count;
    short delay;
} SlotView;

extern SlotView field_801AE720[];
typedef char check_slot[sizeof(SlotView) == 8 ? 1 : -1];
#endif
