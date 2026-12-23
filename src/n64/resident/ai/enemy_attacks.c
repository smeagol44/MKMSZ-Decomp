/* Enemy strikes, jump attacks and their range conditions. */
#include "action_calls.h"
#include "motion_status.h"
#include "thread_setup.h"
#include "message_queue.h"
#include "restart.h"
#include "actors.h"

extern void player_somersault_punch(void);
extern void player_somersault_kick(void);
extern void player_vertical_jump_attack(int);
extern void enemy_act_roundhouse(void);
extern void enemy_react_with_guard(void);
extern void quan_chi_throw_effect_airborne(int);
extern void quan_chi_air_throw_check(void);
extern void enemy_jump_then_play_stream();
extern void enemy_play_stream_and_exit(void);
extern void enemy_poll_until_yes(int, Process);
extern void enemy_act_jump_toward(void);
extern void decision_test_projectile_near();
extern int enemy_advance_until_near(short *, int);
extern void enemy_act_uppercut(void);
extern void decision_test_player_low_61(void);
extern void controller_wait(int);
extern Controller *find_projectile_controller(void);
extern void enemy_end_action(void);
extern int controller_opponent_side(Controller *);
extern void enemy_restart_jump_away(void);
extern void enemy_jump_toward_then_away(void);
extern int player_floor_test(void);
extern void enemy_act_somersault_punch(void);
extern void enemy_act_somersault_kick(void);
extern void action_begin(Actor *a);
extern void sfx_play_player_2_or_1d(void);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void animation_play_phase(u16);
extern int strike_query(int id, int mode);
extern int *strike_lists_by_kind[];
extern void animation_skip_phase(void);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_select_second_phase(short index);
extern void actor_prioritize_current_draw(void);

void enemy_jump_then_play_stream(void)
{

    fighter_vertical_jump(g_current_controller->args[7]);
    RESUME_WITH_TARGET(enemy_play_stream_and_exit);
}

void enemy_land_with_follow_up(void)
{
    int x = g_current_controller->actor->x >> 8, px = g_player_controller->actor->x >> 8;
    int distance = x - px;
    if (distance < 0) distance = px - x;
    if (distance < 181) {
        if (player_floor_test() == 0x8000) {
            RESUME_WITH_TARGET(enemy_act_somersault_punch);
        } else {
            RESUME_WITH_TARGET(enemy_act_somersault_kick);
        }
    }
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

void enemy_land_with_kick_past_player(void)
{
    Actor *a = g_current_controller->actor;
    g_current_controller->arg1 = (struct Pickup *)(a->x >> 8);
    g_current_controller->args[0] = g_player_controller->actor->x >> 8;
    if ((int)a->velocity_x > 0) {
        if ((u32)g_current_controller->arg1 < g_current_controller->args[0]) return;
    } else {
        if (g_current_controller->args[0] < (u32)g_current_controller->arg1) return;
    }
    player_somersault_kick();
    enemy_end_action();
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

void enemy_strike_repeatedly(u16 count, u16 delay, u16 entry, short index)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->animation_period = delay;
    action_begin(actor);
    animation_select_stream(0, index);
    for (;;) {
        animation_play_phase(3);
        if ((u16)strike_query(strike_lists_by_kind[actor->kind][entry], 0) == 0x4000 || --count == 0) {
            animation_select_second_phase(index);
            animation_skip_phase();
            animation_skip_phase();
            break;
        }
        controller_wait(g_current_controller->animation_period);
        animation_play_phase(3);
        if ((u16)strike_query(strike_lists_by_kind[actor->kind][entry], 0) == 0x4000 || --count == 0) {
            animation_select_second_phase(index);
            animation_skip_phase();
            animation_skip_phase();
            animation_skip_phase();
            break;
        }
        controller_wait(g_current_controller->animation_period);
    }
    animation_play_phase(3);
}

void enemy_strike_twice(u16 delay, u16 entry, int unused, short index)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->animation_period = delay;
    action_begin(actor);
    animation_select_stream(0, index);
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase((u16)delay);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][(u16)entry], 0) == 0x8000) controller_wait(8);
    else controller_wait(4);
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase((u16)delay);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][(u16)entry], 0) == 0x8000) controller_wait(8);
    else controller_wait(4);
    animation_play_phase((u16)delay);
}

void enemy_strike_two_records(u16 delay, u16 entry, u16 entry2, short index)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->animation_period = delay;
    action_begin(actor);
    animation_select_stream(0, index);
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(delay);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][entry], 0) == 0x8000) controller_wait(10);
    else controller_wait(8);
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(delay);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][entry2], 0) == 0x8000) controller_wait(delay);
    else controller_wait(8);
    animation_play_phase(delay);
    controller_wait(14);
    animation_advance(actor);
    controller_wait(4);
    animation_advance(actor);
    controller_wait(4);
}

void enemy_strike_twice_same_record(u16 delay, u16 entry, short index, int unused)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->animation_period = delay;
    action_begin(actor);
    animation_select_stream(0, index);
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase((u16)delay);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][(u16)entry], 0) == 0x8000) controller_wait(10);
    else controller_wait(6);
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase((u16)delay);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][(u16)entry], 0) == 0x8000) controller_wait(10);
    else controller_wait(6);
    animation_play_phase((u16)delay);
}

void enemy_strike_two_records_in_front(u16 delay, u16 entry, u16 entry2, short index)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->animation_period = delay;
    action_begin(actor);
    animation_select_stream(0, index);
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(delay);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][entry], 0) == 0x8000) controller_wait(10);
    else controller_wait(6);
    actor_prioritize_current_draw();
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(delay);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][entry2], 0) == 0x8000) controller_wait(14);
    else controller_wait(delay);
}

void enemy_strike_once(u16 action, u16 index, short anim)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->animation_period = action;
    action_begin(actor);
    animation_select_stream(0, anim);
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(3);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][index], 0) == 0x8000) controller_wait(8);
    else controller_wait(12);
    animation_skip_phase();
    animation_skip_phase();
    animation_play_phase(2);
}

void enemy_jump_by_player_side(void)
{
    if (controller_opponent_side(g_current_controller) == 0x8000) {
        RESUME_WITH_TARGET(enemy_jump_toward_then_away);
    } else {
        RESUME_WITH_TARGET(enemy_restart_jump_away);
    }
}

void enemy_strike_projectile_on_arrival(void)
{
    Controller *other;
    Actor *actor;
    do {
        controller_wait(1);
        other = find_projectile_controller();
        if (!other) return;
        actor = other->actor;
        g_current_controller->arg0 = (int)other->input;
        g_current_controller->args[1] = actor->x >> 8;
        g_current_controller->args[0] = ((u16 *)g_current_controller->arg0)[0];
        g_current_controller->args[2] = ((u16 *)g_current_controller->arg0)[2] * 3;
        if (actor->render & 0x10) {
            g_current_controller->args[0] = -g_current_controller->args[0];
            g_current_controller->args[2] = -g_current_controller->args[2];
        }
        g_current_controller->args[1] += g_current_controller->args[0];
        g_current_controller->args[1] -= g_current_controller->args[2];
        g_current_controller->args[0] = g_current_controller->actor->x >> 8;
        if (actor->render & 0x10) {
            g_current_controller->arg1 = (struct Pickup *)g_current_controller->args[0];
            g_current_controller->args[0] = g_current_controller->args[1];
            g_current_controller->args[1] = (u32)g_current_controller->arg1;
        }
    } while (g_current_controller->args[0] > g_current_controller->args[1]);
    other->action = 0x505;
}

void enemy_jump_over_projectile(void)
{

    controller_wait(6);
    enemy_poll_until_yes(0x20, decision_test_projectile_near);
    RESUME_WITH_TARGET(enemy_act_jump_toward);
}

void enemy_advance_then_uppercut_faller(void)
{
    short value;

    value = 0x30;
    enemy_advance_until_near(&value, 0x39);
    enemy_poll_until_yes(0x30, decision_test_player_low_61);
    RESUME_WITH_TARGET(enemy_act_uppercut);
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
