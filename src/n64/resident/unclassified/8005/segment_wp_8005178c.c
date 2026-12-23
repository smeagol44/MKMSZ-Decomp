#include "action_calls.h"
#include "restart.h"
extern void reaction_preamble(int, int, int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void reaction_sweep_fall(void);

void reaction_sweep_armed(void)
{
    Actor *actor;

    reaction_preamble(0, 0, 1, 0);
    sfx_play_random_kind_sound(0x13, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_kind_sound(9, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    actor = g_current_controller->actor;
    actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : actor->y;
    RESUME(reaction_sweep_fall);
}
