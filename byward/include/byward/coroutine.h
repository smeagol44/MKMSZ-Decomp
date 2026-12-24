#ifndef BYWARD_COROUTINE_H
#define BYWARD_COROUTINE_H
#include <stdbool.h>
#include <stddef.h>

/* A function on a stack of its own that hands control back and forth with
 * whoever resumes it, on the same thread. For host code. Guest threads have
 * byward/context.h. */
typedef struct Coroutine Coroutine;

/* Suspended before its first statement. NULL: no memory, or no stack switch
 * on this host. */
Coroutine *coroutine_open(size_t stack, void (*entry)(void *), void *argument);
/* Run until it yields or returns. False once it has returned. */
bool coroutine_resume(Coroutine *c);
/* Only from inside. */
void coroutine_yield(Coroutine *c);
/* Resumes it one last time so that it can finish. The owner has to have told
 * it to return, and then it must not yield again. */
void coroutine_close(Coroutine *c);
#endif
