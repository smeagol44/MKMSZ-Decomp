/* Player attacks made standing or crouching. */
#include "action_calls.h"
#include "paired_animation.h"
#include "triples.h"
#include "scene_trigger.h"
#include "animation_frames.h"
#include "actors.h"

extern int action_run_strike_window(int, int, int, int, int, int);
extern void action_run_recovery(u16 action, u16 ticks);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void sfx_play_player_2_or_1d(void);
extern void sfx_play_player_1b_or_1c(void);
extern void player_run_standing_kick(u16 a, u16 b, u16 c, u16 d);
extern u16 field_8009FB8C[];
extern void controller_wait(int ticks);
extern void action_begin(Actor *actor);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);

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

void player_roundhouse(void)
{
    action_begin(g_current_controller->actor);
    gameplay_sfx_wrapper(0x12, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    g_current_controller->strike_index = 4;
    if ((u16)action_run_strike_window(1, 4, 0x10D, 0x14, 1, 4) == 0x8000) {
        controller_wait(8);
        action_run_recovery(0x600, 7);
    } else {
        action_run_recovery(0x600, 5);
    }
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

void player_sweep(void)
{
    Actor *actor;

    actor = g_current_controller->actor;
    action_begin(actor);
    gameplay_sfx_wrapper(0x12, 0, (int) sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->strike_index = 0xD;
    if ((action_run_strike_window(2, (int) field_8009FB8C[actor->kind], 0x105, 0x15, 3, 0xD) & 0xFFFF) == 0x8000) {
        controller_wait(0xA);
    }
    action_run_recovery(0U, 4U);
}
