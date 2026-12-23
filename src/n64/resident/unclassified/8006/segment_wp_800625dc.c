#include "action_calls.h"
extern int random_uniform(int);
extern int palette_acquire(byte *, short, short);
extern int texture_acquire(short, short);
extern void texture_release(int);
extern byte *debris_effect_file;
extern void actor_advance_vertical_phase(void);

void effect_drop_debris(void)
{
    register u32 offset __asm__("$4") = 0x8738;
    int palette = palette_acquire(debris_effect_file + offset, 0x100, 0);
    int texture = texture_acquire(0x14, 0x14);
    byte *base;
    if (texture < 0) controller_exit_current();
    base = debris_effect_file;
    actor_from_selector((u32 *)(base + 0x20), 0, base, 1);
    g_current_controller->actor->texture_copy = texture;
    g_current_controller->actor->x = g_current_controller->arg0;
    g_current_controller->actor->y = (int)g_current_controller->arg1;
    g_current_controller->actor->z = g_current_controller->args[0];
    g_current_controller->floor_y = g_player_controller->floor_y + ((random_uniform(20) << 8) - 0xA00);
    g_current_controller->actor->path_id = 0;
    g_current_controller->actor->render = 0x1040;
    g_current_controller->actor->flags = 2;
    g_current_controller->actor->body_height = 0;
    g_current_controller->actor->palette = palette - 0x80;
    g_current_controller->actor->acceleration_y = 0x7851;
    g_current_controller->actor->flags |= 0x2000;
    g_current_controller->actor->base = base;
    actor_list_insert(g_current_controller->actor, &active_actors);
    animation_select_stream(0, 8);
    g_current_controller->args[4] = (u32)actor_advance_vertical_phase;
    actor_run_airborne_motion(g_current_controller->actor, g_current_controller->args[2], g_current_controller->args[1], 0x7851, 4, -1);
    animation_select_stream(0, 10);
    animation_play_phase(4);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
