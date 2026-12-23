/* Guest threads on host stacks.
 *
 * The original switches threads by saving O32 callee state in a 12-word guest
 * record and loading another. Native C cannot be resumed from such a record,
 * so each guest thread also owns a host stack. The record stays the only
 * authority on what runs next: a switch writes the same words as the original
 * and resumes a host stack only if the target record is still exactly what
 * that stack left there. A record that the guest has rewritten (a new thread,
 * a restart, a reused slot) starts again at its own entry on a clean stack.
 *
 * This works for any mix of native and interpreted frames, at any depth. It
 * knows the record layout and nothing about who schedules what. */
#include "context.h"
#include "fiber.h"
#include <stdlib.h>

enum { RECORD_WORDS = 12, THREADS = 128, STACK_SIZE = 256 << 10 };

typedef struct {
    Stage *stage;
    Fiber *fiber;
    Word record, image[RECORD_WORDS]; /* where and what it saved, or record 0 */
    Word start, end;
    bool process; /* started from a guest record, not by the host */
    bool fresh; /* reused: drop the frames of its last run */
    jmp_buf base;
} Thread;

struct Contexts {
    Thread host, thread[THREADS];
    Thread *current, *main; /* main: the suspended call of context_run */
    Word paused;
    unsigned spare[THREADS], spares, opened;
    bool leaving;
    Word leave;
    ContextStats stats;
};

static const unsigned char saved_register[RECORD_WORDS] = {31, 29, 30, 28, 16, 17, 18, 19, 20, 21, 22, 23};

static void store(Stage *s, Word record)
{
    for (unsigned i = 0; i < RECORD_WORDS; i++)
        put32(s, record + 4 * i, s->cpu.r[saved_register[i]]);
}

static void load(Stage *s, Word record)
{
    for (unsigned i = 0; i < RECORD_WORDS; i++)
        s->cpu.r[saved_register[i]] = word_at(s, record + 4 * i);
    /* The original brackets the load with interrupt calls that return zero
     * and leaves the record address in a0. */
    s->cpu.r[2] = 0;
    s->cpu.r[4] = record;
}

static Contexts *contexts(Stage *s)
{
    Contexts *c = s->contexts;
    if (c) return c;
    c = calloc(1, sizeof(*c));
    if (!c || !(c->host.fiber = fiber_host())) fail(s, "context allocation", 0);
    c->host.stage = s;
    c->current = &c->host;
    s->contexts = c;
    return c;
}

/* Errors and exits end the step on the host's own stack. The abandoned
 * stacks keep their frames until the stage closes. */
static void arrive(Stage *s, Contexts *c)
{
    if (c->current != &c->host || !c->leaving) return;
    c->leaving = false;
    if (c->leave) {
        s->leave = c->leave;
        longjmp(s->trap, 2);
    }
    longjmp(s->trap, 1);
}

static void enter(Stage *s, Contexts *c, Thread *to)
{
    Thread *from = c->current;
    c->current = to;
    s->process = to->process;
    s->process_end = to->end;
    ++c->stats.switches;
    fiber_switch(from->fiber, to->fiber);
    if (from->fresh) {
        from->fresh = false;
        longjmp(from->base, 1);
    }
    arrive(s, c);
}

void context_leave(Stage *s, Word reason)
{
    Contexts *c = s->contexts;
    if (!c || c->current == &c->host) {
        s->leave = reason;
        longjmp(s->trap, reason ? 2 : 1);
    }
    c->leaving = true;
    c->leave = reason;
    c->current->record = 0;
    enter(s, c, &c->host);
    abort();
}

static void run(void *opaque)
{
    Thread *t = opaque;
    Stage *s = t->stage;
    for (;;) {
        /* Restarts land here with the frames of the last run discarded. */
        (void)setjmp(t->base);
        Word at = execute(s, t->start);
        if (at == RETURN_PC) fail(s, "thread returned", t->start);
        context_leave(s, at);
    }
}

static void discard(Contexts *c, Thread *t)
{
    t->record = 0;
    c->spare[c->spares++] = (unsigned)(t - c->thread);
}

static Thread *begin(Stage *s, Contexts *c, Word start)
{
    Thread *t;
    if (c->spares) {
        t = &c->thread[c->spare[--c->spares]];
        t->fresh = true;
    } else {
        if (c->opened == THREADS) fail(s, "guest threads", start);
        t = &c->thread[c->opened];
        t->stage = s;
        t->fiber = fiber_open(STACK_SIZE, run, t);
        if (!t->fiber) fail(s, "host stack", start);
        ++c->opened;
    }
    t->start = start;
    ++c->stats.started;
    return t;
}

Word context_run(Stage *s, Word entry)
{
    Contexts *c = contexts(s);
    if (c->current != &c->host || c->main) fail(s, "nested main thread", entry);
    Thread *t = begin(s, c, entry);
    t->process = false;
    enter(s, c, t);
    return c->paused;
}

Word context_continue(Stage *s)
{
    Contexts *c = contexts(s);
    Thread *t = c->main;
    if (c->current != &c->host || !t) fail(s, "no main thread", 0);
    c->main = NULL;
    enter(s, c, t);
    return c->paused;
}

void context_pause(Stage *s, Word at)
{
    Contexts *c = contexts(s);
    if (c->current == &c->host || c->main) fail(s, "pause outside the main thread", at);
    c->main = c->current;
    c->paused = at;
    enter(s, c, &c->host);
}

/* The thread that a record describes: suspended there and untouched since,
 * or a fresh one at the record's entry. */
static Thread *target(Stage *s, Contexts *c, Word record)
{
    Thread *t = NULL;
    if (c->host.record == record) t = &c->host;
    for (unsigned i = 0; !t && i < c->opened; i++)
        if (c->thread[i].record == record) t = &c->thread[i];
    if (t) {
        bool same = true;
        for (unsigned i = 0; same && i < RECORD_WORDS; i++)
            same = t->image[i] == word_at(s, record + 4 * i);
        if (same) {
            t->record = 0;
            return t;
        }
        /* The host's frames belong to the caller of the stage. */
        if (t == &c->host) fail(s, "rewritten host context", record);
        discard(c, t);
        ++c->stats.replaced;
    }
    t = begin(s, c, word_at(s, record));
    t->process = true;
    t->end = record + PROCESS_STACK;
    return t;
}

void context_save(Stage *s, Word record)
{
    if (s->lift.shadow) lift_saved(s, record);
    store(s, record);
}

void context_switch(Stage *s, Word to, Word from)
{
    Contexts *c = contexts(s);
    Thread *self = c->current;
    store(s, from);
    /* Two suspended stacks cannot share one record. The older is dead. */
    for (unsigned i = 0; i < c->opened; i++)
        if (c->thread[i].record == from) discard(c, &c->thread[i]);
    self->record = from;
    for (unsigned i = 0; i < RECORD_WORDS; i++)
        self->image[i] = s->cpu.r[saved_register[i]];
    Thread *next = target(s, c, to);
    load(s, to);
    if (next != self) enter(s, c, next); /* a switch to itself just returns */
}

void context_resume(Stage *s, Word record)
{
    Contexts *c = contexts(s);
    Thread *self = c->current;
    if (self == &c->host) fail(s, "host context exit", record);
    Thread *next = target(s, c, record);
    load(s, record);
    /* Only later switches can reuse this stack, never the one below. */
    discard(c, self);
    enter(s, c, next);
    abort();
}

void context_restart(Stage *s, Word record)
{
    Contexts *c = contexts(s);
    if (c->current == &c->host) fail(s, "host context restart", record);
    Word *r = s->cpu.r;
    r[28] = word_at(s, record + 12);
    r[30] = r[29] = word_at(s, record + 4);
    r[31] = word_at(s, record);
    /* Unlike the other loads, this one takes no saved registers from the
     * record, and the original leaves its address in s0. */
    r[16] = record;
    r[2] = 0;
    r[4] = record;
    c->current->start = r[31];
    ++c->stats.restarted;
    longjmp(c->current->base, 1);
}

bool context_available(void)
{
    return fiber_available();
}

ContextStats context_stats(const Stage *s)
{
    ContextStats v = {0};
    if (s->contexts) {
        v = s->contexts->stats;
        v.stacks = s->contexts->opened;
    }
    return v;
}

void context_release(Stage *s)
{
    Contexts *c = s->contexts;
    if (!c) return;
    for (unsigned i = 0; i < c->opened; i++)
        fiber_close(c->thread[i].fiber);
    fiber_close(c->host.fiber);
    free(c);
    s->contexts = NULL;
}
