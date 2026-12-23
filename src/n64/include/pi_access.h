#ifndef MKMSZ_PI_ACCESS_H
#define MKMSZ_PI_ACCESS_H

#include "message_queue.h"

/* One message in this queue is the right to use the parallel interface. */
extern Queue field_801AE6F8;
extern void *field_800BF260[1];
extern int field_800A8FB0;
extern int osSendMesg(void *, void *, int);
extern int osRecvMesg(void *, void *, int);

/* pi_init_access_queue as the compiler repeated it inside
 * pi_acquire_access. Inlining explains why each call there loads the
 * queue address again. */
static __inline__ void pi_create_access_queue(void)
{
    field_800A8FB0 = 1;
    message_queue_init(&field_801AE6F8, field_800BF260, 1);
    osSendMesg(&field_801AE6F8, 0, 0);
}

#endif
