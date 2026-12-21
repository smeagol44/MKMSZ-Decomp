#ifndef MKMSZ_PLAYER_INPUT_H
#define MKMSZ_PLAYER_INPUT_H

#include "actors.h"

/* Stock o32 call views recovered at the player dispatch and its callees.
 * See docs/campaigns/omega/12/omega12-dispatch.md for the argument and result evidence. */
extern short func_8002B0F8(u16 index);
extern int func_8002B948(u16 count, int index);
extern int func_8002B9D4(void);
extern int func_8002EAFC(Actor *unused);

#endif
