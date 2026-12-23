#include "contact_bounds.h"
#include "action_calls.h"
#include "locomotion.h"

typedef struct {
    u16 test, field2;
    Process entry;
} Decision;
extern Decision field_8009A720, field_8009A718, field_8009A710, field_8009A708, field_8009A700,
    field_8009A6F8;
extern u32 field_8009A864, field_8009A6E4, field_8009A850, field_8009A82C, field_8009A834,
    field_800A3948[];
extern short field_8009AFF6;
extern byte field_800BF2E4;
extern u16 field_802C19CE;
extern void enemy_restart_on_chance(Decision *), enemy_run_random_action(u32);
extern int player_floor_test(void), enemy_level_chance(u32 *), player_is_low(void),
    decision_always_no_a(void);
extern int random_uniform(int), actor_faces_player(void), decision_always_no_b(void), player_faces_current(void),
    decision_query_player_strike(void);
extern void enemy_act_rising_strikes(void), enemy_act_retreat_short(void), enemy_jump_away_without_landing(void), enemy_restart_jump_toward_without_landing(void);
extern void enemy_land_with_kick_within_300(void), enemy_land_with_follow_up(void), enemy_act_two_hits_record_2_again(void), enemy_land_with_kick_past_player(void);
extern void enemy_act_jump(void), enemy_air_attack_within_371(void), enemy_poll_reactions(void), enemy_select_band(void);
extern void enemy_avoid_projectile(void), enemy_act_roundhouse(void), enemy_act_uppercut(void), fighter_enter_block(void);
extern void player_enter_crouch(void), enemy_strike_projectile_on_arrival(void), enemy_act_play_three_frames(void);
extern void enemy_idle_for(int), enemy_wait_while_player_attacks(int), enemy_restart_if_strike_connects(int, Process),
    enemy_react_by_repetition(u16, u32 *);
extern void player_directional_jump(u16, u16, u32, u32), player_set_horizontal_velocity(byte *, u32);
#include "restart.h"

void enemy_band_close(void)
{
    int status, level;
    u32 choice;
    if (g_player_controller->trait_flags & 0x1000) enemy_idle_random();
    if (g_current_controller->actor->kind == 11) {
        status = (u16)player_is_low();
        if (status == 0x8000) {
            level = difficulty + g_current_controller->difficulty_bias;
            if (level >= 8 || (level >= 4 && (u16)enemy_level_chance(&field_8009A864) == status))
                enemy_act_rising_strikes();
            else
                enemy_act_retreat_short();
        }
    }
    choice = field_800A3948[g_current_controller->actor->kind];
    if ((u16)enemy_engage_chance() == 0x4000 || (g_current_controller->trait_flags & 0x10)) {
        enemy_run_random_action(choice);
        return;
    }
    RESUME_WITH_TARGET(enemy_act_jump_attack);
}
int enemy_engage_chance(void)
{
    if (player_floor_test() == 0x4000) return 0x4000;
    return (u16)enemy_level_chance(&field_8009A6E4);
}
void enemy_act_jump_toward_and_kick(void)
{
    if (g_current_controller->trait_flags & 0x10) {
        controller_wait(1);
        enemy_end_action();
    }
    enemy_set_jump_toward();
    g_current_controller->args[4] = (u32)enemy_land_with_kick_within_300;
    enemy_jump_toward();
    enemy_end_action();
}
extern u32 field_800A3CDC[];
extern void enemy_run_until_near(int, int), enemy_run_high_level_action(void), enemy_act_kick_combo(void);

void enemy_pursue_and_choose(void)
{
    short variant;
    u32 choice = field_800A3CDC[g_current_controller->actor->kind];
    enemy_run_until_near(64, 70);
    if (g_player_controller->trait_flags & 0x1000) enemy_idle_random();
    if (difficulty + g_current_controller->difficulty_bias >= 5) RESUME_WITH_TARGET(enemy_run_high_level_action);
    if ((u16)player_is_low() == 0x8000 && !(g_current_controller->trait_flags & 0x20))
        RESUME_WITH_TARGET(enemy_act_kick_combo);
    if ((u16)strike_test_input_block(&variant, 0) == 0x4000 && random_permille(200) == 0x8000 &&
        !(g_current_controller->trait_flags & 0x40))
        RESUME_WITH_TARGET(enemy_act_roundhouse);
    enemy_run_random_action(choice);
}

void enemy_restart_jump_away(void)
{
    if (g_current_controller->trait_flags & 0x10) RESUME(enemy_block);
    enemy_jump_away_without_landing();
    enemy_end_action();
}
void enemy_jump_away(void)
{
    u32 entry = g_current_controller->args[4];
    enemy_set_jump_away();
    g_current_controller->args[4] = entry;
    g_current_controller->field680 = entry;
    player_directional_jump(g_current_controller->arg0, (u32)g_current_controller->arg1,
                  g_current_controller->args[7], g_current_controller->args[4]);
}
void enemy_jump_toward(void)
{
    u32 entry = g_current_controller->args[4];
    enemy_set_jump_toward();
    g_current_controller->field680 = entry;
    player_directional_jump(g_current_controller->arg0, (u32)g_current_controller->arg1,
                  g_current_controller->args[7], g_current_controller->args[4]);
}
void enemy_jump_toward_by_level(void)
{
    enemy_set_jump_toward();
    if (difficulty + g_current_controller->difficulty_bias < 4) {
        enemy_restart_jump_toward_without_landing();
        return;
    }
    g_current_controller->args[4] = (u32)enemy_land_with_follow_up;
    enemy_jump_toward();
}
void enemy_idle_random(void)
{
    int ticks = 1200;
    if (!g_current_controller->engage_blocked && !field_8009AFF6 && !field_800BF2E4) {
        field_802C19CE--;
        ticks = (u16)(random_uniform(64) + 47);
    }
    enemy_idle_for(ticks);
    enemy_end_action();
}
void enemy_roll_idle(void)
{
    int level = difficulty + g_current_controller->difficulty_bias;
    Decision *decision;
    if (g_current_controller->engage_blocked || field_8009AFF6 || field_800BF2E4)
        decision = &field_8009A720;
    else if (level < 0)
        decision = &field_8009A718;
    else if (level < 2)
        decision = &field_8009A710;
    else if (level < 4)
        decision = &field_8009A708;
    else if (level < 6)
        decision = &field_8009A700;
    else if (level < 7)
        decision = &field_8009A6F8;
    else
        return;
    enemy_restart_on_chance(decision);
}
void enemy_act_repeat_hits_or_end(int unused)
{
    if ((u16)decision_always_no_a() == 0x8000 || player_floor_test() == 0x8000) RESUME(enemy_act_two_hits_record_2_again);
    enemy_end_action();
}
void enemy_block_or_jump_on_landing_strike(void)
{
    if (g_current_controller->trait_flags & 0x10) RESUME_WITH_TARGET(enemy_block);
    g_current_controller->args[4] = (u32)enemy_land_with_kick_past_player;
    RESUME_WITH_TARGET(enemy_act_jump);
}
void enemy_restart_jump_toward(void)
{
    g_current_controller->args[4] = (u32)enemy_land_with_kick_within_300;
    RESUME(enemy_act_jump);
}
void enemy_act_jump_attack(void)
{
    if (g_current_controller->actor->render & 0x100) enemy_end_action();
    if (g_current_controller->trait_flags & 0x10) enemy_end_action();
    fighter_vertical_jump((u32)enemy_air_attack_within_371);
    enemy_end_action();
}
void enemy_restart_on_chance(Decision *decision)
{
    if (random_permille(decision->test) != 0x4000) {
        byte *stack;
        SAVE_ENTRY();
        g_current_controller->saved_entry = decision->entry;
        stack = (byte *)g_current_controller + 0x620;
        g_current_controller->sp = stack;
        g_current_controller->saved = stack;
        g_current_controller->entry = decision->entry;
        func_8007CB84(&g_current_controller->entry);
    }
}
void enemy_turn_to_player(void)
{
    g_current_controller->saved_entry = enemy_turn_to_player;
    if ((u16)actor_faces_player() != 0x8000) {
        actor_clear_motion(g_current_controller->actor);
        animation_select_stream(0, 3);
        animation_rate_init(2);
        do {
            controller_wait(1);
            enemy_poll_reactions();
            animation_rate_advance();
        } while (*(u32 *)g_current_controller->stream);
    }
}
void enemy_react_with_guard(void)
{
    if (!(g_current_controller->trait_flags & 8))
        enemy_enter_guard_stance();
    else
        RESUME_WITH_TARGET(enemy_block);
    if ((u16)actor_faces_player() == 0x4000) {
        animation_select_stream(0, 5);
        animation_play_phase(4);
    }
    enemy_wait_while_player_attacks(0x100);
    enemy_counter_with_uppercut();
    enemy_select_band();
}
void enemy_enter_guard_stance(void)
{
    g_current_controller->action = 0x302;
    actor_clear_motion(g_current_controller->actor);
    actor_face_opponent(g_current_controller->actor);
    animation_select_stream(0, 4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(1);
    animation_advance((byte *)g_current_controller->actor);
    animation_play_phase(1);
}
void enemy_counter_with_roundhouse(void)
{
    if (g_current_controller->trait_flags & 0x40) RESUME_WITH_TARGET(enemy_avoid_projectile);
    enemy_restart_if_strike_connects(4, enemy_act_roundhouse);
}
void enemy_counter_with_uppercut(void)
{
    enemy_restart_if_strike_connects(8, enemy_act_uppercut);
}
void enemy_block(void)
{
    if (g_current_controller->trait_flags & 0x80) {
        enemy_wait_while_player_attacks(0x80);
        enemy_end_action();
    }
    actor_face_opponent(g_current_controller->actor);
    fighter_enter_block();
    enemy_wait_while_player_attacks(0x80);
    enemy_end_action();
}
void enemy_begin_backward_step(void)
{
    actor_prepare_backward_step();
    animation_rate_init(g_current_controller->arg0);
    player_set_horizontal_velocity((byte *)g_current_controller->actor,
                                   (u32)g_current_controller->arg1);
    animation_select_stream(0, g_current_controller->args[0]);
}
void enemy_begin_forward_step(void)
{
    actor_prepare_forward_step();
    animation_rate_init(g_current_controller->arg0);
    player_set_horizontal_velocity((byte *)g_current_controller->actor,
                                   (u32)g_current_controller->arg1);
    animation_select_stream(0, g_current_controller->args[0]);
}
int decision_always_no_as_player(void)
{
    Controller *saved = g_current_controller;
    Actor *actor = saved->actor;
    int result;
    g_current_controller = g_player_controller;
    result = (u16)decision_always_no_b();
    g_current_controller = saved;
    saved->actor = actor;
    return result;
}
extern void enemy_strike_during_jump_landing(void);
extern u32 field_8009A7B4, field_8009A7D8, field_8009A7E0, field_8009A808;

void enemy_react_to_action_6(void)
{
    enemy_react_by_repetition((u16)controller_other_player_action(g_current_controller), &field_8009A7B4);
}

extern int find_projectile_controller(void);
extern void enemy_advance_until_near(short *, int);

void enemy_react_to_projectile(void)
{
    if (difficulty + g_current_controller->difficulty_bias < 3) {
        g_current_controller->args[6] = g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_counter_with_roundhouse();
    if (!find_projectile_controller()) {
        g_current_controller->args[6] = g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    RESUME(enemy_avoid_projectile);
}

void enemy_react_to_frozen_player(void)
{
    short value = 0x30;
    int x = g_current_controller->actor->x >> 8;
    int other = g_player_controller->actor->x >> 8;
    int dx = x - other;
    if (dx >= 0) {
        if (dx >= 201) goto distant;
    } else if (other - x >= 201) {
distant:
        enemy_jump_toward_by_level();
    }
    enemy_advance_until_near(&value, 57);
    if (player_floor_test() == 0x4000) enemy_band_close();
    if ((int)((u32)g_current_controller->opponent->floor_y -
              ((short)(g_current_controller->opponent_actor->y >> 16))) < 15)
        enemy_act_uppercut();
    enemy_act_jump_attack();
}

void enemy_track_projectile(void)
{
    if (g_current_controller->trait_flags & 8) RESUME(enemy_avoid_projectile);
    player_enter_crouch();
    enemy_wait_for_player_attack();
    enemy_strike_projectile_on_arrival();
    enemy_act_play_three_frames();
}
void enemy_wait_for_player_attack(void)
{
    u32 value;
    g_current_controller->args[6] = 32;
    do {
        controller_wait(1);
        if (!--g_current_controller->args[6] || controller_find_masked(0x700, 0xF00)) return;
        value = controller_other_player_action(g_current_controller);
        g_current_controller->arg1 = (struct Pickup *)value;
        if ((value == 0x604) | (value == 0)) return;
    } while (value < 0x100);
}
void enemy_react_to_slide(void)
{
    enemy_react_by_repetition((u16)controller_other_player_action(g_current_controller), &field_8009A7D8);
}

void enemy_react_to_combo(void)
{
    enemy_react_by_repetition((u16)controller_other_player_action(g_current_controller), &field_8009A7E0);
}

extern int decision_test_player_approaching(void);
extern void enemy_poll_until_yes(int, Process), decision_test_no_special_or_near_150(void);
void enemy_block_or_jump_from_strike(void)
{
    int x, px, dx;
    if ((u16)decision_test_player_approaching() == 0x4000) {
        x = g_current_controller->actor->x >> 8;
        px = g_player_controller->actor->x >> 8;
        dx = x - px;
        if (dx >= 0) {
            if (dx < 57) goto close;
        } else if (px - x < 57) {
        close:
            RESUME_WITH_TARGET(enemy_block);
        }
        if ((u16)decision_query_player_strike() == 0x8000) goto restart;
    } else if ((u16)decision_query_player_strike() != 0x8000) {
        int ax = g_current_controller->actor->x >> 8, bx = g_player_controller->actor->x >> 8;
        int gap = ax - bx;
        if (gap >= 0) {
            if (gap < 144) goto near;
        } else if (bx - ax < 144) {
        near:
            RESUME_WITH_TARGET(enemy_block);
        }
        if (random_permille(500) == 0x4000) RESUME_WITH_TARGET(enemy_restart_jump_away);
        enemy_poll_until_yes(48, decision_test_no_special_or_near_150);
        {
            int a = g_current_controller->actor->x >> 8,
                b = g_player_controller->actor->x >> 8;
            int distance = a - b;
            if (distance >= 0) {
                if (distance >= 144) goto far;
            } else if (b - a >= 144) {
            far:
                enemy_end_action();
            }
        }
    restart:
        RESUME_WITH_TARGET(enemy_block);
    }
    g_current_controller->args[6] = g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

void enemy_react_to_combo_opener(void)
{
    enemy_strike_during_jump_landing();
    enemy_react_by_repetition((u16)controller_other_player_action(g_current_controller), &field_8009A808);
}

void enemy_react_to_punch(int value)
{
    if (player_faces_current() != 0x4000) {
        int x = g_current_controller->actor->x >> 8, px = g_player_controller->actor->x >> 8;
        int distance = x - px;
        if (distance < 0) distance = px - x;
        if (distance >= 201) {
            g_current_controller->last_reacted_action = 0;
            g_current_controller->args[6] = g_current_controller->field698;
            g_current_controller->args[7] = g_current_controller->field694;
            return;
        }
        if (distance < 180) enemy_block();
        enemy_react_by_repetition(value, &field_8009A82C);
    }
    g_current_controller->args[6] = g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}
void enemy_react_to_kick(int value)
{
    int x, px, distance;
    if ((u16)decision_query_player_strike() == 0x8000) enemy_react_by_repetition(value, &field_8009A834);
    x = g_current_controller->actor->x >> 8;
    px = g_player_controller->actor->x >> 8;
    distance = x - px;
    if (distance >= 0) {
        if (distance < 170) goto near;
    } else if (px - x < 170) {
    near:
        if (g_current_controller->trait_flags & 0x40) {
            RESUME_WITH_TARGET(enemy_block);
        } else
            enemy_act_roundhouse();
    }
    g_current_controller->args[6] = g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}
void enemy_play_stream_with_reactions(int ticks)
{
    g_current_controller->saved_entry = (Process)enemy_play_stream_with_reactions;
    g_current_controller->last_reacted_action = 0;
    animation_rate_init(ticks);
    do {
        controller_wait(1);
        animation_rate_advance();
        enemy_poll_reactions();
    } while (*(u32 *)g_current_controller->stream);
    action_exit(g_current_controller->actor);
}
int enemy_counter_chance(void)
{
    return (u16)enemy_level_chance(&field_8009A850);
}
