#ifndef MKMSZ_MESSAGE_QUEUE_H
#define MKMSZ_MESSAGE_QUEUE_H

/* O32 layout. The two waiter links are reset to the same thread sentinel. */
typedef struct Queue {
    struct Thread *readers, *writers;
    int valid, first, capacity;
    void **messages;
} Queue;

typedef char check_message_queue_size[sizeof(void *) != 4 || sizeof(Queue) == 0x18 ? 1 : -1];

extern void message_queue_init(Queue *, void **, int);
#endif
