#include "actors.h"
extern int palette_acquire(byte *, short, short);
extern void texture_release(int);
extern void actor_list_insert(Actor *, Actor **);
extern Actor *actor_from_selector(u32 *entry, int arg, byte *base, int flags);
extern void controller_exit_current(void);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16);
extern byte *debris_effect_file;
#define G g_current_controller
void effect_play_over_player(void)
{
    int palette;
    {
        register int k __asm__("$4") = 0x8738;
        palette = palette_acquire(debris_effect_file + k, 0x100, 0);
    }
    G->arg0 = G->actor->x;
    G->arg1 = (struct Pickup *)G->actor->y;
    G->args[0] = G->actor->z;
    actor_from_selector((u32 *)(debris_effect_file + G->args[2] * 4), 0, debris_effect_file, 1);
    G->actor->texture_copy = G->args[4];
    G->actor->x = g_player_controller->actor->x;
    G->actor->y = (int)G->arg1 + 0x6E00;
    G->actor->z = g_player_controller->actor->z - 0x100;
    G->floor_y = 0;
    G->actor->path_id = 0;
    G->actor->velocity_x = 0;
    G->actor->velocity_y = 0;
    G->actor->render = G->args[1] | 0x1040;
    G->actor->flags = 2;
    G->actor->body_height = 0x32;
    G->actor->palette = palette - 0x80;
    G->actor->acceleration_y = 0x7851;
    G->actor->flags |= 0x2000;
    actor_list_insert(G->actor, &active_actors);
    animation_select_stream(0, G->args[2]);
    animation_play_phase(G->args[3]);
    texture_release(G->args[4]);
    actor_list_remove(G->actor, &active_actors);
    controller_exit_current();
}
