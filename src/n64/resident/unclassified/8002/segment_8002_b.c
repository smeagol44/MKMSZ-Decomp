/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "restart.h"
extern void func_8007CB84(Process *, ...);
extern void pickup_action(void);
extern u32 saved_entry_count;

void player_catch_floor_end_process(void)
{

    g_current_controller->request = 1;
    RESUME(pickup_action);
}
