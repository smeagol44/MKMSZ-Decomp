#ifndef AURORA_PROCESS_H
#define AURORA_PROCESS_H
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
#endif
