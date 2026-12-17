#include "action_calls.h"
extern Actor *actor_alloc(void);
extern void func_8005EDF4(void);
extern void func_8005EE94(void);
extern short g_stage_selector;
extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern byte *pickup_resources;
extern int stage_id;
extern int texture_acquire(short width, short height);
extern u32 texture_mode;
extern void texture_release(int id);
extern Controller *field_800B8D1C;

/* Like 80060D14, copy all but the list link. */
typedef struct { int w[0x45]; } ActorBody;

void func_8005EF5C(int index, byte *source, int x, int y, int layer, int flags)
{
    u32 mode = texture_mode;
    Actor *original = 0;
    Actor *copy;
    Controller *controller;
    int palette, texture;
    u32 *selector;
    int width, height;

    if (!g_current_controller->actor) {
        palette = palette_acquire(source + 4, 256, 0);
        if (palette < 0) return;
        switch (index) {
        case 3: texture_mode = 0; width = 58; height = 58; break;
        case 4: texture_mode = 0; width = 50; height = 63; break;
        case 5: texture_mode = 0; width = 48; height = 40; break;
        case 14: width = 90; height = 84; break;
        case 1: texture_mode = 0; width = 63; height = 119; break;
        case 0: width = 170; height = 197; break;
        case 2: texture_mode = 2; width = 72; height = 120; break;
        default: texture_mode = 0; width = 64; height = 64; break;
        }
        texture = texture_acquire(width, height);
        texture_mode = mode;
        if (texture < 0) {
            palette_release(palette);
            return;
        }
        if (stage_id == 9 && ((g_stage_selector == 8) & (index == 2)))
            selector = (u32 *)(pickup_resources + 0x13C);
        else
            selector = (u32 *)pickup_resources + index;
        if (!actor_from_selector(selector, 0, pickup_resources, 1)) {
            palette_release(palette);
            texture_release(texture);
            return;
        }
        index = *selector;
        g_current_controller->stream = pickup_resources + index;
        g_current_controller->actor->texture_copy = texture;
        g_current_controller->actor->palette = palette - 0x80;
        g_current_controller->actor->render = 0x1040;
        if ((flags & 0x10) && func_80016008(500) == 0x8000)
            g_current_controller->actor->render |= 0x10;
        if ((flags & 0x20) && func_80016008(500) == 0x8000)
            g_current_controller->actor->render |= 0x20;
    } else {
        original = g_current_controller->actor;
        copy = actor_alloc();
        g_current_controller->actor = copy;
        if (!copy) return;
        *(ActorBody *)&copy->field4 = *(ActorBody *)&original->field4;
    }
    g_current_controller->actor->x = x;
    g_current_controller->actor->y = y + 0xD800;
    g_current_controller->actor->layer = layer;
    g_current_controller->actor->fieldD8 = 0x6C;
    g_current_controller->actor->flags = 0x2002;
    actor_list_insert(g_current_controller->actor, &active_actors);
    if (!original) {
        controller = controller_clone_alloc(0x100, func_8005EDF4);
        field_800B8D1C = controller;
        g_current_controller->actor->field4 = controller;
        if (!controller) {
            actor_list_remove(g_current_controller->actor, &active_actors);
            g_current_controller->actor = 0;
        }
        /* The stock store to args[3] is unconditional, even after clone
         * failure. Use o32 address arithmetic to preserve the attempted
         * store at 0x708 in that case without dereferencing a null struct. */
        *(u32 *)((u32)field_800B8D1C + 0x708) = 1;
    } else {
        g_current_controller->args[6] = (u32)field_800B8D1C;
        if (!controller_clone_alloc(0x100, func_8005EE94)) {
            actor_list_remove(g_current_controller->actor, &active_actors);
            g_current_controller->actor = 0;
        }
    }
}
