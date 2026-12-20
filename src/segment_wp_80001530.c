#include "pi_transfer.h"
typedef struct {
    unsigned int device;
    unsigned char *dram;
    int bytes, flags;
} PiRequest;

extern PiRequest D_800B7548;
extern PiTransfer D_802E6E60[];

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
