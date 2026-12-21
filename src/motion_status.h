#ifndef MKMSZ_MOTION_STATUS_H
#define MKMSZ_MOTION_STATUS_H

/* Observed o32 call view. Callers supply an address in a0. It can be
 * an actor or a forwarded caller value. Only the current process's
 * signed +6B2 halfword decides the result. Both codes are nonzero. */
enum {
    MOTION_STATUS_CLEAR = 0x4000,
    MOTION_STATUS_ACTIVE = 0x8000
};
int controller_motion_status(void *unused);

#endif
