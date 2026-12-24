#ifndef BYWARD_CONTEXT_H
#define BYWARD_CONTEXT_H
#include <byward/machine.h>

/* Guest threads on host stacks. A game normally needs only context_install,
 * which takes over the four routines of its MachineMap. Registers come from
 * and go to s->cpu, as they would in the original. */

/* BYWARD_THREADS=off interprets the original switches instead, which keeps
 * every function that can wait interpreted too. */
void context_install(Machine *s);
bool context_service(Machine *s, Word pc);
bool context_available(void);

void context_save(Machine *s, Word record);
void context_switch(Machine *s, Word to, Word from);
void context_resume(Machine *s, Word record);  /* never returns */
void context_restart(Machine *s, Word record); /* never returns */

/* A guest call that spans steps. context_run starts it on a stack of its own
 * and context_continue takes it further. Both return where it paused. */
Word context_run(Machine *s, Word entry);
Word context_continue(Machine *s);
void context_pause(Machine *s, Word at);

/* End the current step from any stack: longjmp(s->trap, reason ? 2 : 1) on
 * the host's stack, with s->leave set to the reason. */
void context_leave(Machine *s, Word reason);

typedef struct {
    unsigned stacks;
    unsigned long long switches, started, restarted, replaced;
} ContextStats;
ContextStats context_stats(const Machine *s);
void context_release(Machine *s);
#endif
