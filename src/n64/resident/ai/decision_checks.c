#include "action_calls.h"

extern int player_floor_test(void), decision_test_player_in_reaction(void), player_is_low(void);
extern int fighter_wall_ahead(Controller *, int, int);
extern void player_somersault_kick(void), fire_god_grab(void), enemy_grab_and_throw(void);
extern void enemy_ground_pound(void), enemy_pulse_attack(void), assassin_2_retreating_strike(void);
extern void assassin_2_kick_pair(void), assassin_2_punch_pair(void);

void enemy_act_somersault_kick_unless_boss(void)
{
    if (g_current_controller->trait_flags & 0x10) enemy_end_action();
    player_somersault_kick();
    enemy_end_action();
}

void enemy_act_fire_god_grab(void)
{
    if (fighter_wall_ahead(g_current_controller, 300, 0) == 0x8000) enemy_end_action();
    if (player_floor_test() == 0x4000) fire_god_grab();
    enemy_end_action();
}

void enemy_act_hulk_monk_grab(void)
{
    if (fighter_wall_ahead(g_current_controller, 260, 0) == 0x4000) enemy_grab_and_throw();
    enemy_end_action();
}

void enemy_act_ground_pound(void)
{
    if (player_floor_test() == 0x4000) enemy_ground_pound();
    enemy_end_action();
}

void enemy_act_pulse_attack(void)
{
    if ((u16)decision_test_player_in_reaction() == 0x4000) enemy_pulse_attack();
    enemy_end_action();
}

void enemy_act_assassin_2_retreating_strike(void)
{
    int state = (u16)player_is_low();
    if (state == 0x4000 && player_floor_test() == state) assassin_2_retreating_strike();
    enemy_end_action();
}

void enemy_act_assassin_2_kick_pair(void)
{
    if (player_floor_test() == 0x4000) assassin_2_kick_pair();
    enemy_end_action();
}

void enemy_act_assassin_2_punch_pair(void)
{
    int state = (u16)player_is_low();
    if (state == 0x4000 && player_floor_test() == state) assassin_2_punch_pair();
    enemy_end_action();
}
