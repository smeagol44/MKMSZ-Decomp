#ifndef MKMSZ_SI_ACCESS_H
#define MKMSZ_SI_ACCESS_H

#include "message_queue.h"

extern Queue field_802ECE00;
extern void *field_800BF270[1];
extern int field_800A9330;
extern int osSendMesg(void *, int, int);
extern int osRecvMesg(void *, void *, int);

#endif
