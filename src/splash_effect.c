#include "action_calls.h"

extern int field_802C0FF0;
extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern byte *pickup_resources;
extern int texture_acquire(short width, short height);
extern void texture_release(int id);

void func_8005FEBC(void)
{
    int color, palette, texture;
    u32 count;
    /* Three local stack words at +0x10, +0x14 and +0x18 survive the calls. */
    volatile int x, y, z;
    u32 index, entry;
    Actor *actor;

    count = g_current_controller->args[1];
    x = g_current_controller->arg0;
    y = (int)g_current_controller->records;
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
    g_current_controller->actor->fieldD8 = 0;
    g_current_controller->actor->layer = field_802C0FF0;
    *(short *)&g_current_controller->actor->fieldEC = -1;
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
