#include "action_calls.h"
extern void func_80057A7C(void), func_80057884(void);
extern void func_800572C4(Actor *), func_80057478(Actor *);
extern void reaction_push_attacker_from_corner(int), fighter_land_knockdown(void);

void reaction_light_hit_airborne(void)
{
    Controller *c;
    func_80057A7C();
    if (g_current_controller != g_player_controller)
        func_80057884();
    func_800572C4(g_current_controller->actor);
    func_80057478(g_current_controller->actor);
    c = g_current_controller;
    c->action = 0x619;
    g_current_controller = c;
    reaction_push_attacker_from_corner(2);
    if ((g_current_controller->trait_flags & 0x200) && g_current_controller->combo_hits >= 4) {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 0x32666, -0xF0A3, 0xF0A3, 5, 30);
    } else {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 0x2B333, -0x5A3D7, 0x6947, 5, 30);
    }
    fighter_land_knockdown();
}
