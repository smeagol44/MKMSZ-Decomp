#include "actors.h"
#include "inventory.h"

extern int palette_new(byte *, short, short);
extern int texture_acquire(short, short);
extern void palette_free(short);
extern void texture_release(int);
extern void controller_wait(int);
extern int animation_advance(byte *);
extern byte *pickup_resources;
extern int *scene_trigger;
extern int front_layer;
extern int temple_802F1AB4;
extern void temple_802EE9B8(void);

/* Separate stage process. The update loop survives removal of the map actor. */
void temple_map(void)
{
    int id, palette, i;
    u32 *entry;
    u32 palette_data;

    if (scene_trigger[6] & 0x80) {
        palette_data = 0xD2F0;
        palette_data += (u32)pickup_resources;
        palette = palette_new((byte *)palette_data, 256, 0);
        id = texture_acquire(32, 36);
        if (id < 0) return;
        entry = (u32 *)pickup_resources;
        actor_from_selector(entry, 0, pickup_resources, 1);

        g_current_controller->actor->texture_copy = id;
        g_current_controller->actor->x = -0x1F20C0;
        g_current_controller->actor->y = 0x704E0;
        g_current_controller->actor->layer = front_layer + 1;
        g_current_controller->actor->body_height = 0x6C;
        g_current_controller->actor->render = 0x40;
        g_current_controller->actor->flags = 2;
        g_current_controller->actor->palette = palette - 0x80;
        entry = (u32 *)*entry;
        g_current_controller->stream = pickup_resources + (u32)entry;
        actor_list_insert(g_current_controller->actor, &active_actors);
        g_current_controller->actor->velocity_y = 0;
        temple_802F1AB4 = 0;
        g_current_controller->actor->acceleration_y = 0x1400;
        while ((animation_advance((byte *)g_current_controller->actor) & 3) != 2 &&
               (scene_trigger[6] & 0x80) && scene_trigger[5]) {
            for (i = 0; i < 2; i++) {

                g_current_controller->actor->velocity_y += g_current_controller->actor->acceleration_y;
                if (((int)g_current_controller->actor->velocity_y >= 0 ? g_current_controller->actor->velocity_y : -g_current_controller->actor->velocity_y) == 0xC800)
                    g_current_controller->actor->acceleration_y = -g_current_controller->actor->acceleration_y;
                temple_802EE9B8();
                controller_wait(2);
            }
        }
        inventory_insert(13);
        actor_list_remove(g_current_controller->actor, &active_actors);
        texture_release(id);
        palette_free(palette);
    }
    for (;;) {
        temple_802EE9B8();
        controller_wait(2);
    }
}
