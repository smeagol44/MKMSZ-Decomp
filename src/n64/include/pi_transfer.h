#ifndef MKMSZ_PI_TRANSFER_H
#define MKMSZ_PI_TRANSFER_H

typedef struct Link {
    struct Link *prev, *next;
} Link;
typedef struct { Link *first, *last; } Deque;

Link *deque_push_front(Deque *, Link *);
Link *deque_push_back(Deque *, Link *);
Link *deque_pop_front(Deque *);

enum {
    PI_TO_DEVICE = 1,
    PI_CACHE_OP = 2,
    PI_EXTRA_READ_OP = 4,
    PI_PRIORITY_QUEUE = 8,
    PI_QUEUE_FRONT = 0x10,
    PI_COMPLETE = 0x8000,
    PI_CHUNK_BYTES = 0x6000
};

/* The list links are the prefix. Only the producer stepping through
 * D_802E6E60 reveals the trailing word and full 0x1C stride. */
typedef struct {
    Link link;
    unsigned int device;
    void *dram;
    int bytes;
    volatile unsigned int flags;
    int unknown18;
} PiTransfer;

typedef char check_pi_transfer[sizeof(void *) != 4 || sizeof(PiTransfer) == 0x1C ? 1 : -1];

extern PiTransfer *pi_active_transfer;
extern Deque D_800B755C, D_800B7564;
void pi_transfer_wait(unsigned int device, void *dram, int bytes, int flags);
PiTransfer *pi_submit_transfer(PiTransfer *transfer);
void pi_start_transfer(PiTransfer *transfer);
#endif
