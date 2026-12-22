#include "action_calls.h"

extern int field_800A1610, field_802C0FF0;
extern byte *field_80291C10;
extern byte field_800B194C[], field_800B1990[];
extern int palette_acquire(byte *, short, short);
extern void palette_release(short);
extern int texture_acquire(short, short);
extern void texture_release(int);

void hit_blood_process(void)
{
    byte gap[16]; /* Unidentified stack interval below the saved registers. */
    Actor *source = g_current_controller->actor;
    /* +6E4 starts as a direction or velocity, then becomes the stream. */
    int direction = (int)g_current_controller->stream;
    byte *colors;
    u32 selector;
    int palette, texture;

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

    field_800A1610++;
    selector = (u32)(field_80291C10 + 0xF8C);
    if (actor_from_selector((u32 *)selector, 0, field_80291C10, 1)) {
        g_current_controller->actor->texture_copy = texture;
        g_current_controller->actor->x = g_current_controller->args[6];
        g_current_controller->actor->y = g_current_controller->args[7] + 0x1000;
        g_current_controller->actor->z = g_current_controller->arg0;
        g_current_controller->actor->field14 = 0u - (u32)g_current_controller->records;
        g_current_controller->actor->render = 0x1040;
        if (direction == 0x4000) {
            g_current_controller->actor->field14 = (u32)g_current_controller->records;
            g_current_controller->actor->render |= 0x10;
        } else if (direction != 0x8000) {
            g_current_controller->actor->field14 = direction;
            g_current_controller->actor->render |= direction < 0 ? 0 : 0x10;
        }
        g_current_controller->actor->phase = g_current_controller->args[0];
        g_current_controller->floor_y = 0xE000;
        g_current_controller->actor->flags = 2;
        g_current_controller->actor->layer = field_802C0FF0 - 1;
        g_current_controller->actor->palette = palette - 0x80;
        g_current_controller->actor->fieldD8 = 0x6C;
        /* The selector word is a byte offset in the package. */
        selector = *(u32 *)selector;
        g_current_controller->stream = field_80291C10 + selector;
        actor_list_insert(g_current_controller->actor, &active_actors);
        while ((animation_advance((byte *)g_current_controller->actor) & 3) != 2)
            controller_wait(2);
        actor_list_remove(g_current_controller->actor, &active_actors);
    }
    controller_wait(2);
    texture_release(texture);
    palette_release(palette);
    field_800A1610--;
    controller_exit_current();
}
