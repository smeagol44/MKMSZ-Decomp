#include "engine.h"
#include <SDL3/SDL.h>

/* Only one thread advances the game at a time. SDL supplies portable,
 * independently unwindable C stacks and semaphore memory barriers. */
typedef struct {
    void (*entry)(void *);
    void *argument;
    SDL_Thread *thread;
    SDL_Semaphore *wake, *returned;
} Stack;

static int SDLCALL run(void *opaque)
{
    Stack *s = opaque;
    SDL_WaitSemaphore(s->wake);
    s->entry(s->argument);
    SDL_SignalSemaphore(s->returned);
    return 0;
}

static void destroy(void *opaque)
{
    Stack *s = opaque;
    if (s->thread) {
        SDL_SignalSemaphore(s->wake);
        SDL_WaitThread(s->thread, NULL);
    }
    SDL_DestroySemaphore(s->wake);
    SDL_DestroySemaphore(s->returned);
    SDL_free(s);
}

static void *start(void (*entry)(void *), void *argument)
{
    Stack *s = SDL_calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->entry = entry;
    s->argument = argument;
    s->wake = SDL_CreateSemaphore(0);
    s->returned = SDL_CreateSemaphore(0);
    if (s->wake && s->returned) s->thread = SDL_CreateThread(run, "fighter", s);
    if (!s->thread) {
        destroy(s);
        return NULL;
    }
    return s;
}

static void resume_stack(void *opaque)
{
    Stack *s = opaque;
    SDL_SignalSemaphore(s->wake);
    SDL_WaitSemaphore(s->returned);
}

static void yield_stack(void *opaque)
{
    Stack *s = opaque;
    SDL_SignalSemaphore(s->returned);
    SDL_WaitSemaphore(s->wake);
}

const StackOps sdl_stacks = {start, resume_stack, yield_stack, destroy};
