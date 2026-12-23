#ifndef MKMSZ_SI_ACCESS_H
#define MKMSZ_SI_ACCESS_H

#include "message_queue.h"

extern Queue field_802ECE00;
extern void *field_800BF270[1];
extern int field_800A9330;
extern int osSendMesg(void *, void *, int);
extern int osRecvMesg(void *, void *, int);

/* si_init_access_queue as the compiler repeated it inside
 * si_acquire_access. Inlining explains why each call there loads the
 * queue address again. */
static __inline__ void si_create_access_queue(void)
{
    field_800A9330 = 1;
    message_queue_init(&field_802ECE00, field_800BF270, 1);
    osSendMesg(&field_802ECE00, 0, 0);
}

#endif
