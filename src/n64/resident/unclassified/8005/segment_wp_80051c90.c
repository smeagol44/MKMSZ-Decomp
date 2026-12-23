#include "action_calls.h"
extern void func_80053028(int, int, int, int);
extern void func_800572C4(Actor *), func_80057478(Actor *);
extern byte *controller_opponent_side(Controller *);
extern void func_80061FB0(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void reaction_run_launch(void);
extern void reaction_airborne_knockdown(void);
void func_80051C90(void)
{
    func_800572C4(g_current_controller->actor);
    func_80057478(g_current_controller->actor);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    func_80061FB0();
    gameplay_sfx_wrapper(20, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(2, 2, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    func_80053028(0, (int)reaction_airborne_knockdown, 2, 0);
    g_current_controller->actor->flags |= 0x800;
    g_current_controller->action = 0x507;
    reaction_run_launch();
}
