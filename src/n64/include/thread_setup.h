#ifndef MKMSZ_THREAD_SETUP_H
#define MKMSZ_THREAD_SETUP_H

/* O32 osCreateThread and osStartThread. Storage remains opaque here. */
typedef struct Thread Thread;
extern void osCreateThread(Thread *, int, void (*entry)(void *), void *, void *stack_top, int);
extern void osStartThread(Thread *);

#endif
