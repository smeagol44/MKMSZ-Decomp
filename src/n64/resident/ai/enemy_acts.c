/* Actions that enemy decision tables start by index. */
#include "action_calls.h"
#include "motion_status.h"
#include "thread_setup.h"
#include "message_queue.h"
#include "restart.h"
#include "actors.h"
#include "action_view.h"

extern u32 game_clock;
extern void enemy_play_vanish(void);
extern u32 water_god_vanish_time;
extern void enemy_launch_raised_projectile(Actor *);
extern void wind_boss_take_off(void);
extern void wind_boss_push_attack(void);
extern void enemy_act_kick_combo(void);
extern void enemy_act_repeated_strike(void);
extern int player_is_low(void);
extern int player_floor_test(void);
extern void player_punch_combo(void);
extern void player_kick_combo(void);
extern void enemy_act_retreat_long(void);
extern void enemy_retreat_stub_b(void);
extern void enemy_pursue(void);
extern void enemy_pursue_stub(void);
extern void enemy_retreat_stub_a(void);
extern void quan_chi_air_throw_check(void);
extern void quan_chi_alignment_strike(void);
extern void enemy_run_random_action(u32);
extern int enemy_advance_until_near(short *, int);
extern u32 field_800A3AF4[];
extern void enemy_act_jump_toward_with_floor(void);
extern void enemy_jump_toward_by_level(void);
extern int enemy_floor_ahead(int, int);
extern void enemy_block_or_jump_on_landing_strike(void);
extern int fighter_wall_ahead(Controller *, int, int);
extern void throw_run_by_kind(void);
extern int throw_find_target(Actor *, int);
extern int controller_opponent_side(Controller *);
extern void enemy_teleport_dive(void);
extern void actor_wall_distances(Actor *, int *, int *);
extern void enemy_end_action(void);
extern void controller_wait(int ticks);
extern void animation_start_primary(short index);
extern void animation_play_phase(u16 ticks);
extern void action_begin(Actor *actor);
extern int animation_advance(byte *);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern signed char sfx_pan_from_view(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern int strike_query(int, int);
extern void enemy_idle_for(int);
extern void enemy_poll_reactions(void);
extern void enemy_movement_hook_stub(void);
extern int random_uniform(unsigned int n);
extern int random_permille(int n);
extern void actor_clear_motion(Actor *a);
extern void actor_start_run(void);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_rate_init(u16 period);
extern void animation_rate_advance(void);
extern int actor_faces_player(void);
extern int actor_outside_padded_view(Actor *a);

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

void monk_5_strike_sequence(void)
{
    Actor *a = g_current_controller->actor;
    int done = 0;

    action_begin(a);
    gameplay_sfx_wrapper(0x30, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_start_primary(0xE);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    if ((u16)strike_query(*(int *)strike_lists_by_kind[a->kind], 0) == 0x8000) {
        controller_wait(4);
        animation_play_phase(4);
        controller_wait(0x10);
        done = 1;
    } else
        controller_wait(4);
    if (!done) {
        animation_advance((byte *)g_current_controller->actor);
        if ((u16)strike_query(*(int *)strike_lists_by_kind[a->kind], 0) == 0x8000) {
            animation_play_phase(4);
            controller_wait(0x10);
            done = 1;
        } else
            controller_wait(4);
        if (!done) {
            animation_advance((byte *)g_current_controller->actor);
            if ((u16)strike_query(*(int *)strike_lists_by_kind[a->kind], 0) == 0x8000) {
                done = 1;
                controller_wait(0x10);
            } else
                controller_wait(4);
        }
    }
    animation_play_phase(4);
    if (done) enemy_idle_for(0xF0);
    enemy_end_action();
}

void fast_monk_sprint(void)
{
    short dist;
    int a, b;

    if ((u16)actor_faces_player() == 0x8000) {
        actor_clear_motion(g_current_controller->actor);
        animation_select_stream(0, 3);
        animation_rate_init(1);
        do {
            controller_wait(1);
            enemy_poll_reactions();
            animation_rate_advance();
        } while (*(int *)g_current_controller->stream);
    }
    dist = random_uniform(600) + 0xC7;
    actor_start_run();
    for (;;) {
        controller_wait(1);
        enemy_movement_hook_stub();
        animation_rate_advance();
        enemy_poll_reactions();
        if (!enemy_floor_ahead(-(int)g_current_controller->field6A0, 0x60))
            break;
        a = g_current_controller->actor->x >> 8;
        b = g_player_controller->actor->x >> 8;
        if ((a - b < 0 ? b - a : a - b) > dist)
            break;
    }
    if (actor_outside_padded_view(g_current_controller->actor)) {
        if (random_permille(500) == 0x8000) {
            if (g_player_controller->actor->x > g_current_controller->actor->x)
                g_current_controller->actor->x = g_player_controller->actor->x + 0x1C200;
            else
                g_current_controller->actor->x = g_player_controller->actor->x - 0x1C200;
        }
    }
    enemy_end_action();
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

void enemy_act_retreat_after_stub(void)
{

    enemy_retreat_stub_b();
    RESUME(enemy_act_retreat_long);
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
