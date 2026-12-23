#include "actors.h"
/* Each entry has its own frame, saved return and complete epilogue.
 * Identical call sequences still occupy separate addresses. */
extern void enemy_retreat_until_far(int, int);
extern void enemy_restart_jump_away(void);
extern void enemy_jump_toward(void);
extern void enemy_jump_toward_by_level(void);
extern void enemy_act_play_three_frames(void);
extern void enemy_act_two_hits_record_2(void);
extern void enemy_strike_repeatedly(int, int, int, int);
extern void enemy_strike_twice(int, int, int, int);
extern void enemy_strike_two_records(int, int, int, int);
extern void enemy_strike_two_records_in_front(int, int, int, int);
extern void enemy_strike_once(int, int, int);
extern void enemy_wait_while_player_attacks(int);
extern void enemy_enter_guard_stance(void);
extern void enemy_counter_with_roundhouse(void);
extern void enemy_track_projectile(void);
extern void enemy_judge_projectile_range(void);
extern void enemy_react_to_punch(int value);
extern void enemy_react_to_kick(int value);
extern void enemy_play_stream_with_reactions(int ticks);
extern void enemy_end_action(void);
extern void enemy_movement_hook_stub(void);
extern void player_rise_from_crouch(void);
extern void player_move_high_kick(void);
extern void player_move_sweep(void);
extern void player_move_low_kick(void);
extern void player_somersault_kick(void);
extern void player_somersault_punch(void);
extern void enemy_leaping_slam(void);
extern void enemy_launch_ground_strike(void);
extern void enemy_launch_ground_projectile(void);
extern void fire_god_uppercut(void);
extern void fire_god_short_flame(void);
extern void enemy_teleport_beside_player(void);
extern void fire_god_advance(void);
extern void enemy_throw_spear(void);
extern void enemy_throw_looping_projectile(void);
extern void assassin_3_strike(void);
extern void assassin_3_leap(void);
extern void assassin_3_double_strike(void);
extern void assassin_3_throw_effect(void);
extern void grunt_1_throw_projectile(void);
extern void grunt_1_throw_low_projectile(void);
extern void grunt_2_leap(void);
extern void grunt_2_strike_record_3(void);
extern void grunt_2_strike_record_2(void);
extern void grunt_2_strike_record_0(void);
extern void grunt_fire_shot_record_4(void);
extern void grunt_fire_shot_record_2(void);
extern void grunt_fire_shot_record_5(void);
extern void grunt_fire_shot_record_3(void);
extern void quan_chi_palette_attack(void);
extern void quan_chi_launch_flying_effect(void);
extern void quan_chi_throw_effect(void);
extern void assassin_2_dash(void);
extern void assassin_2_strike(void);
extern void assassin_2_throw_projectile(void);

void enemy_act_retreat_long(void)
{
    enemy_retreat_until_far(0x80, 0xE6);
    enemy_end_action();
}

void enemy_act_jump(void)
{
    enemy_jump_toward();
    enemy_end_action();
}

void enemy_act_somersault_punch(void)
{
    player_somersault_punch();
    enemy_end_action();
}

void enemy_act_somersault_kick(void)
{
    player_somersault_kick();
    enemy_end_action();
}

void enemy_act_low_kick(void)
{
    player_move_low_kick();
    enemy_end_action();
}

void enemy_act_high_kick(void)
{
    player_move_high_kick();
    enemy_end_action();
}

void enemy_act_sweep(void)
{
    player_move_sweep();
    enemy_end_action();
}

void enemy_act_two_records_25_26(void)
{
    enemy_strike_two_records(3, 0x1A, 0x19, 0xE);
    enemy_end_action();
}

void enemy_act_single_strike_record_2(void)
{
    enemy_strike_once(0x10, 2, 0xE);
    enemy_end_action();
}

void enemy_act_single_strike_record_3(void)
{
    enemy_strike_once(0x10, 3, 0xF);
    enemy_end_action();
}

void enemy_act_two_hits_stream_4(void)
{
    enemy_strike_twice(4, 2, 2, 0xE);
    enemy_end_action();
}

void enemy_act_two_records_3(void)
{
    enemy_strike_two_records_in_front(4, 3, 3, 0xF);
    enemy_end_action();
}

void enemy_act_two_hits_record_26(void)
{
    enemy_strike_twice(4, 0x1A, 2, 0xE);
    enemy_end_action();
}

void enemy_act_two_hits_stream_4_unused(void)
{
    enemy_strike_twice(4, 2, 2, 0xE);
    enemy_end_action();
}

void enemy_act_repeated_strike(void)
{
    enemy_strike_repeatedly(4, 4, 3, 0xF);
    enemy_end_action();
}

void enemy_act_two_hits_record_2_again(void)
{
    enemy_act_two_hits_record_2();
    enemy_end_action();
}

void enemy_act_rise_after_attack(void)
{
    enemy_wait_while_player_attacks(0x80);
    player_rise_from_crouch();
    enemy_end_action();
}

void enemy_jump_toward_then_away(void)
{
    enemy_jump_toward_by_level();
    enemy_movement_hook_stub();
    enemy_restart_jump_away();
}

void enemy_act_wait_out_attack_low(void)
{
    enemy_enter_guard_stance();
    enemy_wait_while_player_attacks(0x80);
    enemy_act_play_three_frames();
}

void enemy_act_none(void) { enemy_end_action(); }
void enemy_counter_or_judge_projectile(void)
{
    enemy_counter_with_roundhouse();
    enemy_judge_projectile_range();
}

void enemy_counter_or_track_projectile(void)
{
    enemy_counter_with_roundhouse();
    enemy_track_projectile();
}

void enemy_react_to_high_punch(void) { enemy_react_to_punch(0x101); }
void enemy_react_to_low_punch(void) { enemy_react_to_punch(0x102); }
void enemy_react_to_sweep(void) { enemy_react_to_kick(0x105); }
void enemy_react_to_high_kick(void) { enemy_react_to_kick(0x103); }
void enemy_react_to_low_kick(void) { enemy_react_to_kick(0x104); }
void enemy_play_stream_and_exit(void)
{
    enemy_play_stream_with_reactions(2);
    enemy_end_action();
}

void enemy_act_ground_strike(void)
{
    enemy_launch_ground_strike();
    enemy_end_action();
}

void enemy_act_ground_projectile(void)
{
    enemy_launch_ground_projectile();
    enemy_end_action();
}

void enemy_act_fire_god_uppercut(void)
{
    fire_god_uppercut();
    enemy_end_action();
}

void enemy_act_fire_god_relocate(void)
{
    enemy_teleport_beside_player();
    enemy_end_action();
}

void enemy_act_fire_god_short_flame(void)
{
    fire_god_short_flame();
    enemy_end_action();
}

void enemy_act_fire_god_advance(void) { fire_god_advance(); }
void enemy_act_looping_projectile(void)
{
    enemy_throw_looping_projectile();
    enemy_end_action();
}

void enemy_act_assassin_3_thrown_effect(void)
{
    assassin_3_throw_effect();
    enemy_end_action();
}

void enemy_act_assassin_3_strike(void)
{
    assassin_3_strike();
    enemy_end_action();
}

void enemy_act_assassin_3_leap(void)
{
    assassin_3_leap();
    enemy_end_action();
}

void enemy_act_assassin_3_double_strike(void)
{
    assassin_3_double_strike();
    enemy_end_action();
}

void enemy_act_grunt_1_projectile(void)
{
    grunt_1_throw_projectile();
    enemy_end_action();
}

void enemy_act_grunt_1_low_projectile(void)
{
    enemy_enter_guard_stance();
    grunt_1_throw_low_projectile();
    enemy_end_action();
}

void enemy_act_grunt_2_leap(void)
{
    grunt_2_leap();
    enemy_end_action();
}

void enemy_act_grunt_2_strike_record_3(void)
{
    grunt_2_strike_record_3();
    enemy_end_action();
}

void enemy_act_grunt_2_strike_record_2(void)
{
    grunt_2_strike_record_2();
    enemy_end_action();
}

void enemy_act_grunt_2_strike_record_0(void)
{
    grunt_2_strike_record_0();
    enemy_end_action();
}

void enemy_act_throw_spear(void)
{
    enemy_throw_spear();
    enemy_end_action();
}

void enemy_act_leaping_slam(void) { enemy_leaping_slam(); }
void enemy_act_armed_shot_record_4(void)
{
    grunt_fire_shot_record_4();
    enemy_end_action();
}

void enemy_act_armed_shot_record_2(void)
{
    enemy_enter_guard_stance();
    grunt_fire_shot_record_2();
    enemy_end_action();
}

void enemy_act_armed_shot_record_5(void)
{
    grunt_fire_shot_record_5();
    enemy_end_action();
}

void enemy_act_armed_shot_record_3(void)
{
    grunt_fire_shot_record_3();
    enemy_end_action();
}

void enemy_act_quan_chi_throw_effect(void)
{
    quan_chi_throw_effect();
    enemy_end_action();
}

void enemy_act_quan_chi_palette_attack(void)
{
    quan_chi_palette_attack();
    enemy_end_action();
}

void enemy_act_quan_chi_flying_effect(void)
{
    quan_chi_launch_flying_effect();
    enemy_end_action();
}

void enemy_act_assassin_2_dash(void)
{
    assassin_2_dash();
    enemy_end_action();
}

void enemy_act_assassin_2_strike(void)
{
    assassin_2_strike();
    enemy_end_action();
}

void enemy_act_assassin_2_throw_projectile(void)
{
    assassin_2_throw_projectile();
    enemy_end_action();
}
