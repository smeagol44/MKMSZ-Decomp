#include "action_calls.h"
#include "target_access.h"
extern int field_800A1610, front_layer;
extern byte *debris_effect_file;
extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);

#define OWN TARGET_RECORD(Actor, g_current_controller->actor)
extern void hit_blood_start(void), blood_fall_process(void);

void blood_start_for_victim(void)
{
    Controller *c = g_current_controller;
    if (c->actor->kind != 0xB) {
        controller_clone_alloc(0x15, hit_blood_start);
    } else {
        c->args[7] += 0x1800;
        controller_clone_alloc(0x15, blood_fall_process);
    }
}

/* The one-actor form of 8005FB60. The package actor is not checked. See
 * docs/campaigns/omega/15/omega15-shared.md. */
void blood_fall_process(void)
{
    byte *base;
    int side, palette, texture;
    byte unused[16];
    u16 render;

    if (field_800A1610 >= 5)
        controller_exit_current();
    side = (int)g_current_controller->stream;
    {
        register int colors __asm__("$4") = 0x8738;
        palette = palette_acquire(debris_effect_file + colors, 0x100, 0);
    }
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(0x4C, 0x40);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    base = debris_effect_file;
    field_800A1610++;
    actor_from_selector((u32 *)base, 0, base, 1);
    OWN->texture_copy = texture;
    OWN->y = g_current_controller->args[7];
    OWN->x = g_current_controller->args[6];
    OWN->z = g_current_controller->arg0;
    OWN->velocity_x = -0x40000;
    OWN->render = 0x1040;
    if (side == 0x4000) {
        OWN->x = g_current_controller->args[6];
        OWN->velocity_x = 0x40000;
        OWN->render |= 0x10;
    } else if (side != 0x8000) {
        OWN->velocity_x = side;
        render = OWN->render;
        if (side >= 0)
            render |= 0x10;
        OWN->render = render;
    }
    OWN->velocity_y = -0x1000;
    g_current_controller->floor_y = 0xE000;
    OWN->flags = 0x2002;
    OWN->layer = front_layer - 1;
    OWN->palette = palette - 128;
    OWN->body_height = 0x6C;
    base = (byte *)*(int *)base;
    g_current_controller->stream = debris_effect_file + (int)base;
    actor_list_insert(g_current_controller->actor, &active_actors);
    while ((animation_advance((byte *)g_current_controller->actor) & 3) != 2)
        controller_wait(2);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(texture);
    palette_release(palette);
    field_800A1610--;
    controller_exit_current();
}
