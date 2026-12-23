/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "motion_status.h"
#include "thread_setup.h"
extern int game_main(void);
#include "message_queue.h"
extern int field_800C1140;
extern void *field_80111EB0;
extern Thread field_802C0DA8;
extern Queue field_802C1B68;
extern void pi_completion_thread(void *);
extern int debug_discard_text(unsigned char *);
extern void enemy_act_retreat_short(void);
extern int decision_test_player_in_reaction(void);
extern void enemy_poll_until_no(int, int (*)());
extern void enemy_poll_until_yes(int, Process);
extern void decision_test_no_projectile();
extern void player_somersault_punch(void);
extern void player_somersault_kick(void);
extern void player_vertical_jump_attack(int);
extern void enemy_act_roundhouse(void);
extern void enemy_react_with_guard(void);
extern void enemy_act_high_kick(void);
extern void enemy_restart_if_strike_connects(int, Process);
extern void enemy_wait_while_player_attacks(int);
extern void fighter_enter_block(void);
extern void enemy_wait_while_player_airborne(int);
extern int actor_faces_player(void);
extern int decision_invert(int (*)());
extern void special_transfer(int);
extern void enemy_act_approach_or_kind_move(void);
extern void enemy_counter_with_roundhouse(void);
extern int enemy_counter_chance_inverted();
extern void enemy_run_random_action(u32);
extern int field_8009A7CC;
extern int decision_query_player_strike(void);
extern void enemy_react_by_repetition(u16, u32 *);
extern u32 field_8009A7E8;
extern u32 field_8009A7F0;
extern void enemy_restart_jump_away_always(Controller *);
extern u32 field_8009A824;
extern u32 game_clock;
extern void enemy_play_vanish(void);
extern u32 water_god_vanish_time;
extern void enemy_launch_raised_projectile(Actor *);
extern void wind_boss_take_off(void);
extern void wind_boss_push_attack(void);
extern void quan_chi_throw_effect_airborne(int);
extern void quan_chi_air_throw_check(void);
extern void arena_hard_reset(void);
extern int frame_loop_enabled;
extern short stage_reload_pending;
extern void reset_frontend_state(void);
extern void continue_panel_run(void);
extern void wess_stop_all(void);
extern unsigned int lives;
extern void story_show_book_or_credits(int);
extern short continues_left;

void start_pi_worker_and_init(void *unused)
{
    osCreateMesgQueue(&field_802C1B68, &field_80111EB0, 1);
    osCreateThread(&field_802C0DA8, 3, &pi_completion_thread, 0, &field_800C1140, 0x32);
    osStartThread(&field_802C0DA8);
    game_main();
}

void audio_diagnostic_callback(byte *arg0, int arg1, int arg2)
{
    debug_discard_text(arg0);
}

void enemy_give_reacting_player_room(void)
{
    int temp_a0;
    int temp_v0;
    int temp_v1;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    temp_v0 = temp_a0 - temp_v1;
    if (temp_v0 >= 0)
{
        if (temp_v0 < 0x78) {
            goto block_4;
        }
        goto block_6;
    }
    if ((temp_v1 - temp_a0) < 0x78) {
block_4:
        if (!(g_current_controller->actor->render & 0x100)) {
            enemy_act_retreat_short();
            return;
        }
        goto block_6;
    }
block_6:
    enemy_poll_until_no(0x60, decision_test_player_in_reaction);
    enemy_end_action();
}

void enemy_wait_for_projectile_end(void)
{
    enemy_poll_until_yes(0x50, decision_test_no_projectile);
}

void enemy_land_with_punch_within_116(void)
{
    int temp_a0;
    int temp_v1;
    int var_v0;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    var_v0 = temp_a0 - temp_v1;
    if (var_v0 < 0)
{
        var_v0 = temp_v1 - temp_a0;
    }
    if (var_v0 < 0x74) {
        player_somersault_punch();
        enemy_end_action();
    }
}

void enemy_land_with_kick_within_161(void)
{
    int temp_a0;
    int temp_v1;
    int var_v0;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    var_v0 = temp_a0 - temp_v1;
    if (var_v0 < 0)
{
        var_v0 = temp_v1 - temp_a0;
    }
    if (var_v0 < 0xA1) {
        player_somersault_kick();
        enemy_end_action();
    }
}

void enemy_land_with_kick_within_300(void)
{
    int temp_a0;
    int temp_v0;
    int temp_v1;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    temp_v0 = temp_a0 - temp_v1;
    if (temp_v0 >= 0)
{
        if (temp_v0 < 0x12C) {
            goto block_4;
        }
    } else if ((temp_v1 - temp_a0) < 0x12C) {
block_4:
        player_somersault_kick();
        enemy_end_action();
    }
}

void enemy_air_attack_within_371(void)
{
    int temp_a0;
    int temp_v1;
    int var_v0;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    var_v0 = temp_a0 - temp_v1;
    if (var_v0 < 0)
{
        var_v0 = temp_v1 - temp_a0;
    }
    if (var_v0 < 0x173) {
        player_vertical_jump_attack(1);
    }
}

void enemy_strike_or_block_then_guard(void)
{
    u16 temp_v1;

    temp_v1 = g_current_controller->trait_flags;
    if (!(temp_v1 & 0x40))
{
        enemy_act_roundhouse();
    } else if (!(temp_v1 & 8)) {
        enemy_block();
    }
    enemy_react_with_guard();
}

void enemy_counter_with_high_kick(void)
{
    enemy_restart_if_strike_connects(0, enemy_act_high_kick);
}

void enemy_block_while_player_airborne(void)
{
    if (g_current_controller->trait_flags & 0x80)
{
        enemy_wait_while_player_attacks(0x80);
        enemy_end_action();
    }
    actor_face_opponent(g_current_controller->actor);
    fighter_enter_block();
    enemy_wait_while_player_airborne(0x100);
    enemy_end_action();
}

void enemy_block_low(void)
{
    actor_clear_motion(g_current_controller->actor);
    actor_face_opponent(g_current_controller->actor);
    animation_select_stream(0U, 6);
    g_current_controller->action = 0x701;
    animation_play_phase(3U);
    enemy_wait_while_player_attacks(0x80);
    enemy_end_action();
}

int decision_test_not_facing_player(void)
{
    return decision_invert(actor_faces_player) & 0xFFFF;
}

void enemy_run_special_by_index(int arg0)
{
    special_transfer(arg0 & 0xFFFF);
    enemy_end_action();
}

void enemy_react_to_action_614(void)
{
    int temp_a0;
    int temp_v0;
    int temp_v1;

    if ((enemy_counter_chance_inverted() & 0xFFFF) == 0x8000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_counter_with_uppercut();
    enemy_counter_with_roundhouse();
    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    temp_v0 = temp_a0 - temp_v1;
    if (temp_v0 >= 0) {
        if (temp_v0 < 0x82) {

        } else {
            goto block_6;
        }
    } else if ((temp_v1 - temp_a0) >= 0x82) {
block_6:
        enemy_act_approach_or_kind_move();
    }
    enemy_end_action();
}

void enemy_react_to_action_61c(void)
{
    if ((enemy_counter_chance_inverted() & 0xFFFF) == 0x8000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_counter_with_uppercut();
    enemy_counter_with_roundhouse();
    enemy_run_random_action((u32) &field_8009A7CC);
}

void enemy_react_to_uppercut(void)
{
    if ((decision_query_player_strike() & 0xFFFF) == 0x4000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7E8);
}

void enemy_react_to_jump_attack(void)
{
    int temp_a0;
    int temp_v0;
    int temp_v1;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    temp_v0 = temp_a0 - temp_v1;
    if (temp_v0 >= 0)
{
        if (temp_v0 < 0x57) {
            goto block_4;
        }
    } else if ((temp_v1 - temp_a0) < 0x57) {
block_4:
        enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7F0);
    }
    g_current_controller->args[6] = (u32) g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

void enemy_react_to_crouch_attack(void)
{
    if ((decision_query_player_strike() & 0xFFFF) == 0x4000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_block();
}

void enemy_react_to_roundhouse(void)
{
    u16 temp_v0;

    if ((difficulty + g_current_controller->difficulty_bias) >= 3)
{
        temp_v0 = g_current_controller->action;
        if (((temp_v0 == 0x507) | (temp_v0 == 0x309)) != 0) {
            enemy_restart_jump_away_always(g_current_controller);
        }
    }
    if ((decision_query_player_strike() & 0xFFFF) == 0x8000) {
        enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A824);
    }
    g_current_controller->args[6] = (u32) g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

void enemy_act_water_god_vanish_at_once(void)
{
    water_god_vanish_time = game_clock;
    enemy_play_vanish();
    enemy_end_action();
}

void enemy_act_raised_projectile(void)
{
    Actor *temp_a0;

    temp_a0 = g_current_controller->actor;
    temp_a0->flags &= ~0x20;
    enemy_launch_raised_projectile(temp_a0);
    enemy_end_action();
}

void enemy_act_wind_god_take_off(void)
{
    if (controller_motion_status(g_current_controller->actor) == MOTION_STATUS_CLEAR)
{
        wind_boss_take_off();
    }
    enemy_end_action();
}

void enemy_act_wind_god_push(void)
{
    wind_boss_push_attack();
    enemy_end_action();
}

void quan_chi_air_throw_check(void)
{
    int temp_a0;

    temp_a0 = g_current_controller->actor->y;
    if ((g_player_controller->actor->y + 0x8200) >= temp_a0)
{
        quan_chi_throw_effect_airborne(temp_a0);
    }
}

void enemy_jump_with_quan_chi_check(void)
{
    fighter_vertical_jump((u32) &quan_chi_air_throw_check);
    enemy_end_action();
}

void stage_start_ending(void)
{
    stage_reload_pending = 0;
    wess_stop_all();
    arena_hard_reset();
    reset_frontend_state();
    story_show_book_or_credits(0xD);
    reset_frontend_state();
    frame_loop_enabled = 1;
    story_show_book_or_credits(2);
    continues_left = 0;
    lives = 0;
    continue_panel_run();
}
