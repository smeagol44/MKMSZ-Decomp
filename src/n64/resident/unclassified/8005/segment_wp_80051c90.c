#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern void monk_drop_weapon(Actor *), grunt_drop_weapon(Actor *);
extern byte *controller_opponent_side(Controller *);
extern void blood_start_for_victim(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void reaction_run_launch(void);
extern void reaction_airborne_knockdown(void);
void reaction_launch_disarmed(void)
{
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    blood_start_for_victim();
    gameplay_sfx_wrapper(20, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(2, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 2, 0);
    g_current_controller->actor->flags |= 0x800;
    g_current_controller->action = 0x507;
    reaction_run_launch();
}
