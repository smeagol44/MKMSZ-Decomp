#ifndef MKMSZ_ACTOR_SLOTS_H
#define MKMSZ_ACTOR_SLOTS_H
#include "actors.h"

/* Stage start clears the first halfword. Reaction code adjusts +4. */
typedef struct {
    short value;
    byte pad2[2];
    u16 count;
    byte pad6[2];
} SlotView;

extern SlotView field_801AE720[];
typedef char check_slot[sizeof(SlotView) == 8 ? 1 : -1];
#endif
