/* Exclusive host stacks for cooperative guest threads. One stack runs at a
 * time, on the thread that switches to it. No scheduling policy and no
 * knowledge of any game. */
#ifndef BYWARD_FIBER_H
#define BYWARD_FIBER_H
#include <stdbool.h>
#include <stddef.h>

typedef struct Fiber Fiber;

/* False where the host has no usable stack switch (see fiber.c). */
bool fiber_available(void);

/* The calling thread's own stack. Close it only after every fiber that can
 * switch back to it. */
Fiber *fiber_host(void);

/* A suspended stack of at least `size` bytes. `entry` must never return. */
Fiber *fiber_open(size_t size, void (*entry)(void *), void *argument);

/* Suspend `from`, which must be running, and continue `to`. Returns when
 * some fiber switches back to `from`. */
void fiber_switch(Fiber *from, Fiber *to);

/* Never the running fiber. Discards the frames on it without unwinding. */
void fiber_close(Fiber *f);
#endif
