#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void player_set_horizontal_velocity(byte *, u32);
extern void animation_play_primary(u16, short);
extern void func_800572C4(Actor *);
extern int stage_id;
/* May divert via 800533C8 before the wait. On resumption read the
 * render direction after any intervening changes. */
void reaction_delayed_stumble(void)
{
    if (stage_id == 8)
        sfx_play_kind_sound(16, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    else
        sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 0, 0);
    controller_wait(8);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->arg0 = 0x56666;
    else
        g_current_controller->arg0 = -0x56666;
    func_800572C4(g_current_controller->actor);
    player_set_horizontal_velocity((byte *)g_current_controller->actor, g_current_controller->arg0);
    animation_play_primary(6, 0x20);
    action_exit(g_current_controller->actor);
}
