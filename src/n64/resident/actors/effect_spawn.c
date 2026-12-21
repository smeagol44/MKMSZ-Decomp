#include "action_calls.h"
#include "effect_spawn.h"

extern int texture_acquire(short width, short height);
extern int palette_acquire(byte *source, short count, short mode);
extern byte **field_800A0324[];

void spawn_effect_from_args(int kind, int index, int fieldD8, int width, int height,
                            int *texture, int palette_offset)
{
    int pal;
    Controller *c;
    /* Callers can supply snapshot XYZ but still inherit facing from
     * the current occupant of the old actor slot before allocation. */
    g_current_controller->args[1] = g_current_controller->actor->render & 0x10;
    pal = palette_acquire(*field_800A0324[kind] + palette_offset + 4, 0x100, 0);
    actor_from_selector((u32 *)(*field_800A0324[kind] + (index * 4 + 0x104)), 0, *field_800A0324[kind], 1);
    if (!g_current_controller->actor) controller_exit_current();
    actor_list_insert(g_current_controller->actor, &active_actors);
    g_current_controller->actor->texture_copy = 0x23;
    if ((width != 0) & (height != 0)) {
        *texture = texture_acquire(width, height);
        if (*texture < 0) {
            actor_list_remove(g_current_controller->actor, &active_actors);
            controller_exit_current();
        }
        g_current_controller->actor->texture_copy = *texture;
    }
    c = g_current_controller;
    c->actor->palette = pal - 0x80;
    c->actor->x = c->arg0;
    c->actor->y = (int)c->records;
    c->actor->z = c->args[0] - 1;
    c->actor->fieldD8 = fieldD8;
    c->actor->fieldDC = 0;
    c->actor->render = c->args[1] | 0x40;
    c->actor->flags = 0x2002;
    c->actor->field78 = kind;
}

void spawn_effect_from_actor(int kind, int index, int fieldD8, int width, int height,
                             int *texture, int palette_offset)
{
    g_current_controller->arg0 = g_current_controller->actor->x;
    g_current_controller->records = (struct Pickup *)g_current_controller->actor->y;
    g_current_controller->args[0] = g_current_controller->actor->z;
    spawn_effect_from_args(kind, index, fieldD8, width, height, texture, palette_offset);
}
