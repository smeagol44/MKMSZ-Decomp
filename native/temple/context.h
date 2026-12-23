#ifndef AURORA_CONTEXT_H
#define AURORA_CONTEXT_H
#include "machine.h"

/* The original context assembly, as offsets in RAM. */
enum { CONTEXT_SAVE = 0x7ca64, CONTEXT_RESUME = 0x7ca9c, CONTEXT_SWITCH = 0x7caf8, CONTEXT_RESTART = 0x7cb84 };

/* Its host counterparts.
 * Registers come from and go to s->cpu, as they would in the original. */
bool context_available(void);
void context_save(Stage *s, Word record);
void context_switch(Stage *s, Word to, Word from);
void context_resume(Stage *s, Word record);  /* never returns */
void context_restart(Stage *s, Word record); /* never returns */

/* A guest call that spans steps. context_run starts it on a stack of its own
 * and context_continue takes it further. Both return where it paused. */
Word context_run(Stage *s, Word entry);
Word context_continue(Stage *s);
void context_pause(Stage *s, Word at);

/* End the current step from any stack: longjmp(s->trap, reason ? 2 : 1) on
 * the host's stack, with s->leave set to the reason. */
void context_leave(Stage *s, Word reason);

typedef struct {
    unsigned stacks;
    unsigned long long switches, started, restarted, replaced;
} ContextStats;
ContextStats context_stats(const Stage *s);
void context_release(Stage *s);
#endif
