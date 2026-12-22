#ifndef AURORA_SCHEDULER_H
#define AURORA_SCHEDULER_H
#include "host.h"
#include "engine.h"

/* One active engine at a time. The switch function must hand off exclusively
 * to the selected process or return control to its dispatcher. */
typedef void (*Switch)(Controller *process, bool yielding);
extern Controller controller_sentinel, *g_current_controller;
extern u16 controller_count;
void process_init(Switch transfer);
void process_report(Visit report, void *context);
Controller *controller_clone_alloc(int type, Process entry);
void controller_remove(Controller *target);
void controller_dispatch(void);
void process_install(Controller *c, Process entry);
void process_wait(int ticks);
Actor *actor_alloc(void);
void actor_list_insert(Actor *actor, Actor **head);
void actor_list_remove(Actor *actor, Actor **head);
int retain_palette(FighterMedia *bank);
void release_palette(int selector);
unsigned palette_refs(void);
short palette_active(unsigned selector);

/* Private in-process observation for differential tests. Controllers are
 * borrowed during the callback and must never be retained. */
typedef void (*StrikeProbe)(unsigned tick, int attack, const Controller *source,
                            const Controller *target, u16 before, u16 result);
const char *observe_encounter(FighterMedia *, const StackOps *, Exchange, Visit, void *, StrikeProbe);
#endif
