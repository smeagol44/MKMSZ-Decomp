#include "pi_transfer.h"
#include "message_queue.h"
typedef struct IoMesg IoMesg;
extern Queue field_802C1B68;
extern IoMesg D_802C1930;
extern int D_802E7D98;
extern void func_8008EBF0(void *, unsigned int);
extern void func_8008EC70(void);
extern void func_8008E980(void *, unsigned int);
extern void func_8008EA30(void *, unsigned int);
extern int func_8008E0E0(IoMesg *, int, int, unsigned int, void *, unsigned int, Queue *);

void pi_start_transfer(PiTransfer *transfer)
{
    D_8009A590 = transfer;
    if (transfer) {
        if (transfer->flags & PI_TO_DEVICE) {
            if (transfer->flags & PI_CACHE_OP) func_8008EBF0(transfer->dram, transfer->bytes);
        } else {
            if (transfer->flags & PI_CACHE_OP) {
                func_8008EC70();
                func_8008E980(transfer->dram, transfer->bytes);
            }
            if (transfer->flags & PI_EXTRA_READ_OP) func_8008EA30(transfer->dram, transfer->bytes);
        }
        /* The inhibit word gates submission only, after cache operations. */
        if (!D_802E7D98)
            func_8008E0E0(&D_802C1930, 0, transfer->flags & PI_TO_DEVICE, transfer->device, transfer->dram, transfer->bytes,
                          &field_802C1B68);
    }
}
