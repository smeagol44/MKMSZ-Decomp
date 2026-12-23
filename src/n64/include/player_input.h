#ifndef MKMSZ_PLAYER_INPUT_H
#define MKMSZ_PLAYER_INPUT_H

#include "actors.h"

/* Stock o32 call views recovered at the player dispatch and its callees.
 * See docs/campaigns/omega/12/omega12-dispatch.md for the argument and result evidence. */
extern short strike_query_index(u16 index);
extern int combo_wait_for_press(u16 count, int index);
extern int input_history_peek_previous(void);
extern int input_test_run(Actor *unused);

#endif
