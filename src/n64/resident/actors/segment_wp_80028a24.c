#include "actors.h"
extern int random_uniform(unsigned int n);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);
extern int palette_acquire(byte *source, short count, short mode);
extern void actor_list_insert(Actor *a, Actor **head);
extern void controller_exit_current(void);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_play_phase(u16 ticks);
extern byte *field_800C25B4;

void animation_run_variant_effect(void)
{
    int pal;
    int sel;
    int tex;
    register int off __asm__("$4");

    g_current_controller->arg0 = g_current_controller->actor->x;
    *(int *)&g_current_controller->arg1 = g_current_controller->actor->y;
    g_current_controller->args[0] = g_current_controller->actor->z;
    off = 0x57A34;
    pal = palette_acquire(field_800C25B4 + off, 0x100, 0);
    sel = (-((u32)random_uniform(1000) >= 500) & 9) | 8;
    actor_from_selector((u32 *)(field_800C25B4 + (sel * 4 + 0x104)), 0, field_800C25B4, 1);
    tex = texture_acquire(0x2C, 0x5A);
    if (tex < 0)
        controller_exit_current();
    g_current_controller->actor->texture_copy = tex;
    g_current_controller->actor->x = g_current_controller->arg0;
    g_current_controller->actor->y = *(int *)&g_current_controller->arg1;
    g_current_controller->actor->z = g_current_controller->args[0] + 1;
    g_current_controller->floor_y = 0;
    g_current_controller->actor->path_id = 0;
    g_current_controller->actor->velocity_x = 0;
    g_current_controller->actor->velocity_y = 0;
    g_current_controller->actor->render = 0x40;
    g_current_controller->actor->flags = 2;
    g_current_controller->actor->body_height = -10;
    g_current_controller->actor->palette = pal - 0x80;
    g_current_controller->actor->acceleration_y = 0;
    g_current_controller->actor->flags |= 0x2000;
    actor_list_insert(g_current_controller->actor, &active_actors);
    animation_select_stream(1, sel);
    animation_play_phase(3);
    animation_play_phase(8);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(tex);
    controller_exit_current();
}
