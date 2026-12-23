/* Choosing an enemy action by distance, level or chance. */
#include "stage_sound.h"
#include "action_calls.h"
#include "motion_status.h"
#include "thread_setup.h"
#include "message_queue.h"
#include "restart.h"
#include "actors.h"

extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16);
extern void enemy_act_retreat_short(void);
extern int decision_test_player_in_reaction(void);
extern void enemy_poll_until_no(int, int (*)());
extern void special_transfer(int);
extern void enemy_act_approach_or_kind_move(void);
extern u32 field_800A32B4[];
extern void enemy_act_jump_toward_with_floor(void);
extern u32 field_800A34C8[];
extern u32 field_800A3E98[];
extern void enemy_approach(void);
extern void enemy_act_approach(void);
extern void special_restart_by_index(int);
extern short field_800A310C[];
extern short floor_ice_active;
extern short difficulty;
extern void controller_wait(int);
extern void enemy_end_action(void);
extern void enemy_act_pursue_with_jump(void);
extern void enemy_pursue_and_choose(void);
#define RESUME_FROM(c, target)                                                                \
    {                                                                                         \
        byte *stack;                                                                          \
        if ((u32)(c->type - 2) < 2) saved_entries[saved_entry_count++] = c->saved_entry;      \
        stack = (byte *)g_current_controller + 0x620;                                         \
        g_current_controller->saved_entry = (target);                                         \
        g_current_controller->sp = stack;                                                     \
        g_current_controller->saved = stack;                                                  \
        g_current_controller->entry = (target);                                               \
        func_8007CB84(&g_current_controller->entry, target);                                  \
    }
extern int enemy_stop_motion(void);
extern void enemy_begin_backward_step(void);
extern void animation_rate_advance(void);
extern void actor_face_opponent(Actor *actor);
extern void enemy_poll_reactions(void);
extern int actor_faces_player(void);
extern void enemy_turn_then_end(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern int random_uniform(unsigned int n);
extern void action_exit(Actor *actor);
extern int fighter_is_low(void);
extern int animation_advance(byte *);
extern void enemy_act_play_three_frames(void);
extern u16 *field_800A370C[];
extern u16 field_8009A864[];
extern u16 enemy_level_chance(u16 *);
extern void enemy_run_random_action(u16 *);
extern void enemy_act_jump_toward(void);
extern void enemy_act_rising_strikes(void);
extern int player_is_low(void);
extern int decision_test_player_approaching(void);
extern void enemy_band_far(void);
extern void enemy_band_mid(void);
extern void enemy_band_near(void);
extern void enemy_band_close(void);
extern void enemy_turn_to_player(void);
#define DISTANCE(a, b) ((a) - (b) < 0 ? (b) - (a) : (a) - (b))

void enemy_select_band(void)
{
    int y;

    g_current_controller->saved_entry = enemy_select_band;
    if (g_player_controller->trait_flags & 0x1000) enemy_idle_random();
    if (!g_player_controller->health) enemy_idle_random();
    if ((g_current_controller->trait_flags & 0x400) &&
        g_current_controller->floor_index != g_player_controller->floor_index) {
        enemy_idle_random();
    }
    y = g_current_controller->actor->y;
    if (DISTANCE(y, g_player_controller->actor->y) > 0x6E00) enemy_idle_random();
    enemy_turn_to_player();
    g_current_controller->args[1] =
        DISTANCE((g_current_controller->actor->x >> 8), (g_player_controller->actor->x >> 8));
    if (g_current_controller->args[1] < 120U) { RESUME_WITH_TARGET(enemy_band_close); }
    if (g_current_controller->args[1] < 140U) { RESUME_WITH_TARGET(enemy_band_near); }
    if (g_current_controller->args[1] < 300U) { RESUME_WITH_TARGET(enemy_band_mid); }
    RESUME_WITH_TARGET(enemy_band_far);
}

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

void enemy_band_near(void)
{
    int status, level;
    u16 *choice;
    if (g_player_controller->trait_flags & 0x1000) enemy_idle_random();
    if (g_current_controller->actor->kind == 11) {
        status = (u16)player_is_low();
        if (status == 0x8000) {
            level = difficulty + g_current_controller->difficulty_bias;
            if (level >= 8 || (level >= 4 && (u16)enemy_level_chance(field_8009A864) == status))
                enemy_act_rising_strikes();
            else
                enemy_act_retreat_short();
        }
    }
    choice = field_800A370C[g_current_controller->actor->kind];
    if ((u16)enemy_engage_chance() == 0x4000 || (g_current_controller->trait_flags & 0x10)) {
        enemy_run_random_action(choice);
        return;
    }
    if ((u16)decision_test_player_approaching() == 0x8000) {
        RESUME_WITH_TARGET(enemy_act_jump_attack);
    } else {
        RESUME_WITH_TARGET(enemy_act_jump_toward);
    }
}

int enemy_retreat_until_far(u16 count, short limit)
{
    int a, b;
    g_current_controller->saved_entry = (Process)enemy_retreat_until_far;
    actor_face_opponent(g_current_controller->actor);
    enemy_begin_backward_step();
    do {
        if ((u16)actor_faces_player() == 0x4000) RESUME(enemy_turn_then_end);
        controller_wait(1);
        animation_rate_advance();
        enemy_poll_reactions();
        a = g_current_controller->actor->x >> 8;
        b = g_player_controller->actor->x >> 8;
        if (ABS(a - b) > limit) break;
    } while (--count);
    return enemy_stop_motion() & 0xFFFF;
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

void enemy_pursue(void)
{
    Controller *c;
    if (floor_ice_active) {
        controller_wait(1);
        enemy_end_action();
    }
    c = g_current_controller;
    if (difficulty + c->difficulty_bias < 4 && !(c->trait_flags & 0x10))
        RESUME_FROM(c, enemy_act_pursue_with_jump)
    else
        RESUME_FROM(c, enemy_pursue_and_choose)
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

void enemy_play_crouch_frames(void)
{
    g_current_controller->saved_entry = enemy_play_crouch_frames;
    g_current_controller->action = 0x301;
    animation_select_stream(0, 4);
    g_current_controller->args[6] = (u32)g_current_controller->stream;
    g_current_controller->stream += 8;
    animation_advance(g_current_controller->actor);
    controller_wait(2);
    enemy_poll_reactions();
    g_current_controller->stream = (byte *)g_current_controller->args[6] + 4;
    animation_advance(g_current_controller->actor);
    controller_wait(2);
    enemy_poll_reactions();
    g_current_controller->stream = (byte *)g_current_controller->args[6];
    animation_advance(g_current_controller->actor);
    controller_wait(2);
}

void enemy_run_random_action(u16 *table) {
    ((void (**)(void))table)[random_uniform(table[1]) & 0xFFFF]();
    action_exit(g_current_controller->actor);
}

void enemy_play_block_then_exit(void)
{
    g_current_controller->saved_entry = (Process)enemy_play_block_then_exit;
    g_current_controller->action = 0;
    if ((fighter_is_low() & 0xFFFF) == 0x4000) animation_select_stream(0, 12);
    else animation_select_stream(0, 6);
    g_current_controller->args[6] = (u32)g_current_controller->stream;
    g_current_controller->stream += 4;
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    enemy_poll_reactions();
    g_current_controller->stream = (byte *)g_current_controller->args[6];
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    if ((fighter_is_low() & 0xFFFF) == 0x8000) RESUME((Process)enemy_act_play_three_frames);
    enemy_end_action();
}

void enemy_run_special_by_index(int arg0)
{
    special_transfer(arg0 & 0xFFFF);
    enemy_end_action();
}

void enemy_play_vanish(void)
{
    gameplay_sfx_wrapper(0xF7, 0, sfx_pan_from_view());
    animation_select_stream(1, 0);
    animation_play_phase(2);
}
