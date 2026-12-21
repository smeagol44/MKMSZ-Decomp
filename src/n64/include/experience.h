#ifndef MKMSZ_EXPERIENCE_H
#define MKMSZ_EXPERIENCE_H

#include "actors.h"

/* Amount in a1 is consumed as an unsigned halfword. Award scaling reads
 * the actor type. The minimum of one applies only to the global total. */
extern void award_scaled_experience(Controller *, u16);

#endif
