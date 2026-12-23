/* Working labels. The indirect action table's original names are unknown. */
#include "actors.h"

extern void actor_clear_motion(Actor *), actor_setup_0(u16, short);
extern Controller *controller_find_masked(u16, u16);
extern void controller_wait(int), controller_exit_current(void), animation_play_phase(u16);
extern void enemy_retreat_until_far(int, int), enemy_approach(void), enemy_approach_or_kind_special(void);
extern int enemy_level_at_least_two(void);
extern void enemy_set_jump_away(void), enemy_jump_away(void), enemy_jump_toward(void);
extern void enemy_play_crouch_frames(void), enemy_restart_jump_toward(void), enemy_strike_twice_same_record(int, int, int);
extern void enemy_turn_to_player(void), enemy_enter_guard_stance(void), grunt_fire_shot_record_1(void);
extern void action_exit(Actor *), player_run_move(int), enemy_launch_rising_strikes(void);
extern int action_run_strike_window(int, int, int, int, int, int);
extern void controller_remove_with_actor(Controller *);
extern void reaction_block_standard(int);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);

void enemy_restart_jump_away_without_landing(void);
void enemy_end_action(void);
void player_move_uppercut(void);
void action_run_recovery(u16, u16);

int enemy_stop_motion(void)
{
    actor_clear_motion(g_current_controller->actor);
    return 2;
}

void enemy_act_retreat_short(void)
{
    enemy_retreat_until_far(0x40, 0x73);
    enemy_end_action();
}

void enemy_act_approach(void) { enemy_approach(); }

void enemy_act_approach_or_kind_move(void)
{
    if (g_current_controller->actor->render & 0x100) {
        controller_wait(1);
        enemy_end_action();
    }
    if ((u16)enemy_level_at_least_two() == 0x4000) enemy_act_approach();
    enemy_approach_or_kind_special();
}

void enemy_jump_away_without_landing(void)
{
    enemy_set_jump_away();
    enemy_restart_jump_away_without_landing();
}

void enemy_restart_jump_away_without_landing(void)
{
    g_current_controller->args[4] = 0;
    enemy_jump_away();
}

void enemy_restart_jump_toward_without_landing(void)
{
    g_current_controller->args[4] = 0;
    enemy_jump_toward();
}

void enemy_act_play_three_frames(void)
{
    enemy_play_crouch_frames();
    enemy_end_action();
}

void enemy_act_jump_toward(void)
{
    if (g_current_controller->trait_flags & 0x10) {
        controller_wait(2);
        enemy_end_action();
    }
    enemy_restart_jump_toward();
    enemy_end_action();
}

void enemy_act_uppercut(void)
{
    player_move_uppercut();
    enemy_end_action();
}

void enemy_act_two_hits_record_2(void)
{
    enemy_strike_twice_same_record(3, 2, 14);
    enemy_end_action();
}

void enemy_turn_then_end(void)
{
    enemy_turn_to_player();
    enemy_end_action();
}

void enemy_end_action(void)
{
    action_exit(g_current_controller->actor);
}

void enemy_act_rising_strikes(void)
{
    if (!controller_find_masked(0x800, 0xFFFF)) enemy_launch_rising_strikes();
    else controller_wait(1);
    enemy_end_action();
}

void enemy_act_armed_shot_record_1(void)
{
    enemy_enter_guard_stance();
    grunt_fire_shot_record_1();
    enemy_end_action();
}

void input_drop_press(int index, void *base) { controller_exit_current(); }

int player_read_jump_direction(void)
{
    u16 buttons = *g_current_controller->input;
    if ((buttons & 0x3000) == 0x3000) return 1;
    return ((buttons & 0x9000) == 0x9000) * 2;
}

void player_rise_from_crouch(void)
{
    g_current_controller->action = 0x301;
    actor_setup_0(2, 4);
}

void sfx_play_every_eighth_tick(void)
{
    Controller *c = g_current_controller;
    if (!--c->args[7]) {
        c->args[7] = 8;
        gameplay_sfx_wrapper(19, 0, sfx_pan_from_view());
    }
}

void enemy_move_low_kick_record_1(void) { player_run_move(11); }
void player_move_high_kick(void) { player_run_move(16); }
void player_move_sweep(void) { player_run_move(23); }
void player_move_uppercut(void) { player_run_move(22); }
void player_move_crouch_low_kick(void) { player_run_move(21); }
void player_move_crouch_high_kick(void) { player_run_move(20); }
void player_move_crouch_punch(void) { player_run_move(19); }
void player_move_roundhouse(void) { player_run_move(18); }
void player_move_low_kick(void) { player_run_move(17); }

void player_run_standing_kick(u16 a, u16 b, u16 c, u16 d)
{
    if ((u16)action_run_strike_window(2, a, b, c, 6, d) == 0x8000) controller_wait(24);
    action_run_recovery(0x60B, 3);
}

void action_run_recovery(u16 action, u16 ticks)
{
    g_current_controller->action = action;
    animation_play_phase(ticks);
}

void actor_apply_pair_velocity(Actor *a, Actor *b)
{
    Controller *c = g_current_controller;
    a->velocity_x = c->args[4];
    b->velocity_x = c->args[5];
}

void actor_apply_second_velocity(Actor *a)
{
    a->velocity_x = g_current_controller->args[5];
}

void reaction_block_silent(void) { reaction_block_standard(0); }

void remove_active_opponents(void)
{
    Controller *c = controller_find_masked(2, 0xFFFF);
    if (c) controller_remove_with_actor(c);
    c = controller_find_masked(3, 0xFFFF);
    if (c) controller_remove_with_actor(c);
    c = controller_find_masked(4, 0xFFFF);
    if (c) controller_remove_with_actor(c);
    c = controller_find_masked(0x207, 0xFFFF);
    if (c) controller_remove_with_actor(c);
}
