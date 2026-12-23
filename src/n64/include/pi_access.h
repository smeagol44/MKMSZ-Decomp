#ifndef MKMSZ_PI_ACCESS_H
#define MKMSZ_PI_ACCESS_H

#include "message_queue.h"

/* One message in this queue is the right to use the parallel interface. */
extern Queue __osPiAccessQueue;
extern void *field_800BF260[1];
extern int __osPiAccessQueueEnabled;
extern int osSendMesg(void *, void *, int);
extern int osRecvMesg(void *, void *, int);

/* __osPiCreateAccessQueue as the compiler repeated it inside
 * __osPiGetAccess. Inlining explains why each call there loads the
 * queue address again. */
static __inline__ void pi_create_access_queue(void)
{
    __osPiAccessQueueEnabled = 1;
    osCreateMesgQueue(&__osPiAccessQueue, field_800BF260, 1);
    osSendMesg(&__osPiAccessQueue, 0, 0);
}

#endif
