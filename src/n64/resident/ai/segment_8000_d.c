#include "action_calls.h"
#include "restart.h"
extern void enemy_act_approach_or_kind_move(void);
extern void enemy_run_random_action(u32);
extern u32 field_800A32B4[];
extern void enemy_act_jump_toward_with_floor(void);
extern u32 field_800A34C8[];
extern int enemy_advance_until_near(short *, int);
extern u32 field_800A3AF4[];
extern u32 field_800A3E98[];
extern void enemy_approach(void);
extern void enemy_act_approach(void);
extern void special_restart_by_index(int);
extern short field_800A310C[];
extern void enemy_jump_toward_by_level(void);
extern int enemy_floor_ahead(int, int);
extern void enemy_block_or_jump_on_landing_strike(void);
extern int decision_test_player_height(int);
extern void enemy_poll_until_yes(int, Process);
extern void enemy_act_uppercut(void);
extern void decision_test_player_low_61(void);
extern u32 water_god_vanish_time;
extern u32 game_clock;
extern void enemy_play_vanish(void);
extern int fighter_wall_ahead(Controller *, int, int);
extern void throw_run_by_kind(void);
extern int player_floor_test(void);
extern int throw_find_target(Actor *, int);
extern int controller_opponent_side(Controller *);
extern void enemy_teleport_dive(void);
extern void actor_wall_distances(Actor *, int *, int *);

void enemy_band_far(void)
{
    u32 temp_s0;

    if (g_player_controller->trait_flags & 0x1000) {
        enemy_idle_random();
    }
    temp_s0 = field_800A32B4[g_current_controller->actor->kind];
    if ((enemy_engage_chance() & 0xFFFF) == 0x4000) {
        enemy_run_random_action(temp_s0);
        return;
    }
    RESUME_WITH_TARGET(enemy_act_approach_or_kind_move);
}

void enemy_band_mid(void)
{
    u32 temp_s0;

    if (g_player_controller->trait_flags & 0x1000) {
        enemy_idle_random();
    }
    temp_s0 = field_800A34C8[g_current_controller->actor->kind];
    if (((enemy_engage_chance() & 0xFFFF) == 0x4000) || (g_current_controller->trait_flags & 0x10)) {
        enemy_run_random_action(temp_s0);
        return;
    }
    RESUME_WITH_TARGET(enemy_act_jump_toward_with_floor);
}

void enemy_act_advance_then_far_choice(void)
{
    short value;
    u32 temp_s0;

    value = 0x30;
    temp_s0 = field_800A3AF4[g_current_controller->actor->kind];
    if ((enemy_advance_until_near(&value, 0x50) & 0xFFFF) == 2) {
        enemy_end_action();
        return;
    }
    enemy_run_random_action(temp_s0);
}

void enemy_run_high_level_action(void)
{
    enemy_run_random_action(field_800A3E98[g_current_controller->actor->kind]);
}

void enemy_approach_or_second_kind_special(void)
{
    short temp_a0;

    if ((difficulty + g_current_controller->difficulty_bias) < 3) {
        enemy_act_approach();
    }
    temp_a0 = field_800A310C[g_current_controller->actor->kind];
    g_current_controller->arg0 = (int) temp_a0;
    if (temp_a0 < 0) {
        enemy_approach();
        return;
    }
    special_restart_by_index(temp_a0 & 0xFFFF);
}

void enemy_act_jump_toward_with_floor(void)
{
    if (g_current_controller->trait_flags & 0x10) {
        enemy_end_action();
    }
    if (g_current_controller->actor->render & 0x100) {
        enemy_end_action();
    }
    if (enemy_floor_ahead(-(int) g_current_controller->field6A0, 0xA0) == 0) {
        enemy_end_action();
    }
    enemy_jump_toward_by_level();
    enemy_end_action();
}

void enemy_act_advance_then_block_or_jump(void)
{
    u16 value;

    value = 0x40;
    enemy_advance_until_near(&value, 0x46);
    if ((u16) value == 0) {
        enemy_end_action();
    }
    enemy_block_or_jump_on_landing_strike();
}

int decision_test_player_height_75(void)
{
    return decision_test_player_height(0x4B) & 0xFFFF;
}

void enemy_advance_then_uppercut_faller(void)
{
    short value;

    value = 0x30;
    enemy_advance_until_near(&value, 0x39);
    enemy_poll_until_yes(0x30, decision_test_player_low_61);
    RESUME_WITH_TARGET(enemy_act_uppercut);
}

void enemy_act_water_god_vanish(void)
{
    if ((int) (game_clock - water_god_vanish_time) < 0xC8) {
        enemy_end_action();
    }
    water_god_vanish_time = game_clock;
    enemy_play_vanish();
    enemy_end_action();
}

void enemy_act_throw(void)
{
    int temp_v0;

    temp_v0 = player_floor_test();
    if ((temp_v0 == 0x4000) && ((throw_find_target(g_current_controller->actor, 0x50) & 0xFFFF) == 0x8000) && (fighter_wall_ahead(g_current_controller, 0x104, 0) == temp_v0)) {
        throw_victim = g_player_controller;
        throw_run_by_kind();
    }
    enemy_end_action();
}

void enemy_act_teleport_dive(void)
{
    int value1;
    int value2;
    int temp_v1;

    actor_wall_distances(g_current_controller->actor, &value1, &value2);
    if (controller_opponent_side(g_current_controller) == 0x4000) {
        temp_v1 = value1;
        value1 = value2;
        value2 = temp_v1;
    }
    if ((value1 >= 0x141) && (value2 >= 0x227)) {
        enemy_teleport_dive();
    }
    enemy_end_action();
}
