#include "action_calls.h"
extern void animation_play_primary(u16, short), reaction_preamble(int, int, int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern int controller_opponent_side(Controller *), fighter_is_low(void);
extern void reaction_light_hit_airborne(void);
extern void D_80052D54(void);
extern void D_80062010(void);

void reaction_light_hit_by_stance(void)
{
    g_current_controller->hit_streak++;
    sfx_play_random_kind_sound(19, 2, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, (int)reaction_light_hit_airborne, 1, (int)D_80052D54);
    if (g_current_controller->actor->kind == 11) {
        g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y + 0x3C00;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, D_80062010);
    }
    if ((u16)fighter_is_low() == 0x8000)
        animation_play_primary(3, 7);
    else
        animation_play_primary(4, 0x1D);
    action_exit(g_current_controller->actor);
}
