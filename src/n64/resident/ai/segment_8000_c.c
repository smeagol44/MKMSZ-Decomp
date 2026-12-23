/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "restart.h"
extern void enemy_start_kind_cameras(void);
extern void func_8007CB84(Process *, ...);
extern u32 saved_entry_count;
extern void enemy_enter_with_traits();
extern void enemy_enter();
extern void enemy_apply_kind_traits(void);
extern void enemy_decide();
extern void enemy_jump_then_play_stream();
extern void enemy_play_stream_and_exit(void);
extern void enemy_act_kick_combo(void);
extern void enemy_act_repeated_strike(void);
extern int player_is_low(void);
extern int player_floor_test(void);
extern void player_punch_combo(void);
extern void player_kick_combo(void);
extern void enemy_act_jump_toward_and_kick(void);
extern int enemy_level_chance(u32 *);
extern void enemy_block_while_player_airborne(void);
extern int decision_test_player_approaching(void);
extern void enemy_follow_player_jump(void);
extern u32 field_8009A728;
extern u16 rapid_jump_count;
extern void enemy_act_approach_or_kind_move(void);
extern void enemy_step_back_until(int, int *);
extern void decision_test_player_landing_106(void);
extern void enemy_react_by_repetition(u16, u32 *);
extern void enemy_act_quan_chi_palette_attack(void);
extern u32 field_8009A7BC;
extern u32 field_8009A7C4;
extern void enemy_poll_until_yes(int, Process);
extern void enemy_act_jump_toward(void);
extern void decision_test_projectile_near();
extern void decision_test_no_special_or_near_110();
extern void enemy_wait_while_player_attacks(int);
extern void enemy_counter_with_roundhouse(void);
extern void enemy_act_armed_shot_record_1(void);
extern void enemy_act_retreat_long(void);
extern void enemy_retreat_stub_b(void);
extern void enemy_pursue(void);
extern void enemy_pursue_stub(void);
extern void enemy_retreat_stub_a(void);
extern void quan_chi_air_throw_check(void);
extern void quan_chi_alignment_strike(void);

void enemy_enter_with_cameras(void)
{

    enemy_start_kind_cameras();
    RESUME(enemy_enter_with_traits);
}

void enemy_enter_with_traits(void)
{

    enemy_apply_kind_traits();
    RESUME(enemy_enter);
}

void enemy_enter(void)
{

    RESUME(enemy_decide);
}

void enemy_restart_jump_without_callback(void)
{

    g_current_controller->args[7] = 0;
    RESUME(enemy_jump_then_play_stream);
}

void enemy_jump_then_play_stream(void)
{

    fighter_vertical_jump(g_current_controller->args[7]);
    RESUME_WITH_TARGET(enemy_play_stream_and_exit);
}

void enemy_act_punch_combo(void)
{

    if (player_floor_test() == 0x8000) {
        RESUME_WITH_TARGET(enemy_act_repeated_strike);
    }
    if (((player_is_low() & 0xFFFF) == 0x8000) && !(g_current_controller->trait_flags & 0x20)) {
        RESUME_WITH_TARGET(enemy_act_kick_combo);
    }
    player_punch_combo();
    enemy_end_action();
}

void enemy_act_kick_combo(void)
{

    if (player_floor_test() == 0x8000) {
        RESUME(enemy_act_repeated_strike);
    }
    player_kick_combo();
    enemy_end_action();
}

void enemy_react_to_jump(void)
{
    int temp_a0;
    int temp_a0_2;
    int temp_v0;
    int temp_v0_3;
    int temp_v1;
    int temp_v1_3;

    if (((difficulty != 0) && ((u16) rapid_jump_count >= 0xBU)) || ((enemy_level_chance(&field_8009A728) & 0xFFFF) != 0x4000)) {
        if ((decision_test_player_approaching() & 0xFFFF) == 0x8000) {
            enemy_follow_player_jump();
        } else if (g_current_controller->trait_flags & 0x10) {
            temp_v1 = (int) g_current_controller->actor->x >> 8;
            temp_a0 = (int) g_player_controller->actor->x >> 8;
            temp_v0 = temp_v1 - temp_a0;
            if (temp_v0 >= 0) {
                if (temp_v0 < 0x82) {
                    goto block_10;
                }
            } else if ((temp_a0 - temp_v1) < 0x82) {
block_10:
                RESUME_WITH_TARGET(enemy_block_while_player_airborne);
            }
        } else {
            temp_v1_3 = (int) g_current_controller->actor->x >> 8;
            temp_a0_2 = (int) g_player_controller->actor->x >> 8;
            temp_v0_3 = temp_v1_3 - temp_a0_2;
            if (temp_v0_3 >= 0) {
                if (temp_v0_3 < 0x56) {
                    goto block_17;
                }
            } else if ((temp_a0_2 - temp_v1_3) < 0x56) {
block_17:
                enemy_act_jump_toward_and_kick();
            }
        }
    }
    g_current_controller->args[6] = (u32) g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

void enemy_kind_7_enter(void)
{

    enemy_step_back_until(0x40, &decision_test_player_landing_106);
    RESUME_WITH_TARGET(enemy_act_approach_or_kind_move);
}

void enemy_react_to_ice_blast(void)
{
    int temp_a0;
    int temp_a1;
    int temp_v1;

    if ((g_current_controller->actor->kind == 0x1B) && ((enemy_level_chance(&field_8009A728) & 0xFFFF) == 0x8000)) {
        temp_a1 = g_current_controller->actor->x;
        temp_v1 = g_player_controller->actor->x;
        temp_a0 = temp_a1 - temp_v1;
        if (temp_a0 >= 0) {
            if (temp_a0 > 0x12C00) {
                goto block_6;
            }
        } else if ((temp_v1 - temp_a1) > 0x12C00) {
block_6:
            RESUME_WITH_TARGET(enemy_act_quan_chi_palette_attack);
        }
    }
    enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7BC);
}

void enemy_react_to_air_ice_shot(void)
{
    int temp_a0;
    int temp_a1;
    int temp_v1;

    if ((g_current_controller->actor->kind == 0x1B) && ((enemy_level_chance(&field_8009A728) & 0xFFFF) == 0x8000)) {
        temp_a1 = g_current_controller->actor->x;
        temp_v1 = g_player_controller->actor->x;
        temp_a0 = temp_a1 - temp_v1;
        if (temp_a0 >= 0) {
            if (temp_a0 > 0x12C00) {
                goto block_6;
            }
        } else if ((temp_v1 - temp_a1) > 0x12C00) {
block_6:
            RESUME_WITH_TARGET(enemy_act_quan_chi_palette_attack);
        }
    }
    enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7C4);
}

void enemy_jump_over_projectile(void)
{

    controller_wait(6);
    enemy_poll_until_yes(0x20, decision_test_projectile_near);
    RESUME_WITH_TARGET(enemy_act_jump_toward);
}

void enemy_block_approaching_slide(void)
{

    if ((decision_test_player_approaching() & 0xFFFF) == 0x4000) {
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_poll_until_yes(0x30, decision_test_no_special_or_near_110);
    RESUME_WITH_TARGET(enemy_block);
}

void enemy_react_with_low_guard(void)
{

    if ((u32) (g_current_controller->actor->kind - 0x15) < 4U) {
        enemy_act_armed_shot_record_1();
    }
    if (!(g_current_controller->trait_flags & 8)) {
        enemy_enter_guard_stance();
    } else {
        RESUME_WITH_TARGET(enemy_block);
    }
    enemy_wait_while_player_attacks(0x80);
    enemy_counter_with_uppercut();
    enemy_counter_with_roundhouse();
    enemy_end_action();
}

void enemy_act_retreat_after_stub(void)
{

    enemy_retreat_stub_b();
    RESUME(enemy_act_retreat_long);
}

void enemy_act_pursue_after_stub(void)
{

    enemy_pursue_stub();
    RESUME(enemy_pursue);
}

void enemy_act_retreat_after_second_stub(void)
{

    enemy_retreat_stub_a();
    RESUME(enemy_act_retreat_long);
}

void enemy_act_quan_chi_alignment_strike(void)
{

    quan_chi_alignment_strike();
    if (g_player_controller->action == 0x61E) {
        if (difficulty >= 7) {
            fighter_vertical_jump((u32) quan_chi_air_throw_check);
            enemy_end_action();
        } else {
            RESUME_WITH_TARGET(enemy_pursue);
        }
    }
    enemy_end_action();
}
