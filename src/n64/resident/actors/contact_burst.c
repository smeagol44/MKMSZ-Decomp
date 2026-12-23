#include "target_access.h"
#include "action_calls.h"

extern int field_802C0FF0;
extern short field_800A1614;
extern byte *field_80291C10;
extern byte field_800B194C[], field_800B1990[];
extern int random_uniform(unsigned int n);
extern int random_spread(int limit);
extern void burst_particle(void);
extern u16 controller_count;
extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);

/* The first Bridge trigger supplies a controller here. Other launchers
 * can release the source actor before this process even starts. Only this
 * aligned halfword of the supplied N64 record is sampled. */
#define BURST_PALETTE_KEY(source) (*(const u16 *)((source) + 0x78))

void spawn_contact_burst(void)
{
    int i, count, palette, texture;
    /* The four snapshots stay in this frame across calls to the RNG. */
    volatile u32 x1, x2, y1, y2;
    u32 selector, total, allowance;
    byte *source;
    byte *colors;

    count = g_current_controller->args[3];
    x1 = g_current_controller->arg0;
    x2 = (u32)g_current_controller->arg1;
    y1 = g_current_controller->args[0];
    y2 = g_current_controller->args[1];
    total = (short)controller_count + (u32)count;
    if ((int)(total + 1) >= 59) {
        allowance = (u32)count + 57;
        count = allowance - total;
        if (count <= 0)
            count = 1;
    }
    source = (byte *)g_current_controller->actor;
    if (source && (BURST_PALETTE_KEY(source) == 0xE ||
        (BURST_PALETTE_KEY(source) >= 0x14 && BURST_PALETTE_KEY(source) <= 0x18) ||
        BURST_PALETTE_KEY(source) == 0xF))
        colors = field_800B1990;
    else
        colors = field_800B194C;
    palette = palette_acquire(colors + 4, 0x100, 0);
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(0x2E, 0x46);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    selector = (u32)(field_80291C10 + 0xF8C);
    if (actor_from_selector((u32 *)selector, 0, field_80291C10, 1)) {
        g_current_controller->actor->texture_copy = texture;
        g_current_controller->actor->z = g_current_controller->args[2];
        g_current_controller->actor->render = field_800A1614 | 0x1040;
        g_current_controller->actor->flags = 0x1022;
        g_current_controller->actor->palette = palette - 0x80;
        g_current_controller->actor->body_height = 0x6C;
        g_current_controller->actor->layer = field_802C0FF0;
        selector = *(u32 *)selector;
        g_current_controller->stream = field_80291C10 + selector;
        actor_list_insert(g_current_controller->actor, &active_actors);
        animation_advance((byte *)g_current_controller->actor);
        for (i = 0; i < count; i++) {
            if ((int)(x2 - x1) > (int)(y2 - y1)) {
                g_current_controller->args[6] = x1 + random_uniform(x2 - x1) + 0xF00;
                g_current_controller->args[7] = ((int)(y1 + y2) >> 1)
                                              + (u32)random_spread((int)(y2 - y1) >> 2);
            } else {
                g_current_controller->args[6] = ((int)(x1 + x2) >> 1)
                                              + (u32)random_spread((int)(x2 - x1) >> 2) + 0xF00;
                g_current_controller->args[7] = y1 + random_uniform(y2 - y1);
            }
            controller_clone_alloc(0x15, burst_particle);
            /* Stock writes through the actual successor, even after an
             * empty pop. It can be unrelated or absent. */
            TARGET_AT(int, g_current_controller->next, 0x6F4) = (int)g_current_controller;
        }
        g_current_controller->field680 = count;
        controller_wait(1);
        while (g_current_controller->field680) {
            controller_wait(3);
            animation_advance((byte *)g_current_controller->actor);
        }
        actor_list_remove(g_current_controller->actor, &active_actors);
    }
    controller_wait(2);
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}
