#include "scheduler.h"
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
#include "palette_types.inc"
static PaletteHandle handles[PALETTE_DYNAMIC_END];
static PaletteCacheEntry cache[PALETTE_SELECTOR_COUNT];
static short palette_sizes[PALETTE_SELECTOR_COUNT];
static u32 palette_buffer[PALETTE_DYNAMIC_END], resource_floor;
static int palette_mode = 1;
static byte handle_error[1], palette_error[1];
static int debug_print_stub(byte *message) { (void)message; return -1; }

/* The two authenticated banks use 64 colors. Preserve the recovered allocation
 * offsets as numbers. Upload already converted pixels into per-selector
 * host storage, never decode an address as a host pointer. */
enum { UPLOAD_PALETTE = 2 };
static u32 colors[PALETTE_SELECTOR_COUNT][64];
static void queue_image_upload(int type, byte *source, int selector, int count, int offset)
{
    (void)type; (void)count; (void)offset;
    memcpy(colors[selector], source, sizeof(colors[selector]));
}
static void drain_image_uploads(int count) { (void)count; }
#include "process.inc"

int retain_palette(FighterMedia *bank)
{
    int id = palette_acquire((byte *)bank->palette, 64, 0);
    if (id < 0) return -1;
    int selector = id - PALETTE_BIAS;
    bank->bound_colors = colors[selector];
    return selector;
}

void release_palette(int selector) { palette_release((short)(selector + PALETTE_BIAS)); }
short palette_active(unsigned selector) { return handles[selector + PALETTE_BIAS].active; }

unsigned palette_refs(void)
{
    unsigned refs = 0;
    for (int i = 0; i < PALETTE_SELECTOR_COUNT; ++i) refs += cache[i].refs;
    return refs;
}

void process_init(Switch transfer)
{
    dispatch_to = transfer;
    memset(pool_calls, 0, sizeof(pool_calls));
    memset(controller_pool, 0, sizeof(controller_pool));
    controller_sentinel = (Controller){0};
    scheduler_extra = counter_80111EA2 = 0;
    controller_pool_init();
    resource_floor = 1;
    memset(palette_sizes, 0, sizeof(palette_sizes));
    memset(palette_buffer, 0, sizeof(palette_buffer));
    for (int i = PALETTE_DYNAMIC_FIRST; i < PALETTE_DYNAMIC_END; ++i)
        handles[i].active = PALETTE_FREE;
    palette_cache_reset();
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
