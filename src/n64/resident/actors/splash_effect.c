#include "action_calls.h"

extern int field_802C0FF0;
extern int random_uniform(unsigned int n);
extern int random_spread(int limit);
extern void burst_particle(void);
extern u16 controller_count;
extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern byte *pickup_resources;
extern int texture_acquire(short width, short height);
extern void texture_release(int id);

void effect_water_splash(void)
{
    int color, palette, texture;
    u32 count;
    /* Three local stack words at +0x10, +0x14 and +0x18 survive the calls. */
    volatile int x, y, z;
    u32 index, entry;
    Actor *actor;

    count = g_current_controller->args[1];
    x = g_current_controller->arg0;
    y = (int)g_current_controller->arg1;
    z = g_current_controller->args[0];
    color = g_current_controller->args[2];
    index = g_current_controller->args[4] * 4;
    palette = palette_acquire(pickup_resources + 0x4208, 0x100, 0);
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(0x40, 0x40);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    entry = (u32)(pickup_resources + index);
    actor_from_selector((u32 *)entry, 0, pickup_resources, 1);
    /* Stock exits here without releasing the palette or texture. */
    if (!g_current_controller->actor)
        controller_exit_current();

    g_current_controller->actor->texture_copy = texture;
    g_current_controller->actor->x = x;
    g_current_controller->actor->y = y;
    g_current_controller->actor->z = z;
    g_current_controller->actor->render = 0x1040;
    g_current_controller->actor->flags = 0x2002;
    g_current_controller->actor->palette = palette - 0x80;
    g_current_controller->actor->body_height = 0;
    g_current_controller->actor->layer = field_802C0FF0;
    *(short *)&g_current_controller->actor->draw_priority = -1;
    actor = g_current_controller->actor;
    actor->channels[0][0] = actor->channels[0][1] = actor->channels[0][2] = actor->channels[0][3] =
        actor->channels[1][0] = actor->channels[1][1] = actor->channels[1][2] = actor->channels[1][3] =
        actor->channels[2][0] = actor->channels[2][1] = actor->channels[2][2] = actor->channels[2][3] = color;

    /* The selector word becomes a byte offset once the actor exists. */
    entry = *(u32 *)entry;
    g_current_controller->stream = pickup_resources + entry;
    actor_list_insert(g_current_controller->actor, &active_actors);

    animation_advance((byte *)g_current_controller->actor);
    while ((int)count-- > 0) {
        controller_wait(3);
        animation_advance((byte *)g_current_controller->actor);
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}

#define DIST(a, b) ((int)((b) - (a)) < 0 ? (a) - (b) : (b) - (a))

/* Water 802EFD78 passes the four endpoints as words in +6F4..+700.
 * Compare signed spans, then use their magnitudes for the random ranges.
 * DIST deliberately re-reads the volatile stack copies after the test. */
void water_spawn_splash_burst(void)
{
    int i, count, palette, texture;
    volatile u32 x1, x2, y1, y2;
    u32 index, entry;

    count = g_current_controller->args[3];
    x1 = g_current_controller->arg0;
    x2 = (u32)g_current_controller->arg1;
    y1 = g_current_controller->args[0];
    y2 = g_current_controller->args[1];
    index = g_current_controller->args[4] * 4;
    /* Reduce the request under pressure. This does not guarantee space. */
    if ((int)((short)controller_count + (u32)count + 1) >= 59)
        count >>= 2;

    palette = palette_acquire(pickup_resources + 0x4208, 0x100, 0);
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(0x40, 0x40);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    entry = (u32)(pickup_resources + index);
    actor_from_selector((u32 *)entry, 0, pickup_resources, 1);
    /* No palette or texture release on this failure path. */
    if (!g_current_controller->actor)
        controller_exit_current();

    g_current_controller->actor->texture_copy = texture;
    g_current_controller->actor->z = g_current_controller->args[2];
    g_current_controller->actor->render = 0x1040;
    g_current_controller->actor->flags = 0x3022;
    g_current_controller->actor->palette = palette - 0x80;
    g_current_controller->actor->body_height = 0x6C;
    g_current_controller->actor->layer = field_802C0FF0;
    entry = *(u32 *)entry;
    g_current_controller->stream = pickup_resources + entry;
    actor_list_insert(g_current_controller->actor, &active_actors);
    animation_advance((byte *)g_current_controller->actor);
    for (i = 0; i < count; i++) {
        if ((int)(x2 - x1) > (int)(y2 - y1)) {
            g_current_controller->args[6] = x1 + random_uniform(DIST(x1, x2)) + 0xF00;
            g_current_controller->args[7] = ((int)(y1 + y2) >> 1)
                                          + (u32)random_spread((int)DIST(y1, y2) >> 2);
        } else {
            g_current_controller->args[6] = ((int)(x1 + x2) >> 1)
                                          + (u32)random_spread((int)DIST(x1, x2) >> 2) + 0xF00;
            g_current_controller->args[7] = y1 + random_uniform(DIST(y1, y2));
        }
        controller_clone_alloc(0x15, burst_particle);
        /* Requires a live successor on failure. Water setup puts the
         * persistent 802EE920 behind the sender. If the pool runs out,
         * the old successor takes the write, even on the first attempt. */
        g_current_controller->next->arg0 = (int)g_current_controller;
    }
    /* Attempted count, including failed clones. This wait can persist. */
    g_current_controller->field680 = count;
    controller_wait(1);
    while (g_current_controller->field680) {
        controller_wait(3);
        animation_advance((byte *)g_current_controller->actor);
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}

#undef DIST
