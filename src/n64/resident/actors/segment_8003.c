/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "paired_animation.h"
extern void actor_apply_local_displacement(byte *, int, int);
extern int action_run_strike_window(int, int, int, int, int, int);
extern void action_run_recovery(u16 action, u16 ticks);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void sfx_play_player_2_or_1d(void);
extern void sfx_play_player_1b_or_1c(void);
extern void player_run_standing_kick(u16 a, u16 b, u16 c, u16 d);
extern int actor_top_pixels(Actor *a);
extern void special_restart_by_index(int);
extern void animation_skip_phase(void);
extern void animation_step_secondary_at_word(u16 words, short index);
extern void player_move_uppercut(void);
extern void player_show_paired_overlay_effects(void);

void animation_offset_staged_actor(void)
{
    actor_apply_local_displacement((byte *) g_current_controller->args[6], -0x1A, -0x25);
}

void animation_step_linked_stream(short index)
{
    Controller *controller;

    controller = g_current_controller;
    g_current_controller = controller->opponent;
    if (index >= 0) {
        animation_select_stream(0U, index);
    }
    animation_advance((byte *) g_current_controller->actor);
    g_current_controller = controller;
}

void animation_play_borrowed_phase(int delay)
{
    Actor *saved_actor;
    byte *saved_stream;
    byte *next_cursor;

    saved_actor = g_current_controller->actor;
    saved_stream = g_current_controller->stream;
    g_current_controller->stream = PAIR_CURSOR(g_current_controller);
    g_current_controller->actor = g_current_controller->opponent_actor;
    animation_play_phase(delay & 0xFFFF);
    next_cursor = g_current_controller->stream;
    g_current_controller->actor = saved_actor;
    g_current_controller->stream = saved_stream;
    g_current_controller->args[7] = (u32) next_cursor;
}

void player_crouch_punch(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    action_begin(temp_s0);
    g_current_controller->strike_index = 5;
    action_run_strike_window(2, 3, 0x108, 8, 1, 5);
    action_run_recovery(0U, 3U);
}

void player_crouch_high_kick(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    sfx_play_player_1b_or_1c();
    sfx_play_random_kind_sound(0, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    action_begin(temp_s0);
    g_current_controller->strike_index = 6;
    g_current_controller->arg0 = action_run_strike_window(2, 3, 0x106, 9, 5, 6) & 0xFFFF;
}

void player_crouch_low_kick(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    sfx_play_player_1b_or_1c();
    sfx_play_random_kind_sound(0, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    action_begin(temp_s0);
    g_current_controller->strike_index = 7;
    action_run_strike_window(2, 2, 0x107, 0xA, 2, 7);
}

void player_low_kick(void)
{
    action_begin(g_current_controller->actor);
    sfx_play_player_1b_or_1c();
    sfx_play_random_kind_sound(0, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->strike_index = 1;
    player_run_standing_kick(1U, 0x104U, 0x12U, 1U);
}

void player_high_kick(void)
{
    action_begin(g_current_controller->actor);
    g_current_controller->strike_index = 0;
    sfx_play_player_1b_or_1c();
    sfx_play_random_kind_sound(0, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    player_run_standing_kick(1U, 0x103U, 0x11U, 0U);
}

void actor_top_discard(void)
{
    actor_top_pixels(g_current_controller->actor);
}

void special_slide_entry(void)
{
    field_800BF308 = 1;
    gameplay_sfx_wrapper(0x1F, 0, (int) sfx_pan_from_view());
    special_restart_by_index(0x10);
}

void fighter_leap_secondary_3(void)
{
    animation_select_stream(1U, 3);
    actor_run_airborne_motion(g_current_controller->actor, 0x50000, -0xB47AE, 0x7851, 4, -1);
    animation_play_phase(2U);
    animation_step_secondary_at_word(3U, 3);
    animation_skip_phase();
}

void water_god_appear_with_uppercut(void)
{
    Actor *temp_v1;
    int var_v0;

    actor_face_opponent(g_current_controller->actor);
    temp_v1 = g_current_controller->actor;
    if (temp_v1->render & 0x10)
{
        var_v0 = g_player_controller->actor->x + 0x64;
    } else {
        var_v0 = g_player_controller->actor->x - 0x64;
    }
    temp_v1->x = var_v0;
    player_show_paired_overlay_effects();
    gameplay_sfx_wrapper(0xF7, 0, (int) sfx_pan_from_view());
    player_move_uppercut();
    enemy_end_action();
}
