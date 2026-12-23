#include "actors.h"
extern int random_permille(int);
extern int texture_acquire(short, short);
extern void texture_release(int);
extern int palette_acquire(byte *, short, short);
extern void palette_release(short);
extern void actor_list_insert(Actor *, Actor **);
extern Actor *actor_from_selector(u32 *entry, int arg, byte *base, int flags);
extern byte *pickup_resources;
int effect_create_package_actor(int index, byte *source, int x, int y, int layer, int flags)
{
    int palette = palette_acquire(source + 4, 0x100, 0);
    int texture;
    u32 *entry;
    if (palette < 0) return 0;
    texture = texture_acquire(0x3C, 0x33);
    if (texture < 0) {
        palette_release(palette);
        return 0;
    }
    entry = (u32 *)pickup_resources + index;
    if (!actor_from_selector(entry, 0, pickup_resources, 1)) {
        palette_release(palette);
        texture_release(texture);
        return 0;
    }
    index = *entry;
    g_current_controller->stream = pickup_resources + index;
    g_current_controller->actor->texture_copy = texture;
    g_current_controller->actor->palette = palette - 0x80;
    g_current_controller->actor->render = 0x1040;
    if ((flags & 0x10) && random_permille(500) == 0x8000) g_current_controller->actor->render += 0x10;
    if ((flags & 0x20) && random_permille(500) == 0x8000) g_current_controller->actor->render += 0x20;
    g_current_controller->actor->x = x;
    g_current_controller->actor->y = y;
    g_current_controller->actor->layer = layer;
    g_current_controller->actor->body_height = 0;
    g_current_controller->actor->flags = 2;
    actor_list_insert(g_current_controller->actor, &active_actors);
    return 1;
}
