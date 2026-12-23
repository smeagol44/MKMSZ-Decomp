#include "action_calls.h"
extern void sfx_play_hit_5_or_6(void), sfx_play_hit_7_or_8(void);
extern void monk_drop_weapon(Actor *), grunt_drop_weapon(Actor *);
extern void reaction_push_attacker_from_corner(int), fighter_land_knockdown(void);

void reaction_light_hit_airborne(void)
{
    Controller *c;
    sfx_play_hit_5_or_6();
    if (g_current_controller != g_player_controller)
        sfx_play_hit_7_or_8();
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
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
