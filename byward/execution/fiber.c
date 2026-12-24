/* Windows fibers or POSIX contexts. The POSIX stacks are mapped with a guard
 * page, so an overflow stops at once instead of corrupting another stack. */
#if !defined(_WIN32)
#define _GNU_SOURCE 1
#define _DARWIN_C_SOURCE 1
#define _XOPEN_SOURCE 700
#endif
#include <byward/fiber.h>
#include <stdint.h>
#include <stdlib.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

struct Fiber {
    void *handle;
    void (*entry)(void *);
    void *argument;
    bool host, converted;
};

bool fiber_available(void)
{
    return true;
}

static void CALLBACK run(void *opaque)
{
    Fiber *f = opaque;
    f->entry(f->argument);
    abort();
}

Fiber *fiber_host(void)
{
    Fiber *f = calloc(1, sizeof(*f));
    if (f) f->host = true;
    return f;
}

Fiber *fiber_open(size_t size, void (*entry)(void *), void *argument)
{
    Fiber *f = calloc(1, sizeof(*f));
    if (!f) return NULL;
    f->entry = entry;
    f->argument = argument;
    f->handle = CreateFiberEx(0, size, 0, run, f);
    if (!f->handle) {
        free(f);
        return NULL;
    }
    return f;
}

void fiber_switch(Fiber *from, Fiber *to)
{
    /* The host can enter from a different thread each time, or from a thread
     * that its owner has already made a fiber. */
    if (from->host) {
        from->converted = !IsThreadAFiber();
        from->handle = from->converted ? ConvertThreadToFiber(NULL) : GetCurrentFiber();
        if (!from->handle) abort();
    }
    SwitchToFiber(to->handle);
    if (from->host && from->converted) ConvertFiberToThread();
}

void fiber_close(Fiber *f)
{
    if (!f) return;
    if (!f->host) DeleteFiber(f->handle);
    free(f);
}

#elif defined(__EMSCRIPTEN__)
/* The browser has no stack switch without extra link options. */
struct Fiber {
    int unused;
};
bool fiber_available(void)
{
    return false;
}
Fiber *fiber_host(void)
{
    return NULL;
}
Fiber *fiber_open(size_t size, void (*entry)(void *), void *argument)
{
    (void)size;
    (void)entry;
    (void)argument;
    return NULL;
}
void fiber_switch(Fiber *from, Fiber *to)
{
    (void)from;
    (void)to;
    abort();
}
void fiber_close(Fiber *f)
{
    (void)f;
}

#else
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>
#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif

struct Fiber {
    ucontext_t context;
    void *map;
    size_t length;
    void (*entry)(void *);
    void *argument;
};

bool fiber_available(void)
{
    return true;
}

/* makecontext passes ints. Two halves carry the pointer on every ABI. */
static void run(unsigned high, unsigned low)
{
    Fiber *f = (Fiber *)(uintptr_t)(((uint64_t)high << 32) | low);
    f->entry(f->argument);
    abort();
}

Fiber *fiber_host(void)
{
    return calloc(1, sizeof(Fiber));
}

/* Apart, because getcontext counts as returning twice. */
static bool prepare(ucontext_t *context, void *stack, size_t size, Fiber *f)
{
    uint64_t bits = (uint64_t)(uintptr_t)f;
    if (getcontext(context)) return false;
    context->uc_stack.ss_sp = stack;
    context->uc_stack.ss_size = size;
    context->uc_link = NULL;
    makecontext(context, (void (*)(void))run, 2, (unsigned)(bits >> 32), (unsigned)bits);
    return true;
}

Fiber *fiber_open(size_t size, void (*entry)(void *), void *argument)
{
    size_t page = (size_t)sysconf(_SC_PAGESIZE);
    Fiber *f = calloc(1, sizeof(*f));
    if (!f) return NULL;
    f->entry = entry;
    f->argument = argument;
    f->length = (size + page - 1) / page * page + page;
    f->map = mmap(NULL, f->length, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (f->map == MAP_FAILED || mprotect(f->map, page, PROT_NONE) ||
        !prepare(&f->context, (char *)f->map + page, f->length - page, f)) {
        if (f->map != MAP_FAILED) munmap(f->map, f->length);
        free(f);
        return NULL;
    }
    return f;
}

void fiber_switch(Fiber *from, Fiber *to)
{
    if (swapcontext(&from->context, &to->context)) abort();
}

void fiber_close(Fiber *f)
{
    if (!f) return;
    if (f->map) munmap(f->map, f->length);
    free(f);
}
#endif
