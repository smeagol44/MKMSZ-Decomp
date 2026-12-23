#include "pi_transfer.h"
#include "message_queue.h"

typedef struct {
    unsigned int device;
    unsigned char *dram;
    int bytes, flags;
} PiRequest;
extern PiRequest D_800B7548;
extern PiTransfer D_802E6E60[];
extern int osGetIntMask(void);
extern int osSetIntMask(int);
extern Queue field_802C1B68;
extern void *D_802909C4;
extern int osRecvMesg(Queue *, void *, int);
typedef struct IoMesg IoMesg;
extern IoMesg D_802C1930;
extern int pi_transfers_blocked;
extern void osWritebackDCache(void *, unsigned int);
extern void osWritebackDCacheAll(void);
extern void osInvalDCache(void *, int);
extern void osInvalICache(void *, int);
extern int osPiStartDma(IoMesg *, int, int, unsigned int, void *, unsigned int, Queue *);

/* Shared scratch. Even a zero length submits one transfer. Only the last
 * completion bit is polled, with no timeout or per-chunk wait. */
void pi_transfer_wait(unsigned int device, void *dram, int bytes, int flags)
{
    PiTransfer *transfer = D_802E6E60;
    int chunk;
    D_800B7548.device = device;
    D_800B7548.dram = dram;
    D_800B7548.bytes = bytes;
    D_800B7548.flags = flags;
    for (;;) {
        chunk = D_800B7548.bytes;
        if (chunk > PI_CHUNK_BYTES)
            chunk = PI_CHUNK_BYTES;
        transfer->device = D_800B7548.device;
        transfer->dram = D_800B7548.dram;
        transfer->bytes = chunk;
        transfer->flags = D_800B7548.flags;
        pi_submit_transfer(transfer);
        D_800B7548.bytes -= chunk;
        if (D_800B7548.bytes == 0)
            break;
        transfer++;
        D_800B7548.device += chunk;
        D_800B7548.dram += chunk;
    }
    while (!(transfer->flags & PI_COMPLETE))
        ;
}

PiTransfer *pi_submit_transfer(PiTransfer *transfer)
{
    Deque *list;
    int mask;

    list = &D_800B755C;
    if (transfer->flags & PI_PRIORITY_QUEUE) {
        list = &D_800B7564;
    }
    transfer->flags &= ~PI_COMPLETE;
    mask = osGetIntMask();
    osSetIntMask(1);
    /* Idle requests bypass both queues. */
    if (pi_active_transfer) {
        if (transfer->flags & PI_QUEUE_FRONT) {
            deque_push_front(list, (Link *)transfer);
        } else {
            deque_push_back(list, (Link *)transfer);
        }
        osSetIntMask(mask);
        return transfer;
    }
    osSetIntMask(mask);
    pi_start_transfer(transfer);
    return transfer;
}

void pi_completion_thread(void *unused)
{
    for (;;) {
        osRecvMesg(&field_802C1B68, &D_802909C4, 1);
        pi_active_transfer->flags |= PI_COMPLETE;
        /* Drain the priority list before taking any ordinary work. */
        if (D_800B7564.first)
            pi_start_transfer((PiTransfer *)deque_pop_front(&D_800B7564));
        else if (D_800B755C.first)
            pi_start_transfer((PiTransfer *)deque_pop_front(&D_800B755C));
        else
            pi_active_transfer = 0;
    }
}

void pi_start_transfer(PiTransfer *transfer)
{
    pi_active_transfer = transfer;
    if (transfer) {
        if (transfer->flags & PI_TO_DEVICE) {
            if (transfer->flags & PI_CACHE_OP) osWritebackDCache(transfer->dram, transfer->bytes);
        } else {
            if (transfer->flags & PI_CACHE_OP) {
                osWritebackDCacheAll();
                osInvalDCache(transfer->dram, transfer->bytes);
            }
            if (transfer->flags & PI_EXTRA_READ_OP) osInvalICache(transfer->dram, transfer->bytes);
        }
        /* The inhibit word gates submission only, after cache operations. */
        if (!pi_transfers_blocked)
            osPiStartDma(&D_802C1930, 0, transfer->flags & PI_TO_DEVICE, transfer->device, transfer->dram, transfer->bytes,
                          &field_802C1B68);
    }
}
