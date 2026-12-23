#ifndef MKMSZ_SI_ACCESS_H
#define MKMSZ_SI_ACCESS_H

#include "message_queue.h"

extern Queue __osSiAccessQueue;
extern void *field_800BF270[1];
extern int __osSiAccessQueueEnabled;
extern int osSendMesg(void *, void *, int);
extern int osRecvMesg(void *, void *, int);

/* __osSiCreateAccessQueue as the compiler repeated it inside
 * __osSiGetAccess. Inlining explains why each call there loads the
 * queue address again. */
static __inline__ void si_create_access_queue(void)
{
    __osSiAccessQueueEnabled = 1;
    osCreateMesgQueue(&__osSiAccessQueue, field_800BF270, 1);
    osSendMesg(&__osSiAccessQueue, 0, 0);
}

#endif
