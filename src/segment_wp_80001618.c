#include "pi_transfer.h"
extern int func_8008E920(void);
extern int func_8008EB50(int);
PiTransfer *pi_submit_transfer(PiTransfer *transfer)
{
    Deque *list;
    int mask;

    list = &D_800B755C;
    if (transfer->flags & PI_PRIORITY_QUEUE) {
        list = &D_800B7564;
    }
    transfer->flags &= ~PI_COMPLETE;
    mask = func_8008E920();
    func_8008EB50(1);
    /* Idle requests bypass both queues. */
    if (D_8009A590) {
        if (transfer->flags & PI_QUEUE_FRONT) {
            deque_push_front(list, (Link *)transfer);
        } else {
            deque_push_back(list, (Link *)transfer);
        }
        func_8008EB50(mask);
        return transfer;
    }
    func_8008EB50(mask);
    pi_start_transfer(transfer);
    return transfer;
}
