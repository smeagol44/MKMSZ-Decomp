#include <byward/coroutine.h>
#include <byward/fiber.h>
#include <stdlib.h>

struct Coroutine {
    Fiber *host, *own;
    void (*entry)(void *);
    void *argument;
    bool done;
};

static void run(void *opaque)
{
    Coroutine *c = opaque;
    c->entry(c->argument);
    c->done = true;
    for (;;) fiber_switch(c->own, c->host);
}

Coroutine *coroutine_open(size_t stack, void (*entry)(void *), void *argument)
{
    if (!fiber_available()) return NULL;
    Coroutine *c = calloc(1, sizeof(*c));
    if (!c) return NULL;
    c->entry = entry;
    c->argument = argument;
    c->host = fiber_host();
    c->own = c->host ? fiber_open(stack, run, c) : NULL;
    if (!c->own) {
        fiber_close(c->host);
        free(c);
        return NULL;
    }
    return c;
}

bool coroutine_resume(Coroutine *c)
{
    if (!c->done) fiber_switch(c->host, c->own);
    return !c->done;
}

void coroutine_yield(Coroutine *c)
{
    fiber_switch(c->own, c->host);
}

void coroutine_close(Coroutine *c)
{
    if (!c) return;
    if (coroutine_resume(c)) abort();
    fiber_close(c->own);
    fiber_close(c->host);
    free(c);
}
