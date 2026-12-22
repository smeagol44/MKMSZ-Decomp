#include "process.h"
#include <string.h>

Controller controller_sentinel, *g_current_controller;
u16 controller_count;
static Controller controller_pool[65], *free_controllers;
static int field_802E7204[1];
static short scheduler_mode;
static u16 scheduler_extra, counter_80111EA2;
static u32 saved_entry_count;
static Process saved_entries[16];
static Switch dispatch_to;

/* This capacity belongs to the host practice mode. */
static Actor actor_pool[8], *free_actors;
static const struct { u32 address; const char *name; } pool_symbols[] = {
#include "process_symbols.inc"
};
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
static unsigned pool_calls[COUNT(pool_symbols)];
#include "process.inc"

void process_init(Switch transfer)
{
    dispatch_to = transfer;
    memset(pool_calls, 0, sizeof(pool_calls));
    memset(controller_pool, 0, sizeof(controller_pool));
    controller_sentinel = (Controller){0};
    scheduler_extra = counter_80111EA2 = 0;
    controller_pool_init();
    free_actors = NULL;
    for (int i = (int)COUNT(actor_pool)-1; i >= 0; --i) {
        actor_pool[i].next = free_actors;
        free_actors = &actor_pool[i];
    }
}

void process_report(Visit report, void *context)
{
    for (unsigned i = 0; i < COUNT(pool_symbols); ++i)
        if (pool_calls[i]) report(context, pool_symbols[i].address, pool_symbols[i].name, pool_calls[i]);
}
