#include "pi_transfer.h"
#include "message_queue.h"
extern Queue field_802C1B68;
extern void *D_802909C4;
extern int func_8008F1A0(Queue *, void *, int);

void pi_completion_thread(void *unused)
{
    for (;;) {
        func_8008F1A0(&field_802C1B68, &D_802909C4, 1);
        D_8009A590->flags |= PI_COMPLETE;
        /* Drain the priority list before taking any ordinary work. */
        if (D_800B7564.first)
            pi_start_transfer((PiTransfer *)deque_pop_front(&D_800B7564));
        else if (D_800B755C.first)
            pi_start_transfer((PiTransfer *)deque_pop_front(&D_800B755C));
        else
            D_8009A590 = 0;
    }
}
