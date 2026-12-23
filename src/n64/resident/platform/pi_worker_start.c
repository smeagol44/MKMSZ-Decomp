#include "action_calls.h"
#include "motion_status.h"
#include "thread_setup.h"
#include "message_queue.h"

extern int game_main(void);
extern int field_800C1140;
extern void *field_80111EB0;
extern Thread field_802C0DA8;
extern Queue field_802C1B68;
extern void pi_completion_thread(void *);

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void start_pi_worker_and_init(void *unused)
{
    osCreateMesgQueue(&field_802C1B68, &field_80111EB0, 1);
    osCreateThread(&field_802C0DA8, 3, &pi_completion_thread, 0, &field_800C1140, 0x32);
    osStartThread(&field_802C0DA8);
    game_main();
}
