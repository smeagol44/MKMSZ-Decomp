/* Exact isolated trial only. The unchecked write at 800607A0 still
 * needs a live list successor. See docs/campaigns/omega/11/omega11-process.md. */
#include "action_calls.h"

extern int field_802C0FF0;
extern short field_800A1614;
extern byte *field_80291C10;
extern byte field_800B194C[], field_800B1990[];
extern int func_80015F80(unsigned int n);
extern int func_80015FD8(int limit);
extern void burst_particle(void);
extern u16 controller_count;
extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);

void func_800604CC(void)
{
    int i, count, palette, texture;
    volatile u32 x1, x2, y1, y2;
    u32 selector, total, allowance;
    Actor *source;
    byte *colors;

    count = g_current_controller->args[3];
    x1 = g_current_controller->arg0;
    x2 = (u32)g_current_controller->records;
    y1 = g_current_controller->args[0];
    y2 = g_current_controller->args[1];
    total = (short)controller_count + (u32)count;
    if ((int)(total + 1) >= 59) {
        allowance = (u32)count + 57;
        count = allowance - total;
        if (count <= 0)
            count = 1;
    }
    source = g_current_controller->actor;
    if (source && (source->field78 == 0xE ||
        (source->field78 >= 0x14 && source->field78 <= 0x18) ||
        source->field78 == 0xF))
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
        g_current_controller->actor->fieldD8 = 0x6C;
        g_current_controller->actor->layer = field_802C0FF0;
        selector = *(u32 *)selector;
        g_current_controller->stream = field_80291C10 + selector;
        actor_list_insert(g_current_controller->actor, &active_actors);
        animation_advance((byte *)g_current_controller->actor);
        for (i = 0; i < count; i++) {
            if ((int)(x2 - x1) > (int)(y2 - y1)) {
                g_current_controller->args[6] = x1 + func_80015F80(x2 - x1) + 0xF00;
                g_current_controller->args[7] = ((int)(y1 + y2) >> 1)
                                              + (u32)func_80015FD8((int)(y2 - y1) >> 2);
            } else {
                g_current_controller->args[6] = ((int)(x1 + x2) >> 1)
                                              + (u32)func_80015FD8((int)(x2 - x1) >> 2) + 0xF00;
                g_current_controller->args[7] = y1 + func_80015F80(y2 - y1);
            }
            controller_clone_alloc(0x15, burst_particle);
            /* On failure this can hit an unrelated controller or use
             * a zero base. This line is the reason for the hold. */
            g_current_controller->next->arg0 = (int)g_current_controller;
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
