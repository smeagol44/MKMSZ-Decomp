/* Create the dimmed Temple actor of pickup selector 6. Handle failures
 * return zero. The selector result is not checked, so its accesses go
 * through a guest record. See docs/campaigns/omega/15/omega15-shared.md. */
#include "action_calls.h"
#include "target_access.h"

extern byte *pickup_resources;
extern int palette_acquire(byte *, short, short), texture_acquire(short, short);
extern void palette_release(short);

#define SELF g_current_controller
#define OWNED TARGET_RECORD(Actor, owner->actor)
#define DIM(i) { \
    Actor *a = TARGET_RECORD(Actor, SELF->actor); \
    a->channels[0][i] = a->channels[1][i] = a->channels[2][i] = 64; \
}

Actor *func_802EF6DC(void)
{
    int palette, texture;
    u32 *table;
    register u32 offset __asm__("$2");
    register u32 palette_offset __asm__("$4") = 0xCE5C;
    register Controller *owner __asm__("$4");
    byte *source = pickup_resources + palette_offset;

    palette = palette_acquire(source, 256, 0);
    if (palette < 0)
        return 0;
    texture = texture_acquire(182, 38);
    if (texture < 0) {
        palette_release(palette);
        return 0;
    }
    table = (u32 *)pickup_resources;
    actor_from_selector(&table[6], 0, pickup_resources, 1);
    owner = SELF;
    offset = table[6];
    owner->stream = pickup_resources + offset;
    OWNED->texture_copy = texture;
    OWNED->palette = palette - 128;
    OWNED->x = -0xD8000;
    OWNED->y = -0xE6F50;
    OWNED->layer = 0;
    OWNED->fieldD8 = 108;
    OWNED->render = 0x40;
    OWNED->flags = 2;
    DIM(0);
    DIM(1);
    DIM(2);
    DIM(3);
    actor_list_insert(SELF->actor, &active_actors);
    animation_advance((byte *)SELF->actor);
    return SELF->actor;
}
