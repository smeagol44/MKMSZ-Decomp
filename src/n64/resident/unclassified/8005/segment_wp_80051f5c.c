#include "action_calls.h"
extern void animation_play_primary(u16 ticks, short index);
extern void func_80053028(int, int, int, int), reaction_light_hit_airborne(void), func_80052D30(void);
extern int controller_opponent_side(Controller *);
extern void func_800572C4(Actor *), func_80057A7C(void), func_80061FB0(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);

void func_80051F5C(void)
{
    g_current_controller->hit_streak++;
    func_80057A7C();
    sfx_play_random_kind_sound(2, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    if (g_current_controller->hit_streak >= 3)
        func_800572C4(g_current_controller->actor);
    func_80053028(0, (int)reaction_light_hit_airborne, 1, (int)func_80052D30);
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    func_80061FB0();
    animation_play_primary(4, 0x1C);
    action_exit(g_current_controller->actor);
}
