#include "action_calls.h"
extern void animation_play_primary(u16 ticks, short index);
extern void reaction_preamble(int, int, int, int);
extern void monk_drop_weapon(Actor *), sfx_play_hit_37_or_38(void);

void earth_player_fragment_reaction(void)
{
    monk_drop_weapon(g_current_controller->actor);
    g_player_controller->args[6] = player_actor->x + ((player_actor->render & 0x10) ? -1 : 1);
    reaction_preamble(2, 0, 0, 0);
    gameplay_sfx_wrapper(0x11, 0, sfx_pan_from_view());
    sfx_play_hit_37_or_38();
    animation_play_primary(4, 0x1C);
    action_exit(g_current_controller->actor);
}
